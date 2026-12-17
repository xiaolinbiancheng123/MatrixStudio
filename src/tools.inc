int lessonPos = 0;
QPointer<Canvas> student;
QByteArray before;
QTimer playback;
QPlainTextEdit *batch = new QPlainTextEdit;
QSpinBox *reps = new QSpinBox, *damage = new QSpinBox;
QFutureWatcher<QString> watcher;
QLabel *chart = new QLabel;
void teach(int cmd) {
  auto c = cur();
  if (!c || c->path.isEmpty()) {
    say("请选标准 QR 画布");
    return;
  }
  if (cmd == 0) {
    playback.stop();
    student = c;
    lessonPos = 0;
    c->remember();
    before = c->g.bits;
    c->g.bits = c->g.base;
    for (int i : c->path)
      c->g.bits[i] = 0;
    original->setChecked(false);
    diff->setChecked(false);
  } else if (student != c) {
    playback.stop();
    say("先开始本页课程");
    return;
  } else if (cmd == 5) {
    playback.stop();
    c->g.bits = before;
    c->mark = -1;
    student = nullptr;
    c->finish();
    guide->setText("已返回练习前");
    return;
  } else if (lessonPos < c->path.size()) {
    int i = c->path[lessonPos];
    if ((cmd == 1 || cmd == 2) && cmd - 1 != c->g.base[i]) {
      guide->setText("这一格不对，请重试或跳过。");
      return;
    }
    int end = qMin(int(c->path.size()), cmd == 3   ? lessonPos + 8
                                        : cmd == 4 ? int(c->path.size())
                                                   : lessonPos + 1);
    while (lessonPos < end) {
      int j = c->path[lessonPos++];
      c->g.bits[j] = c->g.base[j];
    }
  }
  if (lessonPos >= c->path.size()) {
    playback.stop();
    c->mark = -1;
    guide->setText("填图结束 · F6 核验实图");
  } else {
    int i = c->mark = c->path[lessonPos];
    guide->setText(QString("蛇形填图 %1 / "
                           "%2\n从右下向上，两列一组\n跳过固定图案，填写掩码后"
                           "的位\n坐标 (%3,%4) · 应填 %5")
                       .arg(lessonPos + 1)
                       .arg(c->path.size())
                       .arg(i % c->g.w)
                       .arg(i / c->g.w)
                       .arg(int(c->g.base[i])));
  }
  c->finish();
}
static int luaQR(lua_State *L) {
  auto out = static_cast<QList<Grid> *>(lua_touserdata(L, lua_upvalueindex(1)));
  if (out->size() >= 32)
    return luaL_error(L, "limit 32");
  const char *t = luaL_checkstring(L, 1);
  int v = int(luaL_optinteger(L, 2, 0));
  if (v < 0 || v > 40 || strlen(t) > 2953)
    return luaL_error(L, "invalid QR input");
  out->append(generate(QString::fromUtf8(t), 0, v));
  return 0;
}
static void *alloc(void *ud, void *p, size_t old, size_t n) {
  auto &size = *static_cast<size_t *>(ud);
  if (!p)
    old = 0;
  if (!n) {
    free(p);
    size -= old;
    return nullptr;
  }
  if (n > 8388608 || size - old + n > 8388608)
    return nullptr;
  auto q = realloc(p, n);
  if (q)
    size = size - old + n;
  return q;
}
void luaRun(QString s) {
  if (s.size() > 64000)
    return;
  size_t size = 0;
  auto L = lua_newstate(alloc, &size, 42);
  if (!L)
    return;
  QList<Grid> out;
  lua_pushlightuserdata(L, &out);
  lua_pushcclosure(L, luaQR, 1);
  lua_setglobal(L, "qr");
  lua_sethook(
      L, [](lua_State *l, lua_Debug *) { luaL_error(l, "instruction limit"); },
      LUA_MASKCOUNT, 300000);
  auto b = s.toUtf8();
  if (luaL_loadbufferx(L, b.constData(), b.size(), "studio", "t") ||
      lua_pcall(L, 0, 0, 0))
    say(QString::fromUtf8(lua_tostring(L, -1)));
  else
    for (auto &g : out)
      add(g);
  lua_close(L);
}
void camera() {
  if (QMediaDevices::videoInputs().isEmpty()) {
    say("未检测到可用摄像头");
    return;
  }
  QDialog dialog(this);
  dialog.setWindowTitle("实时取景 · 关闭即停止");
  QVBoxLayout l(&dialog);
  QLabel preview, result;
  preview.setMinimumSize(640, 360);
  l.addWidget(&preview);
  l.addWidget(&result);
  QCamera cam(QMediaDevices::defaultVideoInput());
  QMediaCaptureSession session;
  QVideoSink sink;
  session.setCamera(&cam);
  session.setVideoSink(&sink);
  QElapsedTimer tick;
  tick.start();
  connect(&sink, &QVideoSink::videoFrameChanged, &dialog,
          [&](const QVideoFrame &f) {
            if (tick.elapsed() < 140)
              return;
            tick.restart();
            auto im = f.toImage().scaled(640, 480, Qt::KeepAspectRatio);
            preview.setPixmap(QPixmap::fromImage(im));
            result.setTextFormat(Qt::PlainText);
            result.setText(readCode(im, true));
          });
  cam.start();
  dialog.exec();
  cam.stop();
}
void task(bool experiment) {
  if (watcher.isRunning()) {
    say("已有任务运行");
    return;
  }
  QString folder;
  if (!experiment) {
    folder = QFileDialog::getExistingDirectory(this, "选择输出父目录");
    if (folder.isEmpty())
      return;
    folder += "/Matrix-" +
              QDateTime::currentDateTime().toString("yyyyMMdd-hhmmsszzz");
    if (!QDir().mkpath(folder)) {
      say("创建目录失败");
      return;
    }
  }
  QStringList items = batch->toPlainText().split('\n', Qt::SkipEmptyParts);
  int k = type->currentIndex(), loops = reps->value(),
      maxDamage = damage->value();
  auto s = source->toPlainText();
  if (experiment && !generate(s, 0, 5, 3).w) {
    say("实验固定 V5，请缩短正文");
    return;
  }
  if (!experiment && items.isEmpty()) {
    say("请在批量面板输入内容");
    return;
  }
  cancel = false;
  paused = false;
  progress->setValue(0);
  auto fn = [this, experiment, k, items, folder, s, loops, maxDamage]() {
    QString csv =
        experiment ? "level,flips,success,trials,percent\n" : "index,status\n";
    int done = 0, total = experiment ? loops * 4 * 6 : items.size();
    auto wait = [&]() {
      while (paused && !cancel)
        QThread::msleep(50);
      return !cancel;
    };
    auto update = [&]() {
      int p = 100 * (++done) / total;
      QMetaObject::invokeMethod(
          this, [this, p] { progress->setValue(p); }, Qt::QueuedConnection);
    };
    if (experiment) {
      for (int l = 0; l < 4; l++) {
        auto orig = generate(s, 0, 5, l, 0);
        auto ids = pathFor(orig.w);
        for (int t = 0; t < 6; t++) {
          int flips = maxDamage * t / 5, ok = 0;
          for (int j = 0; j < loops; j++) {
            if (!wait())
              return csv;
            Grid g = orig;
            auto p = ids;
            std::mt19937 rand(42 + j + t * loops);
            std::shuffle(p.begin(), p.end(), rand);
            for (int i = 0; i < qMin(flips, int(p.size())); i++)
              g.bits[p[i]] ^= 1;
            ok += readCode(g.render(5)) == s;
            update();
          }
          csv += QString("%1,%2,%3,%4,%5\n")
                     .arg(QString("LMQH")[l])
                     .arg(flips)
                     .arg(ok)
                     .arg(loops)
                     .arg(100. * ok / loops, 0, 'f', 1);
        }
      }
    } else {
      for (int i = 0; i < items.size(); i++) {
        if (!wait())
          return csv;
        auto g = generate(items[i], k);
        bool ok =
            g.w && g.render().save(folder + QString("/%1.png").arg(i + 1, 5, 10,
                                                                   QChar('0')));
        csv += QString::number(i + 1) + (ok ? ",OK\n" : ",FAIL\n");
        update();
      }
      put(folder + "/results.csv", csv.toUtf8());
    }
    return csv;
  };
  watcher.setFuture(QtConcurrent::run(&pool, fn));
}
void graph() {
  QPixmap pix(410, 160);
  pix.fill(QColor("#101d29"));
  QPainter p(&pix);
  QStringList colors = {"#73edbe", "#79b4ff", "#fbb663", "#e78cef"};
  int i = 0;
  for (auto row : report.split('\n')) {
    auto f = row.split(',');
    if (f.size() != 5 || f[0].size() != 1)
      continue;
    int k = QString("LMQH").indexOf(f[0]);
    if (k < 0)
      continue;
    int h = int(f[4].toDouble());
    p.fillRect(10 + i * 16, 130 - h, 12, h, QColor(colors[k]));
    p.setPen(Qt::white);
    p.drawText(10 + i * 16, 149, f[0]);
    i++;
  }
  p.drawText(12, 20, "V5   /   0–100%     •     L    M    Q    H");
  p.end();
  chart->setPixmap(pix);
}
void exportReport(QString ext) {
  if (report.isEmpty()) {
    say("请先完成实验或批量任务");
    return;
  }
  auto f = QFileDialog::getSaveFileName(this, L22("导出", "Export"), {},
                                        "Report (*." + ext + ")");
  if (f.isEmpty())
    return;
  QString html = "<h1>Matrix Studio</h1><p>QR: Version 5 · Mask 0 · seed 42 + "
                 "trial + step × trials</p><pre>" +
                 report.toHtmlEscaped() + "</pre>";
  if (ext == "pdf") {
    QPdfWriter writer(f);
    QTextDocument doc;
    doc.setHtml(html);
    doc.print(&writer);
  } else if (!put(f, ext == "html" ? html.toUtf8() : report.toUtf8()))
    say("写入失败");
}
void setupTools(QMenu *tools, QMenu *run, QDockWidget *out) {
  auto dock = [&](QString title, QWidget *w) {
    auto d =
        static_cast<QDockWidget *>(panel(title, Qt::BottomDockWidgetArea, w));
    tabifyDockWidget(out, d);
    return d;
  };
  auto tut = new QWidget;
  auto t = new QVBoxLayout(tut);
  t->addWidget(guide);
  guide->setWordWrap(true);
  guide->setText(
      L22("标准 QR · 保留结构，逐位练习", "QR practice · Fill data modules"));
  auto grid = new QGridLayout;
  t->addLayout(grid);
  QStringList labels = {L22("开始", "Start"),   L22("白 0", "White 0"),
                        L22("黑 1", "Black 1"), L22("跳 8 位", "Skip 8 bits"),
                        L22("完成", "Finish"),  L22("还原", "Revert")};
  for (int i = 0; i < labels.size(); i++)
    grid->addWidget(button(labels[i], [this, i] { teach(i); }), i / 2, i % 2);
  grid->addWidget(button(L22("播放 / 暂停", "Play / pause"),
                         [this] {
                           if (playback.isActive())
                             playback.stop();
                           else if (student && student == cur())
                             playback.start(45);
                         }),
                  3, 0, 1, 2);
  connect(&playback, &QTimer::timeout, this, [this] { teach(6); });
  panel(L22("手搓教程", "Fill QR by hand"), Qt::RightDockWidgetArea, tut);
  auto binary = new QWidget;
  auto bl = new QVBoxLayout(binary);
  bl->addWidget(bin);
  auto row = new QHBoxLayout;
  bl->addLayout(row);
  row->addWidget(button(L22("正文 → UTF-8 位串", "Text to UTF-8 bits"), [this] {
    QStringList a;
    for (unsigned char x : source->toPlainText().toUtf8())
      a << QString::number(x, 2).rightJustified(8, '0');
    bin->setPlainText(a.join(' '));
  }));
  row->addWidget(button(L22("位串 → 正文", "Bits to text"), [this] {
    auto s = bin->toPlainText().remove(QRegularExpression("\\s"));
    if (s.size() % 8 || s.contains(QRegularExpression("[^01]"))) {
      say("需要完整字节");
      return;
    }
    QByteArray a;
    for (int i = 0; i < s.size(); i += 8)
      a.append(char(s.mid(i, 8).toInt(nullptr, 2)));
    source->setPlainText(QString::fromUtf8(a));
  }));
  row->addWidget(button(L22("查看文件分页", "Read file page"), [this] {
    auto path = QFileDialog::getOpenFileName(this);
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
      return;
    bool ok;
    auto pos = QInputDialog::getText(this, "字节偏移", "起始字节",
                                     QLineEdit::Normal, "0", &ok)
                   .toLongLong();
    if (ok && f.seek(pos))
      bin->setPlainText(f.read(4096).toHex(' '));
  }));
  dock(L22("二进制", "Binary"), binary);
  script->setPlainText(
      "-- qr(文本, 版本) · 0 自动\nfor i=1,3 do\n  qr('Matrix-' .. i, 2)\nend");
  dock(L22("Lua 脚本", "Lua script"), script);
  batch->setPlaceholderText(
      L22("每行一条，按左侧码制生成 PNG",
          "One entry per line. Select a format at left."));
  dock(L22("批量输入", "Batch input"), batch);
  auto exp = new QWidget;
  auto el = new QHBoxLayout(exp);
  auto ef = new QFormLayout;
  el->addLayout(ef);
  reps->setRange(1, 1000);
  reps->setValue(5);
  damage->setRange(5, 500);
  damage->setValue(50);
  ef->addRow(L22("每档样本", "Trials per step"), reps);
  ef->addRow(L22("最大翻转格数", "Maximum flips"), damage);
  ef->addRow(button(L22("开始 · V5 四级对比", "Run V5 ECC comparison"),
                    [this] { task(true); }));
  ef->addRow(progress);
  el->addWidget(chart);
  dock(L22("纠错实验", "ECC trials"), exp);
  act(tools, L22("摄像头扫码", "Camera scanner"), "F8", [this] { camera(); });
  act(tools, L22("翻转随机数据位", "Flip random data bits"), "", [this] {
    auto c = cur();
    if (!c || c->path.isEmpty())
      return;
    auto ids = c->path;
    std::shuffle(ids.begin(), ids.end(), *QRandomGenerator::global());
    c->remember();
    for (int i = 0; i < qMin(damage->value(), int(ids.size())); i++)
      c->g.bits[ids[i]] ^= 1;
    c->finish();
  });
  act(tools, L22("从扫码结果重新编码", "Re-encode decoded text"), "", [this] {
    if (!cur())
      return;
    auto r = readCode(cur()->g.render());
    if (r.isEmpty())
      say("无法读取原始内容");
    else
      add(generate(r), "恢复内容 · 新编码");
  });
  act(run, L22("运行 Lua", "Run Lua"), "F5",
      [this] { luaRun(script->toPlainText()); });
  act(run, L22("管理 Lua 插件", "Manage plugins"), "", [this] { manager(); });
  act(run, L22("批量生成", "Batch generation"), "Ctrl+B",
      [this] { task(false); });
  act(run, L22("暂停或继续", "Pause / resume"), "", [this] {
    paused = !paused;
    say(paused ? "已请求暂停" : L22("继续", "Continue"));
  });
  act(run, L22("取消任务", "Cancel job"), "", [this] {
    cancel = true;
    paused = false;
  });
  for (QString ext : QStringList{"csv", "html", "pdf"})
    act(run, L22("导出 ", "Export ") + ext, "",
        [this, ext] { exportReport(ext); });
  connect(&watcher, &QFutureWatcher<QString>::finished, this, [this] {
    report = watcher.result();
    dirty = true;
    say((cancel ? "已停止\n" : "任务完成\n") + report.left(2000));
    if (report.startsWith("level"))
      graph();
  });
  out->raise();
}
