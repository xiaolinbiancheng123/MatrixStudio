static int tests(Window &w) {
  QStringList log;
  int failures = 0;
  auto check = [&](bool ok, QString msg) {
    log << (ok ? "PASS " : "FAIL ") + msg;
    if (!ok)
      failures++;
  };
  QStringList text = {"你好Matrix", "12345",        "12345",    "Matrix",
                      "Matrix",     "Matrix",       "CODE128",  "4006381333931",
                      "ABC123",     "036000291452", "12345678", "A1234B"};
  for (int k = 0; k < 12; k++) {
    auto g = generate(text[k], k);
    auto s = readCode(g.render());
    check(g.w > 0, names[k] + " generate " + g.err);
    check(s == text[k] || (k == 9 && s == "0" + text[k]) ||
              (k == 11 && s == "1234"),
          names[k] + " read: " + s);
  }
  int passed = 0;
  for (int v = 1; v <= 40; v++)
    for (int e = 0; e < 4; e++) {
      auto g = generate("ABC", 0, v, e, 0);
      if (g.w == v * 4 + 17 && readCode(g.render(4)) == "ABC")
        passed++;
    }
  check(passed == 160, QString("QR versions x levels: %1/160").arg(passed));
  check(pathFor(21).size() == 208 && pathFor(177).size() == 29648,
        "QR placement");
  auto b = w.state();
  check(w.openData(b), "project");
  w.snapshot();
  check(w.recent() == w.state(), "SQLite");
  int n = w.tabs->count();
  w.luaRun("for i=1,3 do qr('DEMO' .. i) end");
  check(w.tabs->count() == n + 3, "Lua");
  w.teach(0);
  w.teach(3);
  w.teach(4);
  check(readCode(w.cur()->g.render()) == "DEMO3", "tutorial");
  w.cur()->remember();
  w.cur()->g.bits[0] ^= 1;
  w.cur()->undo();
  check(w.cur()->g.bits == w.cur()->g.base, "undo");
  w.source->setPlainText("ABC");
  w.reps->setValue(1);
  w.task(true);
  w.pool.waitForDone();
  QCoreApplication::processEvents();
  check(w.watcher.result().count('\n') == 25, "experiment");
#include "verify.inc"
  w.grab().save(dataDir + "/screen.png");
  put(dataDir + "/test.txt", log.join('\n').toUtf8());
  return failures;
}
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  app.setApplicationName("MatrixStudioDesktop2");
  if (app.arguments().contains("--camera-check")) {
    QDialog d;
    d.setWindowTitle("Matrix Studio · 相机验收");
    QVBoxLayout l(&d);
    l.addWidget(
        new QLabel("正在测试本地摄像头，不保存画面。关闭此窗口可停止。"));
    QCamera cam(QMediaDevices::defaultVideoInput());
    QMediaCaptureSession session;
    QVideoSink sink;
    session.setCamera(&cam);
    session.setVideoSink(&sink);
    int valid = 0;
    QObject::connect(&sink, &QVideoSink::videoFrameChanged, &d,
                     [&](const QVideoFrame &v) {
                       if (v.isValid() && !v.toImage().isNull() && ++valid >= 3)
                         d.accept();
                     });
    QTimer::singleShot(9000, &d, &QDialog::reject);
    QTimer::singleShot(500, &cam, &QCamera::start);
    d.exec();
    cam.stop();
    return valid >= 3 ? 0 : 7;
  }
  app.setStyle("Fusion");
  root = QCoreApplication::applicationDirPath();
  auto args = app.arguments();
  bool testing = args.contains("--self-test");
  dataDir = testing ? root + "/TestOutput"
            : QFileInfo::exists(root + "/portable.ini")
                ? root + "/Data"
                : QStandardPaths::writableLocation(
                      QStandardPaths::AppLocalDataLocation);
  QDir().mkpath(dataDir);
  app.setStyleSheet(
      "QWidget{background:#152130;color:#e1eef5;font:10pt 'Microsoft YaHei "
      "UI'} "
      "QMainWindow::separator{background:#32485d;width:5px;height:5px}"
      "QDockWidget::title,QTabBar::tab,QToolBar{background:#1e3345;padding:7px}"
      "QTabBar::tab:selected,QPushButton:hover,QToolButton:hover,QMenu::item:"
      "selected{background:#23675e;color:white}QLineEdit,QPlainTextEdit,"
      "QSpinBox,QComboBox,QListWidget{background:#0e1924;border:1px solid "
      "#395269;border-radius:4px;padding:5px}QPushButton,QToolButton{padding:"
      "5px;background:#274259;border-radius:4px}QStatusBar{color:#78eac7}QMenu:"
      ":item{padding:6px 22px}QLabel{padding:3px}");
  app.setApplicationVersion("2.2.0");
  QSettings boot(dataDir + "/preferences.ini", QSettings::IniFormat);
  Pref::apply(boot);
  if (testing)
    Pref::en = false;
  Window w(!testing && args.size() > 1 ? args[1] : QString());
  w.show();
  if (testing) {
    app.processEvents();
    return tests(w);
  }
  return app.exec();
}
