{
  using namespace Design;
  Style paint;
  Grid sample = generate("Matrix22", 0, 5, 3);
  check(sample.w == 37 && readCode(draw(sample, paint, 6)) == "Matrix22",
        "2.2 PNG roundtrip");
  auto damaged = sample;
  damaged.bits[0] ^= 1;
  damaged.bits.back() ^= 1;
  auto map = analyze(damaged, paint);
  check(map.changed == 2 && map.structural == 1 && map.words.size() == 1,
        "2.2 locate finder and data change");
  paint.logo = QImage(30, 40, QImage::Format_RGB32);
  paint.logo.fill(Qt::red);
  auto xml = svg(sample, paint, 50);
  QXmlStreamReader parser(xml);
  while (!parser.atEnd())
    parser.readNext();
  check(!parser.hasError() && xml.contains("data:image/png;base64") &&
            analyze(sample, paint).covered == 49,
        "2.2 SVG embedded logo and coverage");
  check(readCode(draw(sample, paint, 8)) == "Matrix22", "2.2 logo scan");
  check(capacity(1, 0) == 17 && capacity(40, 0) == 2953 &&
            capacity(40, 3) == 1273 && capacity(41, 0) == 0,
        "2.2 capacity endpoints");
  bool allFits = true;
  for (int i = 1; i <= 40; i++)
    for (int e = 0; e < 4; e++) {
      int n = capacity(i, e);
      if (!generate(QString(n, 'a'), 0, i, e).w ||
          generate(QString(n + 1, 'a'), 0, i, e).w) {
        allFits = false;
        log << QString("capacity discrepancy V%1/%2 %3").arg(i).arg(e).arg(n);
      }
    }
  check(allFits, "2.2 capacity 160 boundaries");
  check(std::abs(distance(1, 2000, 90, 4) - 250) < .001, "2.2 optical model");
  check(Pref::recover(w.state()) && !Pref::recover("{broken"),
        "2.2 recovery validation");
  bool valid = true;
  for (int k = 0; k < 12; k++)
    valid &= generate(Field::examples[k], k).w > 0 &&
             Field::task[k].split('|').size() == 3;
  check(valid, "2.2 twelve course samples");
  QElapsedTimer perf;
  perf.start();
  for (int j = 0; j < 20; j++)
    analyze(generate("test", 0, 40), paint);
  log << QString("V40 encode+analysis x20 ms: %1").arg(perf.elapsed());
  for (bool english : {false, true}) {
    Pref::en = english;
    for (int mode = 0; mode < 2; mode++) {
      bool opened = false;
      QTimer::singleShot(150, &w, [&] {
        if (auto dlg =
                qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
          opened = true;
          if (mode == 0) {
            if (auto t = dlg->findChild<QTabWidget *>()) {
              for (int j = 0; j < 4; j++)
                t->setCurrentIndex(j);
              t->setCurrentIndex(1);
            }
            for (auto b : dlg->findChildren<QPushButton *>())
              if (b->text() == L22("识读测试与评级", "Test readability"))
                b->click();
          }
          if (!english)
            dlg->grab().save(dataDir + (mode ? "/labs.png" : "/design.png"));
          dlg->reject();
        }
      });
      if (mode)
        Field::tour(&w, 3, [](Grid) {});
      else
        studio(&w, sample, "Hello");
      check(opened, QString("2.2 dialog %1/%2").arg(english).arg(mode));
    }
  }
  Pref::en = false;
}
