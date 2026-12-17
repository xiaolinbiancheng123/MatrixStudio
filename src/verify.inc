{
  Lab::Course c("Hello");
  check(readCode(c.g.render()) == "Hello" && c.title.size() == 14 &&
            c.cells[10].size() == 208,
        "14-step byte encoding");
  check(Lab::rs(c.dc + c.ec, 7) == QByteArray(7, 0) && Lab::mul(128, 2) == 29,
        "GF and RS zero remainder");
  int good = 0;
  std::mt19937 generator(198);
  for (int size : {7, 10, 18, 30})
    for (int j = 0; j < 30; j++) {
      QByteArray a(55, 0);
      for (char &v : a)
        v = char(generator());
      a += Lab::rs(a, size);
      auto corrupt = a;
      for (int k = 0; k < size / 2; k++)
        corrupt[(k * 3 + j) % a.size()] ^= char(1 + generator() % 255);
      QStringList trace;
      if (Lab::correct(corrupt, size, trace) == a)
        good++;
    }
  check(good == 120, "RS decoder 120 randomized blocks");
  auto im = c.g.render(8);
  auto a = Lab::rectify(im, {{32, 32}, {200, 32}, {200, 200}, {32, 200}}, 420);
  auto grid = Lab::sample(Lab::filter(a, 3, 128), 1, 128, true);
  check(grid.bits == c.g.bits, "perspective sample median");
  Lab::Layers lay(c.g);
  lay.fill(0);
  lay.add();
  lay.fill(1);
  lay.visible[1] = false;
  check(lay.merged().bits == QByteArray(441, 0), "layer composition");
  QTemporaryDir tmp(dataDir + "/verify-XXXXXX");
  if (!tmp.isValid())
    return 101;
  QString f = tmp.path() + "/orig.bin";
  put(f, QByteArray(1048600, 65));
  Lab::PatchFile patch;
  patch.f.setFileName(f);
  if (!patch.f.open(QIODevice::ReadOnly))
    return 102;
  patch.edits[1048577] = 'B';
  check(patch.save(f + ".new") && get(f + ".new")[1048577] == 'B' &&
            get(f)[1048577] == 'A',
        "paged byte edits preserve original");
  int start = w.jobs.size();
  for (int k = 0; k < 2; k++) {
    QString dir = tmp.path() + "/" + QString::number(k);
    QDir().mkpath(dir);
    put(dir + "/job.json", R"({"input":["ONE","TWO","THREE"],"kind":0})");
    put(dir + "/progress", "1");
    w.addJob(dir);
    if (w.jobs.size() > start + k)
      w.launchJob(w.jobs.last());
  }
  w.workers.waitForDone();
  check(w.jobs.size() == start + 2 && w.jobs.last()->state == 3 &&
            readCode(QImage(tmp.path() + "/1/000002.png")) == "TWO" &&
            !QFileInfo::exists(tmp.path() + "/0/000001.png"),
        "parallel checkpoint recovery");
  for (int k = 0; k < 12; k++) {
    auto g = generate(text[k], k);
    int sum = 0;
    for (auto part : Lab::scanTrace(g, 0).split(' '))
      sum += part.toInt();
    check(sum == g.w && sum > 0 && !Lab::reverse(g).isEmpty(),
          "scanline " + names[k]);
  }
  auto click = [&](QString name) {
    for (auto b :
         QApplication::activeModalWidget()->findChildren<QPushButton *>())
      if (b->text() == name) {
        b->click();
        return true;
      }
    return false;
  };
  int before = w.tabs->count();
  w.script->setPlainText("for i=1,2 do\n qr('DBG' .. i)\nend");
  QTimer::singleShot(1, &w, [&] {
    click("单步");
    click("继续");
    QApplication::activeModalWidget()->close();
  });
  w.debugger();
  check(w.tabs->count() == before + 2, "Lua stepping");
  QTimer::singleShot(1, &w, [&] {
    click("运行勾选的当前项");
    if (QApplication::activeModalWidget())
      QApplication::activeModalWidget()->close();
  });
  w.manager();
  check(w.tabs->count() == before + 6, "Lua plugin");
#include "checks22.inc"
  if (QCoreApplication::arguments().contains("--screens")) {
    auto shot = [&](QString file, int row) {
      QTimer::singleShot(250, &w, [=] {
        auto dlg = QApplication::activeModalWidget();
        if (!dlg)
          return;
        if (auto list = dlg->findChild<QListWidget *>())
          list->setCurrentRow(row);
        dlg->grab().save(dataDir + "/" + file + ".png");
        dlg->close();
      });
    };
    shot("tutor", 11);
    Lab::lesson(&w, "Hello", [](Grid) {});
    shot("repair", 0);
    Lab::decoder(&w);
  }
  log << QString("Camera devices detected: %1")
             .arg(QMediaDevices::videoInputs().size());
}
