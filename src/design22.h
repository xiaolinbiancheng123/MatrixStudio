#pragma once
#include "preferences.h"
namespace Design {
inline QPushButton *push(QString caption, std::function<void()> action) {
  auto b = new QPushButton(caption);
  QObject::connect(b, &QPushButton::clicked, b, action);
  return b;
}
struct Style {
  QColor ink = QColor("#102538"), paper = Qt::white;
  QImage logo;
  int percent = 18;
  QRect area(int n) const {
    if (logo.isNull() || !percent)
      return {};
    int a = qMax(1, n * percent / 100);
    if (!(a & 1))
      a++;
    return {(n - a) / 2, (n - a) / 2, a, a};
  }
};
inline QByteArray svg(const Grid &g, const Style &s, double width) {
  int n = g.w + 8;
  QString xml =
      QString("<svg xmlns='http://www.w3.org/2000/svg' "
              "xmlns:xlink='http://www.w3.org/1999/xlink' width='%1mm' "
              "height='%1mm' viewBox='0 0 %2 %2'><rect width='%2' height='%2' "
              "fill='%3'/><path fill='%4' shape-rendering='crispEdges' d='")
          .arg(width, 0, 'f', 2)
          .arg(n)
          .arg(s.paper.name(), s.ink.name());
  for (int i = 0; i < g.bits.size(); i++)
    if (g.bits[i])
      xml += QString("M%1 %2h1v1h-1z").arg(4 + i % g.w).arg(4 + i / g.w);
  xml += "'/>";
  auto r = s.area(g.w);
  if (!r.isEmpty()) {
    QByteArray bytes;
    QBuffer b(&bytes);
    b.open(QIODevice::WriteOnly);
    s.logo.save(&b, "PNG");
    xml += QString("<rect x='%1' y='%1' width='%2' height='%2' "
                   "fill='%3'/><image x='%1' y='%1' width='%2' height='%2' "
                   "preserveAspectRatio='xMidYMid meet' "
                   "xlink:href='data:image/png;base64,%4'/>")
               .arg(r.x() + 4)
               .arg(r.width())
               .arg(s.paper.name(), QString::fromLatin1(bytes.toBase64()));
  }
  return (xml + "</svg>").toUtf8();
}
inline QImage draw(const Grid &g, const Style &s, int px) {
  QImage im((g.w + 8) * px, (g.w + 8) * px, QImage::Format_RGB32);
  im.fill(s.paper);
  QPainter p(&im);
  for (int i = 0; i < g.bits.size(); i++)
    if (g.bits[i])
      p.fillRect((4 + i % g.w) * px, (4 + i / g.w) * px, px, px, s.ink);
  auto r = s.area(g.w);
  if (!r.isEmpty()) {
    QRect box((4 + r.x()) * px, (4 + r.y()) * px, r.width() * px,
              r.height() * px);
    p.fillRect(box, s.paper);
    auto stamp = s.logo.scaled(box.size(), Qt::KeepAspectRatio,
                               Qt::SmoothTransformation);
    p.drawImage(box.topLeft() + QPoint((box.width() - stamp.width()) / 2,
                                       (box.height() - stamp.height()) / 2),
                stamp);
  }
  return im;
}
struct Damage {
  int changed = 0, structural = 0, covered = 0;
  QSet<int> words;
  QList<QPoint> locations;
  QRect bounds;
  QImage map;
};
inline Damage analyze(const Grid &g, const Style &s) {
  Damage d;
  QVector<int> order(g.bits.size(), -1);
  int pos = 0;
  for (int i : pathFor(g.w))
    order[i] = pos++;
  auto area = s.area(g.w);
  d.map = draw(g, s, 5);
  QPainter p(&d.map);
  for (int i = 0; i < g.bits.size(); i++) {
    int x = i % g.w, y = i / g.w;
    bool hit = g.bits[i] != g.base[i], cover = area.contains(x, y);
    if (!hit && !cover)
      continue;
    if (hit) {
      d.changed++;
      d.locations << QPoint(x, y);
      d.bounds |= QRect(x, y, 1, 1);
    }
    if (cover)
      d.covered++;
    if (order[i] < 0)
      d.structural++;
    else if (order[i] < pos / 8 * 8)
      d.words.insert(order[i] / 8);
    p.fillRect((x + 4) * 5, (y + 4) * 5, 5, 5,
               order[i] < 0 ? QColor(235, 45, 85, 220)
               : hit        ? QColor(255, 139, 32, 215)
                            : QColor(0, 174, 255, 145));
  }
  return d;
}
inline int capacity(int v, int level) {
  if (v < 1 || v > 40 || level < 0 || level > 3)
    return 0;
  // ISO QR Reed-Solomon block layout: number of parity bytes per block and
  // block counts.
  static const int parity[4][40] = {
      {7,  10, 15, 20, 26, 18, 20, 24, 30, 18, 20, 24, 26, 30,
       22, 24, 28, 30, 28, 28, 28, 28, 30, 30, 26, 28, 30, 30,
       30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30},
      {10, 16, 26, 18, 24, 16, 18, 22, 22, 26, 30, 22, 22, 24,
       24, 28, 28, 26, 26, 26, 26, 28, 28, 28, 28, 28, 28, 28,
       28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28},
      {13, 22, 18, 26, 18, 24, 18, 22, 20, 24, 28, 26, 24, 20,
       30, 24, 28, 28, 26, 30, 28, 30, 30, 30, 30, 28, 30, 30,
       30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30},
      {17, 28, 22, 16, 22, 28, 26, 26, 24, 28, 24, 28, 22, 24,
       24, 30, 28, 28, 26, 28, 30, 24, 30, 30, 30, 30, 30, 30,
       30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30}};
  static const int blocks[4][40] = {
      {1,  1,  1,  1,  1,  2,  2,  2,  2,  4,  4,  4,  4,  4,
       6,  6,  6,  6,  7,  8,  8,  9,  9,  10, 12, 12, 12, 13,
       14, 15, 16, 17, 18, 19, 19, 20, 21, 22, 24, 25},
      {1,  1,  1,  2,  2,  4,  4,  4,  5,  5,  5,  8,  9,  9,
       10, 10, 11, 13, 14, 16, 17, 17, 18, 20, 21, 23, 25, 26,
       28, 29, 31, 33, 35, 37, 38, 40, 43, 45, 47, 49},
      {1,  1,  2,  2,  4,  4,  6,  6,  8,  8,  8,  10, 12, 16,
       12, 17, 16, 18, 21, 20, 23, 23, 25, 27, 29, 34, 34, 35,
       38, 40, 43, 45, 48, 51, 53, 56, 59, 62, 65, 68},
      {1,  1,  2,  4,  4,  4,  5,  6,  8,  8,  11, 11, 16, 16,
       18, 16, 19, 21, 25, 25, 25, 34, 30, 32, 35, 37, 40, 42,
       45, 48, 51, 54, 57, 60, 63, 66, 70, 74, 77, 81}};
  int raw = (16 * v + 128) * v + 64;
  if (v >= 2) {
    int count = v / 7 + 2;
    raw -= (25 * count - 10) * count - 55;
    if (v >= 7)
      raw -= 36;
  }
  return raw / 8 - parity[level][v - 1] * blocks[level][v - 1] -
         (v < 10 ? 2 : 3);
}
inline double distance(double mm, int pixels, double fov, double samples) {
  return mm * pixels / (2 * samples * std::tan(qDegreesToRadians(fov / 2)));
}
inline void studio(QWidget *owner, Grid g, QString draft) {
  if (g.kind != 0 || g.w != g.h || pathFor(g.w).isEmpty()) {
    QMessageBox::information(
        owner, "QR",
        L22("请先选择标准二维码。", "Select a standard QR first."));
    return;
  }
  QDialog d(owner);
  d.setWindowTitle(L22("设计与检测 · 彩色二维码 / SVG / 打印",
                       "Design & inspect · QR / SVG / Print"));
  d.resize(1100, 740);
  QHBoxLayout all(&d);
  auto left = new QVBoxLayout;
  all.addLayout(left, 3);
  auto img = new QLabel;
  img->setAlignment(Qt::AlignCenter);
  img->setMinimumSize(260, 260);
  img->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
  left->addWidget(img, 1);
  auto note = new QLabel;
  note->setWordWrap(true);
  note->setTextFormat(Qt::PlainText);
  left->addWidget(note);
  auto right = new QTabWidget;
  right->setMinimumWidth(350);
  all.addWidget(right, 2);
  auto section = [&](QString name) {
    auto pane = new QWidget;
    auto scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(pane);
    right->addTab(scroll, name);
    return new QFormLayout(pane);
  };
  auto paint = section(L22("设计", "Design")),
       analysis = section(L22("质量", "Quality")),
       cap = section(L22("容量", "Capacity")),
       paper = section(L22("打印", "Print"));
  Style s;
  auto ink = new QPushButton, bg = new QPushButton;
  paint->addRow(ink);
  paint->addRow(bg);
  auto logo = new QPushButton(L22("载入 Logo", "Load logo"));
  paint->addRow(logo);
  auto remove = new QPushButton(L22("移除 Logo", "Remove logo"));
  paint->addRow(remove);
  auto spin = [](QFormLayout *f, QString name, int lo, int hi, int init) {
    auto a = new QSpinBox;
    a->setRange(lo, hi);
    a->setValue(init);
    f->addRow(name, a);
    return a;
  };
  auto width = spin(paint, L22("Logo 边长 %", "Logo width %"), 0, 45, 18);
  auto px = spin(paint, L22("像素 / 格", "Pixels / module"), 2, 24, 8);
  auto mm = spin(paper, L22("总边长 mm（含静区）", "Size incl. margin mm"), 5,
                 2000, 50);
  auto dpi = spin(paper, "DPI", 72, 2400, 300);
  auto pixels =
      spin(paper, L22("相机横向像素", "Camera width px"), 320, 16000, 1920);
  auto fov = spin(paper, L22("水平视角 °", "Horizontal FOV °"), 15, 140, 65);
  auto per = spin(paper, L22("识别像素 / 格", "Samples / module"), 2, 12, 4);
  auto stats = new QLabel;
  stats->setWordWrap(true);
  paper->addRow(stats);
  auto text = new QPlainTextEdit(draft);
  text->setMaximumHeight(110);
  cap->addRow(L22("试算正文", "Trial input"), text);
  auto ver = spin(cap, L22("试算版本", "Version"), 1, 40, (g.w - 17) / 4);
  auto report = new QLabel;
  report->setWordWrap(true);
  cap->addRow(report);
  auto capacityReport = [&] {
    auto t = text->toPlainText();
    int cost = t.toUtf8().size();
    bool eci = cost != t.size();
    QStringList lines;
    lines << QString("UTF-8: %1 bytes").arg(cost)
          << L22("等级 · 字节模式上限 / 剩余 / 实际最小版本",
                 "ECC · byte limit / free / smallest version");
    for (int k = 0; k < 4; k++) {
      int n = capacity(ver->value(), k) - (eci ? 1 : 0);
      auto a = generate(t, 0, 0, k);
      lines << QString("%1   %2 B   /   %3 B   /   %4")
                   .arg(QString("LMQH")[k])
                   .arg(n)
                   .arg(n - cost)
                   .arg(a.w ? "V" + QString::number((a.w - 17) / 4) : "—");
    }
    lines << L22("字节上限按单段计算，非 ASCII 预留 UTF-8 "
                 "ECI。最小版本用实际编码器，数字等可压缩。试算不修改画布。",
                 "Single byte segment with UTF-8 ECI if needed. Actual minimum "
                 "uses encoder optimization. Preview only.");
    report->setText(lines.join("\n\n"));
  };
  QTimer delay;
  delay.setSingleShot(true);
  QObject::connect(&delay, &QTimer::timeout, &d, capacityReport);
  QObject::connect(text, &QPlainTextEdit::textChanged, &d,
                   [&] { delay.start(300); });
  QObject::connect(ver, &QSpinBox::valueChanged, &d, capacityReport);
  capacityReport();
  auto heat =
      new QCheckBox(L22("显示覆盖和差异热图", "Show overlay and change map"));
  analysis->addRow(heat);
  auto summary = new QLabel;
  summary->setWordWrap(true);
  analysis->addRow(summary);
  auto positions = new QPlainTextEdit;
  positions->setReadOnly(true);
  analysis->addRow(positions);
  note->setMinimumHeight(note->fontMetrics().lineSpacing()*4+12);
  auto preview = [&] {
    s.percent = width->value();
    auto im = draw(g, s, px->value());
    auto dam = analyze(g, s);
    img->setPixmap(QPixmap::fromImage(heat->isChecked() ? dam.map : im)
                       .scaled(img->size().boundedTo(QSize(700, 700)),
                               Qt::KeepAspectRatio, Qt::FastTransformation));
    ink->setText(QString(L22("前景 ", "Ink ")) + s.ink.name());
    bg->setText(QString(L22("背景 ", "Paper ")) + s.paper.name());
    double pitch = mm->value() / double(g.w + 8),
           dots = pitch * dpi->value() / 25.4;
    stats->setText(
        QString(L22("每格 %1 mm · %2 打印点\n含静区 %3 px\n理想识读距离上限约 "
                    "%4 cm。假设正对、对焦清晰、无反光。非实测。",
                    "Module %1 mm · %2 dots\n%3 px with margin\nIdeal distance "
                    "limit ≈ %4 cm. Assumes frontal view, sharp focus, no "
                    "glare. Not measured."))
            .arg(pitch, 0, 'f', 3)
            .arg(dots, 0, 'f', 2)
            .arg(qRound(mm->value() * dpi->value() / 25.4))
            .arg(distance(pitch, pixels->value(), fov->value(), per->value()) /
                     10,
                 0, 'f', 1));
    summary->setText(
        QString(
            L22("与原稿相比修改 %1 格（橙色），Logo 覆盖 %2 "
                "格（蓝色）。涉及结构 %3 格（红色），触及 %4 "
                "个码字。\n以下为差异坐标 (x,y)，从 0 起。",
                "Changed %1 (orange), logo %2 (blue), structural hits %3 "
                "(red), touched codewords %4.\nChanged coordinates from zero:"))
            .arg(dam.changed)
            .arg(dam.covered)
            .arg(dam.structural)
            .arg(dam.words.size()));
    QStringList coords;
    for (auto p : dam.locations)
      coords << QString("%1,%2").arg(p.x()).arg(p.y());
    positions->setPlainText(coords.join("   "));
    note->setText(
        L22("参数已更新，点击识读测试。热图不写入导出。",
            "Settings updated. Run the scan test. Heat map is not exported."));
  };
  for (auto a : {px, width, mm, dpi, pixels, fov, per})
    QObject::connect(a, &QSpinBox::valueChanged, &d, preview);
  QObject::connect(heat, &QCheckBox::toggled, &d, preview);
  auto wire = [&](QPushButton *b, std::function<void()> f) {
    QObject::connect(b, &QPushButton::clicked, &d, f);
  };
  auto color = [&](QColor &v) {
    auto c = QColorDialog::getColor(v, &d);
    if (c.isValid()) {
      v = c;
      preview();
    }
  };
  wire(ink, [&] { color(s.ink); });
  wire(bg, [&] { color(s.paper); });
  wire(logo, [&] {
    auto file = QFileDialog::getOpenFileName(&d, "Logo", {},
                                             "Images (*.png *.jpg *.bmp)");
    if (file.isEmpty())
      return;
    QImage a(file);
    if (a.isNull()) {
      note->setText(L22("图片无法读取", "Image not readable"));
      return;
    }
    s.logo = a.scaled(512, 512, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    preview();
  });
  wire(remove, [&] {
    s.logo = {};
    preview();
  });
  left->addWidget(Design::push(L22("识读测试与评级", "Test readability"), [&] {
    auto im = draw(g, s, px->value());
    auto ref = g;
    ref.bits = g.base;
    auto expected = readCode(ref.render());
    int passed = 0;
    for (int scale : {0, 5, 3, 2}) {
      auto decoded = readCode(
          scale ? im.scaledToWidth((g.w + 8) * scale, Qt::SmoothTransformation)
                : im);
      passed += !expected.isEmpty() && decoded == expected;
    }
    double contrast = (qGray(s.paper.rgb()) - qGray(s.ink.rgb())) / 255.;
    auto risk = analyze(g, s);
    QString grade = expected.isEmpty()                                  ? "N/A"
                    : passed == 0                                       ? "F"
                    : passed == 4 && contrast >= .7 && !risk.structural ? "A"
                    : passed >= 3 && contrast >= .5                     ? "B"
                                                                        : "C";
    note->setText(
        QString(
            L22("模拟评级 %1 · 原稿匹配 %2/4 · 灰度差 %3% · 功能区风险 %4 "
                "格。按原尺寸及 5/3/2 像素每格复读，非 ISO 印刷等级。",
                "Simulation %1 · matches %2/4 · gray delta %3% · %4 structural "
                "hits. Native and 5/3/2 px tests; not ISO certification."))
            .arg(grade)
            .arg(passed)
            .arg(qRound(contrast * 100))
            .arg(risk.structural));
  }));
  for (QString ext : QStringList{"svg", "png"})
    paint->addRow(Design::push(
        QString(L22("导出 ", "Export ")) + ext.toUpper(), [&, ext] {
          auto file = QFileDialog::getSaveFileName(&d, "Export", {},
                                                   "Image (*." + ext + ")");
          if (file.isEmpty())
            return;
          QByteArray b;
          if (ext == "svg")
            b = svg(g, s, mm->value());
          else {
            QBuffer out(&b);
            out.open(QIODevice::WriteOnly);
            auto a = draw(g, s, px->value());
            int ppm = qRound(1000. * a.width() / mm->value());
            a.setDotsPerMeterX(ppm);
            a.setDotsPerMeterY(ppm);
            if (!a.save(&out, "PNG"))
              return;
          }
          note->setText(put(file, b) ? L22("导出成功", "Exported")
                                     : L22("写入失败", "Write failed"));
        }));
  QTimer::singleShot(0, &d, preview);
  d.exec();
}
} // namespace Design
