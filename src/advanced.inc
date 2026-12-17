struct Job {
  QString folder;
  QStringList lines;
  int kind = 0;
  std::atomic_int pos = 0, state = 0;
};
QList<std::shared_ptr<Job>> jobs;
QListWidget *queue = new QListWidget;
QThreadPool workers;
void launchJob(std::shared_ptr<Job> j) {
  if (j->state == 1 || j->state == 2)
    return;
  j->state = 1;
  workers.start([j] {
    while (j->pos < j->lines.size() && j->state == 1) {
      int i = j->pos;
      auto g = generate(j->lines[i], j->kind);
      QString name =
          j->folder + QString("/%1.png").arg(i + 1, 6, 10, QChar('0'));
      QSaveFile f(name);
      if (!g.w || !f.open(QIODevice::WriteOnly) ||
          !g.render().save(&f, "PNG") || !f.commit() ||
          !put(j->folder + "/progress", QByteArray::number(i + 1))) {
        j->state = 4;
        return;
      }
      j->pos++;
    }
    j->state = j->pos == j->lines.size() ? 3 : 0;
  });
}
void saveJobs() {
  QJsonArray a;
  for (auto j : jobs)
    if (j->state != 3)
      a.append(j->folder);
  put(dataDir + "/jobs.json", QJsonDocument(a).toJson());
}
void addJob(QString dir) {
  auto o = QJsonDocument::fromJson(get(dir + "/job.json")).object();
  auto j = std::make_shared<Job>();
  j->folder = dir;
  j->lines = o["input"].toVariant().toStringList();
  j->kind = o["kind"].toInt();
  j->pos = get(dir + "/progress").toInt();
  if (j->lines.isEmpty() || j->pos < 0 || j->pos >= j->lines.size())
    return;
  jobs << j;
  queue->addItem(dir);
}
void debugger() {
  QDialog d(this);
  d.setWindowTitle("Lua 单步 · 每次停在即将执行的行");
  d.resize(790, 620);
  QVBoxLayout l(&d);
  auto code = new QPlainTextEdit(script->toPlainText());
  auto log = new QPlainTextEdit;
  log->setReadOnly(true);
  l.addWidget(code);
  l.addWidget(log);
  auto br = new QSpinBox;
  br->setPrefix("断点行（0 忽略） ");
  br->setRange(0, 64000);
  l.addWidget(br);
  QList<Grid> out;
  size_t size = 0;
  lua_State *L = nullptr, *co = nullptr;
  bool done = false;
  auto reset = [&] {
    if (L)
      lua_close(L);
    L = co = nullptr;
    size = 0;
    done = false;
    out.clear();
    code->setReadOnly(false);
    log->clear();
  };
  auto step = [&](bool run) {
    if (done)
      return;
    if (!L) {
      L = lua_newstate(alloc, &size, 42);
      if (!L)
        return;
      co = lua_newthread(L);
      lua_pushlightuserdata(co, &out);
      lua_pushcclosure(co, luaQR, 1);
      lua_setglobal(co, "qr");
      auto src = code->toPlainText().toUtf8();
      if (src.size() > 64000 ||
          luaL_loadbufferx(co, src.constData(), src.size(), "debug", "t")) {
        log->setPlainText(src.size() > 64000
                              ? "源码过长"
                              : QString::fromUtf8(lua_tostring(co, -1)));
        done = true;
        return;
      }
      code->setReadOnly(true);
      lua_sethook(
          co,
          [](lua_State *s, lua_Debug *a) {
            if (a->event == LUA_HOOKCOUNT)
              luaL_error(s, "instruction limit");
            else
              lua_yield(s, 0);
          },
          LUA_MASKLINE | LUA_MASKCOUNT, 300000);
    }
    for (int n = 0; n < 10000; n++) {
      int ret = 0, status = lua_resume(co, nullptr, 0, &ret);
      if (status != LUA_YIELD) {
        done = true;
        if (status == LUA_OK) {
          log->appendPlainText("正常结束，生成标签 " +
                               QString::number(out.size()));
          for (auto g : out)
            add(g);
        } else
          log->appendPlainText(QString::fromUtf8(lua_tostring(co, -1)));
        return;
      }
      lua_Debug ar{};
      if (lua_getstack(co, 0, &ar) && lua_getinfo(co, "l", &ar)) {
        if (run && ar.currentline != br->value() && n < 9999)
          continue;
        auto c = QTextCursor(
            code->document()->findBlockByNumber(ar.currentline - 1));
        c.select(QTextCursor::LineUnderCursor);
        code->setTextCursor(c);
        log->setPlainText(
            QString("行 %1 · 暂存 %2 张").arg(ar.currentline).arg(out.size()));
        for (int k = 1; k < 64; k++) {
          const char *name = lua_getlocal(co, &ar, k);
          if (!name)
            break;
          auto value = lua_tostring(co, -1);
          log->appendPlainText(
              QString::fromUtf8(name) + " = " +
              QString::fromUtf8(value ? value : luaL_typename(co, -1))
                  .left(200));
          lua_pop(co, 1);
        }
        return;
      }
    }
  };
  auto buttons = new QHBoxLayout;
  l.addLayout(buttons);
  buttons->addWidget(button(L22("单步", "Step"), [&] { step(false); }));
  buttons->addWidget(button(L22("继续", "Continue"), [&] { step(true); }));
  buttons->addWidget(button(L22("停止并重置", "Stop and reset"), reset));
  buttons->addWidget(button(L22("写回脚本", "Apply to script"), [&] {
    script->setPlainText(code->toPlainText());
  }));
  d.exec();
  reset();
}
void manager() {
  QDialog d(this);
  d.setWindowTitle("插件管理 · 禁用后不运行，移除只取消注册");
  d.resize(680, 520);
  QVBoxLayout l(&d);
  auto list = new QListWidget;
  auto preview = new QPlainTextEdit;
  preview->setReadOnly(true);
  l.addWidget(list);
  l.addWidget(preview);
  QDir pd(root + "/Plugins");
  auto names = pd.entryList({"*.lua"}, QDir::Files);
  auto redraw = [&] {
    list->clear();
    for (auto n : names) {
      auto item = new QListWidgetItem(n, list);
      item->setCheckState(settings.value("enabled/" + n, true).toBool()
                              ? Qt::Checked
                              : Qt::Unchecked);
    }
    list->setCurrentRow(0);
  };
  QObject::connect(list, &QListWidget::currentTextChanged, &d, [&](QString n) {
    preview->setPlainText(QString::fromUtf8(get(pd.filePath(n))));
  });
  QObject::connect(list, &QListWidget::itemChanged, &d,
                   [&](QListWidgetItem *i) {
                     settings.setValue("enabled/" + i->text(),
                                       i->checkState() == Qt::Checked);
                   });
  redraw();
  l.addWidget(button(L22("安装本地 Lua 文件", "Install local Lua file"), [&] {
    auto f = QFileDialog::getOpenFileName(&d, "安装", {}, "Lua (*.lua)");
    if (f.isEmpty())
      return;
    auto n = QFileInfo(f).fileName();
    if (!n.endsWith(".lua", Qt::CaseInsensitive) ||
        QFileInfo(f).size() > 64000 || !QFile::copy(f, pd.filePath(n))) {
      QMessageBox::warning(&d, "安装失败", "同名文件、文件过大或目录不可写");
      return;
    }
    names << n;
    settings.setValue("enabled/" + n, false);
    redraw();
  }));
  l.addWidget(button(L22("移除到插件备份目录", "Move to backup folder"), [&] {
    if (!list->currentItem())
      return;
    auto n = list->currentItem()->text();
    if (QMessageBox::question(&d, "移除",
                              n + " 将移动到插件备份目录，是否继续？") !=
        QMessageBox::Yes)
      return;
    QDir().mkpath(dataDir + "/PluginBackup");
    QFileInfo info(pd.filePath(n));
    if (info.isSymLink() || info.canonicalPath() != pd.canonicalPath())
      return;
    auto dst =
        dataDir + "/PluginBackup/" + QUuid::createUuid().toString() + "-" + n;
    if (QFile::rename(info.canonicalFilePath(), dst)) {
      names.removeAll(n);
      redraw();
    }
  }));
  l.addWidget(button(L22("运行勾选的当前项", "Run enabled selection"), [&] {
    if (list->currentItem() &&
        list->currentItem()->checkState() == Qt::Checked) {
      luaRun(preview->toPlainText());
      d.accept();
    }
  }));
  d.exec();
}
void advanced(QDockWidget *output) {
  auto m = menuBar()->addMenu(L22("进阶工作台", "Advanced"));
  auto deliver = [this](Grid g) { add(g, "工作台 · " + g.text.left(16)); };
  act(m, L22("十四步手搓课", "14-step QR course"), "Ctrl+1",
      [=, this] { Lab::lesson(this, source->toPlainText(), deliver); });
  act(m, L22("有限域与 RS", "GF and RS"), "Ctrl+2",
      [this] { Lab::calc(this); });
  act(m, L22("RS 反解与纠错", "RS decoder"), "Ctrl+Shift+2",
      [this] { Lab::decoder(this); });
  act(m, L22("十二码制反读", "Read 12 formats"), "Ctrl+3", [this] {
    if (cur())
      Lab::inspector(this, cur()->g);
  });
  act(m, L22("图层与选区", "Layers and selection"), "Ctrl+4", [=, this] {
    if (cur())
      Lab::layers(this, cur()->g, deliver);
  });
  act(m, L22("四角修复与滤镜", "Rectify and filter"), "Ctrl+5", [=, this] {
    if (cur())
      Lab::workshop(this, cur()->g, deliver);
  });
  act(m, L22("文件分页编辑", "Hex editor"), "Ctrl+6",
      [this] { Lab::hexEdit(this); });
  act(m, L22("Lua 单步调试", "Lua debugger"), "Ctrl+7", [this] { debugger(); });
  act(m, L22("插件管理器", "Plugin manager"), "Ctrl+8", [this] { manager(); });
  workers.setMaxThreadCount(3);
  auto w = new QWidget;
  auto l = new QHBoxLayout(w);
  l->addWidget(queue);
  auto r = new QVBoxLayout;
  l->addLayout(r);
  auto dock = static_cast<QDockWidget *>(panel(
      L22("可恢复任务队列", "Resumable queue"), Qt::BottomDockWidgetArea, w));
  tabifyDockWidget(output, dock);
  output->raise();
  for (auto o : QJsonDocument::fromJson(get(dataDir + "/jobs.json")).array())
    addJob(o.toString());
  auto enqueue = [this, dock] {
    auto items = batch->toPlainText().split('\n', Qt::SkipEmptyParts);
    if (items.isEmpty()) {
      say("请先在批量输入填写每行数据");
      return;
    }
    auto folder = QFileDialog::getExistingDirectory(this);
    if (folder.isEmpty())
      return;
    folder += "/Matrix-" + QUuid::createUuid().toString(QUuid::Id128);
    if (!QDir().mkpath(folder) ||
        !put(folder + "/job.json",
             QJsonDocument(
                 QJsonObject{{"input", QJsonArray::fromStringList(items)},
                             {"kind", type->currentIndex()}})
                 .toJson())) {
      say("未能创建任务");
      return;
    }
    int n = jobs.size();
    addJob(folder);
    if (jobs.size() == n)
      return;
    saveJobs();
    launchJob(jobs.last());
    dock->show();
    dock->raise();
  };
  act(m, L22("批量输入加入队列", "Queue batch"), "Ctrl+9", enqueue);
  r->addWidget(button(L22("添加任务", "Add job"), enqueue));
  r->addWidget(button(L22("暂停选中", "Pause selected"), [this] {
    auto j = jobs.value(queue->currentRow());
    if (j && j->state == 1)
      j->state = 2;
  }));
  r->addWidget(button(L22("继续 / 重试", "Resume / retry"), [this] {
    auto j = jobs.value(queue->currentRow());
    if (j)
      launchJob(j);
  }));
  r->addWidget(
      button(L22("移出队列（保留输出）", "Remove job (keep files)"), [this] {
        int i = queue->currentRow();
        auto j = jobs.value(i);
        if (j && j->state != 1 && j->state != 2) {
          delete queue->takeItem(i);
          jobs.removeAt(i);
          saveJobs();
        }
      }));
  auto timer = new QTimer(this);
  connect(timer, &QTimer::timeout, this, [this] {
    for (int i = 0; i < jobs.size(); i++) {
      auto j = jobs[i];
      queue->item(i)->setText(
          QString("%1  %2 / %3   %4")
              .arg(QStringList{L22("暂停", "Paused"), L22("运行", "Running"),
                               L22("暂停中", "Pausing"), L22("完成", "Finish"),
                               L22("编码或写入失败", "Encode/write failed")}
                       .value(j->state.load()))
              .arg(j->pos.load())
              .arg(j->lines.size())
              .arg(j->folder));
    }
  });
  timer->start(400);
}
