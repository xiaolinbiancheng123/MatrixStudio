#include "canvas.h"
#include <QtGui/QPdfWriter>
#include <QtMultimedia/QCamera>
#include <QtMultimedia/QMediaCaptureSession>
#include <QtMultimedia/QMediaDevices>
#include <QtMultimedia/QVideoSink>
static QString root, dataDir;
#include "preferences.h"
#define L22(zh, eng) (Pref::en ? eng : zh)
#include "design22.h"
#include "fieldguide.h"
#include "photo.h"
#include "rsdecode.h"
struct Window : QMainWindow {
#include "advanced.inc"
  QTabWidget *tabs = new QTabWidget;
  QListWidget *docs = new QListWidget;
  QPlainTextEdit *source = new QPlainTextEdit(
                     L22("你好，矩阵工坊", "Hello, Matrix Studio")),
                 *logbox = new QPlainTextEdit, *script = new QPlainTextEdit,
                 *bin = new QPlainTextEdit;
  QComboBox *type = new QComboBox, *ecc = new QComboBox, *mask = new QComboBox,
            *tool = new QComboBox;
  QSpinBox *version = new QSpinBox;
  QLabel *info = new QLabel, *guide = new QLabel;
  QCheckBox *lines = new QCheckBox(L22("显示网格", "Grid")),
            *diff = new QCheckBox(L22("差异着色", "Highlight changes")),
            *original =
                new QCheckBox(L22("查看原稿（锁定）", "Original (locked)"));
  QSettings settings{dataDir + "/preferences.ini", QSettings::IniFormat};
  sqlite3 *db = nullptr;
  QMenu *view;
  QMap<QString, QAction *> actions;
  QByteArray defaults;
  QString project;
  bool dirty = false;
  QTimer autosave;
  QThreadPool pool;
  std::atomic_bool cancel = false, paused = false;
  QString report;
  QProgressBar *progress = new QProgressBar;
  Canvas *cur() {
    auto s = qobject_cast<QScrollArea *>(tabs->currentWidget());
    return s ? static_cast<Canvas *>(s->widget()) : nullptr;
  }
  QWidget *panel(QString name, Qt::DockWidgetArea area, QWidget *w) {
    auto d = new QDockWidget(name, this);
    d->setObjectName(name);
    d->setWidget(w);
    addDockWidget(area, d);
    view->addAction(d->toggleViewAction());
    return d;
  }
  QAction *act(QMenu *m, QString name, QString key, std::function<void()> fn) {
    auto a = m->addAction(name);
    connect(a, &QAction::triggered, this, fn);
    a->setShortcut(
        QKeySequence(settings.value("keys/" + name, key).toString()));
    actions[name] = a;
    return a;
  }
  QPushButton *button(QString name, std::function<void()> fn) {
    auto b = new QPushButton(name);
    connect(b, &QPushButton::clicked, this, fn);
    return b;
  }
  void say(QString s) {
    logbox->appendPlainText(s);
    statusBar()->showMessage(s.left(120), 6000);
  }
  void sync() {
    auto c = cur();
    if (!c)
      return;
    auto &g = c->g;
    c->tool = tool->currentIndex();
    c->lines = lines->isChecked();
    c->diff = diff->isChecked();
    c->original = original->isChecked();
    c->update();
    int n = 0;
    for (int i = 0; i < g.bits.size(); i++)
      n += g.bits[i] != g.base[i];
    info->setText(
        QString("%1   ·   %2 × %3\n变化 %4 格   /   %5 格\n%6")
            .arg(names[g.kind])
            .arg(g.w)
            .arg(g.h)
            .arg(n)
            .arg(g.bits.size())
            .arg(!g.kind ? QString(L22("V%1 · 码流区域 %2 格",
                                       "V%1 · %2 stream modules"))
                               .arg((g.w - 17) / 4)
                               .arg(c->path.size())
                         : QString(L22("原始行数 %1", "Rows: %1")).arg(g.h)));
  }
  void list() {
    QSignalBlocker block(docs);
    docs->clear();
    for (int i = 0; i < tabs->count(); i++)
      docs->addItem(tabs->tabText(i));
    docs->setCurrentRow(tabs->currentIndex());
    sync();
  }
  void add(Grid g, QString title = {}) {
    if (!g.w) {
      say(g.err.isEmpty() ? "无效网格" : g.err);
      return;
    }
    auto c = new Canvas(g);
    auto s = new QScrollArea;
    s->setWidgetResizable(true);
    s->setWidget(c);
    c->changed = [this] {
      dirty = true;
      sync();
    };
    c->hover = [this](QString t) { statusBar()->showMessage(t); };
    int i = tabs->addTab(
        s, title.isEmpty() ? names[g.kind] + " · " + g.text.left(14) : title);
    tabs->setCurrentIndex(i);
    list();
    dirty = true;
  }
  void newDoc() {
    add(generate(source->toPlainText(), type->currentIndex(), version->value(),
                 ecc->currentIndex(), mask->currentIndex() - 1));
  }
  QByteArray state() {
    QJsonArray arr;
    for (int i = 0; i < tabs->count(); i++) {
      auto c = static_cast<Canvas *>(
          static_cast<QScrollArea *>(tabs->widget(i))->widget());
      auto o = c->g.json();
      o["name"] = tabs->tabText(i);
      arr.append(o);
    }
    return QJsonDocument(QJsonObject{{"format", "MSD1"},
                                     {"documents", arr},
                                     {"script", script->toPlainText()},
                                     {"draft", source->toPlainText()},
                                     {"report", report}})
        .toJson(QJsonDocument::Compact);
  }
  bool openData(QByteArray b) {
    auto o = QJsonDocument::fromJson(b).object();
    int start = tabs->count();
    for (auto e : o["documents"].toArray()) {
      auto a = e.toObject();
      add(Grid::from(a), a["name"].toString());
    }
    for (auto e : o["docs"].toArray()) {
      auto a = e.toObject();
      auto w = a["data"].toObject()["work"].toObject();
      auto ar = w["grid"].toArray();
      int n = int(sqrt(ar.size()));
      if (n < 21 || n > 177 || n * n != ar.size())
        continue;
      Grid g;
      g.w = g.h = n;
      g.text = w["spec"].toArray().first().toString();
      for (auto v : ar)
        g.bits.append(char(v.toInt() == 1));
      g.base = g.bits;
      add(g, a["name"].toString());
    }
    if (start == tabs->count())
      return false;
    if (o.contains("script"))
      script->setPlainText(o["script"].toString());
    if (o.contains("draft"))
      source->setPlainText(o["draft"].toString());
    report = o["report"].toString();
    return true;
  }
  void saveProject(bool as) {
    QString file = project;
    if (as || file.isEmpty())
      file = QFileDialog::getSaveFileName(this,
                                          L22("保存全部标签", "Save all tabs"),
                                          {}, "Matrix Studio (*.mstudio)");
    if (file.isEmpty())
      return;
    if (put(file, state())) {
      project = file;
      say("已保存 " + file);
    } else
      say("保存失败，检查目录权限");
  }
  void snapshot() {
    if (!tabs->count())
      return;
    auto b = state();
    if (Pref::recover(b) && put(dataDir + "/recovery.json", b)) {
      dirty = false;
      settings.setValue("backupNewer", true);
      settings.sync();
    }
    if (!db)
      return;
    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(db, "insert into snapshots(data) values (?)", -1,
                           &stmt, nullptr) != SQLITE_OK)
      return;
    sqlite3_bind_blob(stmt, 1, b.data(), b.size(), SQLITE_TRANSIENT);
    if (sqlite3_step(stmt) == SQLITE_DONE) {
      dirty = false;
      settings.setValue("backupNewer", false);
    }
    sqlite3_finalize(stmt);
    sqlite3_exec(db,
                 "delete from snapshots where id not in(select id from "
                 "snapshots order by id desc limit 20)",
                 nullptr, nullptr, nullptr);
  }
  QByteArray recent(int offset = 0) {
    sqlite3_stmt *s = nullptr;
    QByteArray b;
    if (db &&
        sqlite3_prepare_v2(
            db, "select data from snapshots order by id desc limit 1 offset ?",
            -1, &s, nullptr) == SQLITE_OK) {
      sqlite3_bind_int(s, 1, offset);
      if (sqlite3_step(s) == SQLITE_ROW)
        b = QByteArray(static_cast<const char *>(sqlite3_column_blob(s, 0)),
                       sqlite3_column_bytes(s, 0));
      sqlite3_finalize(s);
    }
    return b;
  }
  void inspect() {
    auto c = cur();
    if (!c)
      return;
    QString r = readCode(c->g.render(), true);
    say(r.isEmpty() ? L22("未识别，请检查结构和损坏程度",
                          "Not decoded. Check the pattern for damage.")
                    : r);
  }
  void shortcuts() {
    QString n =
        QInputDialog::getItem(this, L22("快捷键", "Shortcuts"),
                              L22("命令", "Command"), actions.keys(), 0, false);
    if (n.isEmpty())
      return;
    QDialog dlg(this);
    QVBoxLayout l(&dlg);
    auto edit = new QKeySequenceEdit(actions[n]->shortcut());
    l.addWidget(edit);
    l.addWidget(button("保存 · " + n, [&] { dlg.accept(); }));
    if (dlg.exec()) {
      auto key = edit->keySequence();
      for (auto a : actions)
        if (!key.isEmpty() && a != actions[n] && a->shortcut() == key) {
          say("快捷键已被占用：" + a->text());
          return;
        }
      settings.setValue("keys/" + n, key.toString());
      actions[n]->setShortcut(key);
    }
  }
  void closeEvent(QCloseEvent *e) override {
    if (pool.activeThreadCount()) {
      cancel = true;
      paused = false;
      say("正在停止任务，结束后请再次关闭");
      e->ignore();
      return;
    }
    if (dirty)
      snapshot();
    if (dirty &&
        QMessageBox::question(this, "未存档", "自动存档失败，仍退出？") !=
            QMessageBox::Yes) {
      e->ignore();
      return;
    }
    settings.setValue("sessionOpen", false);
    settings.setValue("dock", saveState());
    settings.setValue("geometry", saveGeometry());
    e->accept();
  }
  ~Window() {
    for (auto j : jobs)
      if (j->state == 1)
        j->state = 2;
    workers.waitForDone();
    saveJobs();
    cancel = true;
    paused = false;
    pool.waitForDone();
    if (db)
      sqlite3_close(db);
  }
#include "tools.inc"
  Window(QString file = {}) {
    setWindowTitle("矩阵工坊  /  Matrix Studio Desktop   ·   离线工作站");
    resize(1350, 870);
    setDockNestingEnabled(true);
    pool.setMaxThreadCount(3);
    sqlite3_open((dataDir + "/history.db").toUtf8().constData(), &db);
    if (db)
      sqlite3_exec(db,
                   "create table if not exists snapshots(id integer primary "
                   "key,data blob)",
                   nullptr, nullptr, nullptr);
    auto fileMenu = menuBar()->addMenu(L22("文件", "File")),
         edit = menuBar()->addMenu(L22("编辑", "Edit"));
    view = menuBar()->addMenu(L22("视图", "View"));
    auto tools = menuBar()->addMenu(L22("工具", "Tools")),
         run = menuBar()->addMenu(L22("任务", "Jobs")),
         help = menuBar()->addMenu(L22("帮助", "Help"));
    auto bar = addToolBar(L22("常用", "Toolbar"));
    bar->setObjectName("mainbar");
    auto top = [&](QMenu *m, QString title, QString key,
                   std::function<void()> fn) {
      bar->addAction(act(m, title, key, fn));
    };
    top(fileMenu, L22("新建编码", "New code"), "Ctrl+N", [this] { newDoc(); });
    top(fileMenu, L22("打开", "Open"), "Ctrl+O", [this] {
      QString f =
          QFileDialog::getOpenFileName(this, L22("追加工程", "Append project"),
                                       {}, "工程 (*.mstudio *.json)");
      if (!f.isEmpty() && !openData(get(f)))
        say("不支持的工程");
    });
    top(fileMenu, L22("保存", "Save"), "Ctrl+S",
        [this] { saveProject(false); });
    act(fileMenu, L22("另存为", "Save as"), "Ctrl+Shift+S",
        [this] { saveProject(true); });
    act(fileMenu, L22("存档快照", "Snapshot"), "", [this] { snapshot(); });
    act(fileMenu, L22("恢复历史副本", "Recover snapshot"), "", [this] {
      bool ok;
      int i = QInputDialog::getInt(
          this, L22("历史记录", "History"),
          L22("倒数第几个版本", "Revision from latest"), 1, 1, 20, 1, &ok);
      if (ok && !openData(recent(i - 1)))
        say(L22("没有该快照", "Snapshot unavailable"));
    });
    top(fileMenu, L22("导出 PNG", "Export PNG"), "Ctrl+E", [this] {
      if (!cur())
        return;
      auto f = QFileDialog::getSaveFileName(this, L22("导出", "Export"), {},
                                            "PNG (*.png)");
      if (!f.isEmpty())
        say(cur()->g.render(10).save(f) ? L22("已导出", "Exported")
                                        : L22("导出失败", "Export failed"));
    });
    top(edit, L22("撤销", "Undo"), "Ctrl+Z", [this] {
      if (cur())
        cur()->undo();
    });
    top(edit, L22("重做", "Redo"), "Ctrl+Y", [this] {
      if (cur())
        cur()->undo(true);
    });
    act(edit, L22("配置快捷键", "Keyboard shortcuts"), "Ctrl+K",
        [this] { shortcuts(); });
    top(view, L22("放大", "Zoom in"), "Ctrl+=", [this] {
      if (cur())
        cur()->magnify(50);
    });
    top(view, L22("适应", "Fit"), "Ctrl+0", [this] {
      if (cur())
        cur()->magnify(0);
    });
    top(tools, L22("解码校验", "Verify"), "F6", [this] { inspect(); });
    top(tools, L22("读图", "Scan image"), "F7", [this] {
      auto f =
          QFileDialog::getOpenFileName(this, L22("打开图像", "Open image"), {},
                                       "图片 (*.png *.jpg *.bmp *.jpeg)");
      if (!f.isEmpty()) {
        auto r = readCode(QImage(f), true);
        say(r.isEmpty() ? L22("图像未识别", "Image not decoded") : r);
      }
    });
    setCentralWidget(tabs);
    tabs->setTabsClosable(true);
    tabs->setMovable(true);
    connect(tabs, &QTabWidget::currentChanged, this, [this] { list(); });
    connect(tabs->tabBar(), &QTabBar::tabMoved, this, [this] {
      list();
      dirty = true;
    });
    connect(docs, &QListWidget::currentRowChanged, tabs,
            &QTabWidget::setCurrentIndex);
    connect(tabs, &QTabWidget::tabCloseRequested, this, [this](int i) {
      if (tabs->count() <= 1) {
        say("至少保留一个画布");
        return;
      }
      snapshot();
      auto w = tabs->widget(i);
      tabs->removeTab(i);
      w->deleteLater();
      list();
      dirty = true;
    });
    act(fileMenu, L22("关闭当前标签", "Close tab"), "Ctrl+W",
        [this] { emit tabs->tabCloseRequested(tabs->currentIndex()); });
    panel(L22("资源 · 文档", "Documents"), Qt::LeftDockWidgetArea, docs);
    auto form = new QWidget;
    auto f = new QFormLayout(form);
    type->addItems(names);
    ecc->addItems({"L", "M", "Q", "H"});
    ecc->setCurrentIndex(1);
    mask->addItem(L22("自动", "Auto"));
    for (int i = 0; i < 8; i++)
      mask->addItem(QString::number(i));
    version->setRange(0, 40);
    version->setSpecialValueText(L22("自动", "Auto"));
    source->setMaximumHeight(110);
    f->addRow(L22("码制", "Format"), type);
    f->addRow(source);
    f->addRow(L22("QR 版本", "QR version"), version);
    f->addRow(L22("QR 纠错", "QR ECC"), ecc);
    f->addRow(L22("QR 掩码", "QR mask"), mask);
    f->addRow(button(L22("生成到新标签", "Generate in new tab"),
                     [this] { newDoc(); }));
    panel(L22("编码器", "Encoder"), Qt::LeftDockWidgetArea, form);
    auto props = new QWidget;
    auto pl = new QVBoxLayout(props);
    tool->addItems({L22("黑色画笔", "Black brush"),
                    L22("白色画笔", "White brush"), L22("反转", "Toggle"),
                    L22("恢复原稿笔", "Restore brush"), L22("直线", "Line"),
                    L22("矩形填充", "Rectangle")});
    lines->setChecked(true);
    diff->setChecked(true);
    pl->addWidget(info);
    pl->addWidget(tool);
    for (auto b : {lines, diff, original}) {
      pl->addWidget(b);
      connect(b, &QCheckBox::toggled, this, [this] { sync(); });
    }
    connect(tool, &QComboBox::currentIndexChanged, this, [this] { sync(); });
    pl->addWidget(button(L22("恢复原稿", "Restore original"), [this] {
      if (auto c = cur()) {
        c->remember();
        c->g.bits = c->g.base;
        c->finish();
      }
    }));
    panel(L22("图层与画笔", "Layers and brushes"), Qt::RightDockWidgetArea,
          props);
    logbox->setReadOnly(true);
    logbox->setMaximumBlockCount(500);
    auto output = static_cast<QDockWidget *>(
        panel(L22("运行日志", "Log"), Qt::BottomDockWidgetArea, logbox));
    setupTools(tools, run, output);
    advanced(output);
    auto pro = menuBar()->addMenu(L22("设计 2.2", "Design 2.2"));
    act(pro, L22("设计与检测", "Design and inspect"), "F9", [this] {
      if (cur())
        Design::studio(this, cur()->g, source->toPlainText());
    });
    act(pro, L22("十二码制实验课", "12 symbol labs"), "F10", [this] {
      Field::tour(this, type->currentIndex(), [this](Grid g) { add(g); });
    });
    setWindowTitle(L22("矩阵工坊 2.2.0 · 离线工作站",
                       "Matrix Studio 2.2.0 · Offline Workstation"));
    act(view, "设置 / Settings", "Ctrl+,", [this] {
      if (Pref::config(this, settings))
        autosave.start(settings.value("save", 5).toInt() * 1000);
    });
    act(help, L22("检查更新（连接 GitHub）", "Check updates (GitHub)"), "",
        [this] { Pref::check(this); });
    act(view, L22("恢复默认布局", "Reset layout"), "",
        [this] { restoreState(defaults); });
    act(view, L22("保存自定义布局", "Save layout"), "",
        [this] { settings.setValue("custom", saveState()); });
    act(view, L22("加载自定义布局", "Load layout"), "",
        [this] { restoreState(settings.value("custom").toByteArray()); });
    act(help, L22("离线使用手册", "Offline guide"), "F1", [] {
      QDesktopServices::openUrl(QUrl::fromLocalFile(root + "/Guide.html"));
    });
    defaults = saveState();
    restoreGeometry(settings.value("geometry").toByteArray());
    restoreState(settings.value("dock").toByteArray());
    for (auto d : findChildren<QDockWidget *>())
      if (d->isFloating() && !QGuiApplication::screenAt(d->geometry().center()))
        d->setFloating(false);
    bool crash = settings.value("sessionOpen", false).toBool();
    settings.setValue("sessionOpen", true);
    settings.sync();
    if (file.isEmpty() || !openData(get(file))) {
      if(settings.value("backupNewer",false).toBool()) {
        auto latest = get(dataDir+"/recovery.json");
        if(Pref::recover(latest)) openData(latest);
      }
      for (int j = 0; j < 20 && !tabs->count(); j++) {
        auto candidate = recent(j);
        if (Pref::recover(candidate) && openData(candidate))
          break;
      }
      if (!tabs->count()) {
        auto backup = get(dataDir + "/recovery.json");
        if (!Pref::recover(backup) || !openData(backup))
          newDoc();
      }
      if (crash)
        say(L22("上次未正常退出，已尝试恢复最近有效快照。",
                "Unclean exit: attempted recovery from last valid snapshot."));
    }
    connect(source, &QPlainTextEdit::textChanged, this,
            [this] { dirty = true; });
    connect(script, &QPlainTextEdit::textChanged, this,
            [this] { dirty = true; });
    connect(&autosave, &QTimer::timeout, this, [this] {
      if (dirty)
        snapshot();
    });
    autosave.start(1000 * qBound(2, settings.value("save", 5).toInt(), 300));
    auto bounds = screen()->availableGeometry();
    resize(size().boundedTo(bounds.size()));
    say(L22("就绪 · 右键填白，滚轮缩放，F1 查看使用手册",
            "Ready · Right click for white, wheel to zoom, F1 for help"));
  }
};
#include "entry.inc"
