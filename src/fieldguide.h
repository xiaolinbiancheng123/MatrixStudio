#pragma once
#include "inspect.h"
namespace Field {
inline const QStringList examples = {
    "HELLO", "1234",         "123456", "GRID",        "AZTEC",    "PDF417",
    "HELLO", "690123456789", "CODE39", "03600029145", "12345678", "A1234B"};
inline const QStringList en = {
    "Three finders and timing lines define the grid. Read both format copies, "
    "unmask and trace two-column stripes.",
    "One finder at top left. Top and left timing runs define size; format bits "
    "encode version and ECC.",
    "Locate the left finder and right subfinder. Follow border timing "
    "patterns, then use the size table for RS groups.",
    "The solid L defines orientation. Count alternating edges, remove region "
    "frames, then trace Utah groups and corners.",
    "Start at the central bullseye. Read the mode ring, unwind layers and "
    "remove bit stuffing before text shifts.",
    "Read rows between start and stop. Indicators flank 17-module codewords in "
    "repeating clusters 0, 3, 6.",
    "Find the start set, group six runs into 11 modules per character and "
    "verify weighted mod 103 before the 13-module stop.",
    "Read 101, six L/G symbols, 01010, six R symbols and 101. Parity encodes "
    "the leading digit; verify mod 10.",
    "Read nine runs per character, three wide. Separate characters by narrow "
    "gaps and find the star at either end.",
    "Six left and six right characters within 95 modules. Verify the mod 10 "
    "digit. Readers may report EAN-13 with leading zero.",
    "Separate bars from spaces for each digit pair. Each five-run digit has "
    "two wide elements.",
    "Strip inter-character gaps, group four bars and three spaces, then check "
    "A-D delimiters."};
inline const QStringList task = {
    "定位大方框有几个？|How many large finders?|3",
    "主定位图案有几个？|How many finders?|1",
    "右侧辅助定位图案有几个？|How many right subfinders?|1",
    "实线边有几条？|Solid sides per region?|2",
    "靶心外先读什么？|Read what around the bullseye?|模式消息 / mode",
    "普通码字占多少模块？|Modules per standard codeword?|17",
    "校验模数？|Checksum modulus?|103",
    "中间分隔位串？|Center guard bits?|01010",
    "每个字符有几个宽元素？|Wide elements per character?|3",
    "标准总宽（不含静区）？|Width without margins?|95",
    "每一对的第二位由什么表示？|What encodes the second digit?|空 / spaces",
    "一个字符由几条黑条组成？|Bars per character?|4"};
inline void tour(QWidget *owner, int idx, std::function<void(Grid)> deliver) {
  QDialog d(owner);
  d.resize(840, 630);
  d.setWindowTitle(L22("十二码制 · 独立实验课", "12 guided symbol labs"));
  QVBoxLayout v(&d);
  QComboBox kind;
  kind.addItems(names);
  v.addWidget(&kind);
  QLabel image, desc, result;
  image.setAlignment(Qt::AlignCenter);
  desc.setWordWrap(true);
  result.setWordWrap(true);
  v.addWidget(&image, 1);
  v.addWidget(&desc);
  QSpinBox row;
  row.setPrefix(L22("扫描行 ", "Row "));
  v.addWidget(&row);
  QPlainTextEdit runs;
  runs.setReadOnly(true);
  runs.setMaximumHeight(92);
  v.addWidget(&runs);
  QLineEdit answer;
  v.addWidget(&answer);
  auto buttons = new QHBoxLayout;
  v.addLayout(buttons);
  v.addWidget(&result);
  Grid g;
  auto update = [&] {
    if (!g.w)
      return;
    auto im = g.render().scaled(640, 265, Qt::KeepAspectRatio,
                                Qt::FastTransformation);
    if (g.h > 1) {
      QPainter p(&im);
      p.setPen(QPen(QColor(255, 60, 30, 170), 2));
      int y = (row.value() + 4.5) * im.height() / (g.h + 8);
      p.drawLine(0, y, im.width(), y);
    }
    image.setPixmap(QPixmap::fromImage(im));
    runs.setPlainText(Lab::scanTrace(g, row.value()));
  };
  auto load = [&](int k) {
    g = generate(examples[k], k);
    row.setRange(0, qMax(0, g.h - 1));
    row.setValue(g.h / 2);
    auto q = task[k].split('|');
    answer.clear();
    result.clear();
    desc.setText(examples[k] + " · " + (Pref::en ? en[k] : Lab::lessons[k]) +
                 "\n" + q[Pref::en ? 1 : 0]);
    update();
  };
  QObject::connect(&kind, &QComboBox::currentIndexChanged, &d, load);
  QObject::connect(&row, &QSpinBox::valueChanged, &d, update);
  buttons->addWidget(Design::push(L22("检查答案", "Check"), [&] {
    auto a = task[kind.currentIndex()].section('|', 2).split(" / ");
    bool ok = a.contains(answer.text().trimmed(), Qt::CaseInsensitive);
    result.setText(ok ? L22("答对了", "Correct")
                      : L22("再试一次", "Try again"));
  }));
  buttons->addWidget(Design::push(L22("参考答案", "Answer"), [&] {
    result.setText(task[kind.currentIndex()].section('|', 2));
  }));
  buttons->addWidget(Design::push(L22("送入画布", "Open in editor"), [&] {
    if (g.w) {
      deliver(g);
      d.accept();
    }
  }));
  kind.setCurrentIndex(qBound(0, idx, 11));
  load(kind.currentIndex());
  d.exec();
}
} // namespace Field
