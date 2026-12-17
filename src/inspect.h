#pragma once
#include "academy.h"
namespace Lab {
static QStringList lessons = {
    "三个定位角确定方向，时序线定格距。读两份格式、解除掩码，再按两列一组取码字"
    "；V7 起有版本区。",
    "只用左上一个定位图案，顶部和左侧时序线确定边长。格式字段同时编码尺寸和纠错"
    "等级。",
    "左端为主定位，右侧小定位辅助校正。沿上下边界确定列数，按版本表还原数据与 "
    "RS 块。",
    "连续深色的左边及底边构成 L。交替边用于计数，去除区域边框后按 Utah "
    "八位组与角落规则还原。",
    "中心同心方框为靶心。读取围绕中心的模式消息，按层展开环形位流，去填充后解释"
    "锁定和切换表。",
    "逐行检查起始、左指示、正文、右指示、终止。每个普通码字为 17 "
    "模块四条四空，行簇按 0、3、6 循环。",
    "每个普通字符是 11 个模块六段条空，停止符为 13 个模块。起始码决定 A/B/C "
    "表，模 103 校验按位置加权。",
    "95 模块。101 起始，01010 中间，101 结束。左区 L/G "
    "奇偶序列决定首位，右区六个 R 字符，模 10 校验。",
    "星号为起止，字符含九段，三宽六窄，间隔一窄空。先按宽度分类，再由星号确定读"
    "取方向。",
    "95 模块，左右各六位。左侧全 L，右侧全 R。扫描器可能返回前置 0 的 EAN-13。",
    "交错二五码。每对数字中，条表示第一位，空表示第二位。每位五个元素恰有两个宽"
    "。",
    "首尾用 "
    "A、B、C、D，字符由四条三空组成。先剔除字符间隔，再依据宽窄组合查表。"};
inline QString scanTrace(const Grid &g, int row) {
  QString s;
  int n = 0, last = -1;
  for (int x = 0; x < g.w; x++) {
    int v = g.bits[row * g.w + x];
    if (v != last) {
      if (n)
        s += QString::number(n) + ' ';
      last = v;
      n = 0;
    }
    n++;
  }
  return s + QString::number(n);
}
inline QString checkDigits(QString s) {
  if (s.size() < 2 || s.contains(QRegularExpression("[^0-9]")))
    return {};
  int sum = 0;
  for (int i = s.size() - 2, j = 0; i >= 0; i--, j++)
    sum += s[i].digitValue() * (j % 2 ? 1 : 3);
  return QString("\n加权和 %1 · 预期校验位 %2 · 实际 %3")
      .arg(sum)
      .arg((10 - sum % 10) % 10)
      .arg(s.back());
}
inline QString reverse(const Grid &g) {
  auto im = g.render();
  try {
    auto r =
        ZXing::ReadBarcode({im.constBits(), im.width(), im.height(),
                            ZXing::ImageFormat::Lum, int(im.bytesPerLine())});
    if (!r.isValid())
      return {};
    auto bytes = r.bytes();
    auto data = QByteArray((const char *)bytes.data(), bytes.size());
    QString s =
        "\n识别标识：" + QString::fromStdString(r.symbologyIdentifier()) +
        "\n解码元数据：" + QString::fromStdString(r.extra()) + "\n解码字节：" +
        data.toHex(' ').toUpper() + "\n字节位串：" + binary(data);
    if (g.kind == 5) {
      s += "\n各行 17 模块分组（末尾停止符 18 位）：";
      for (int i = 0; i < g.h; i++) {
        s += '\n';
        for (int x = 0; x < g.w; x++) {
          if (x % 17 == 0 && x < g.w - 1)
            s += ' ';
          s += g.bits[g.w * i + x] ? '1' : '0';
        }
      }
    }
    if (g.kind >= 6) {
      auto widths = scanTrace(g, 0).split(' ');
      int group = QList<int>{6, 0, 10, 0, 10, 8}[g.kind - 6];
      if (group) {
        s += "\n条空分组：";
        for (int i = g.kind == 10 ? 4 : 0; i < widths.size(); i += group)
          s += widths.mid(i, group).join("") + " | ";
      }
    }
    return s;
  } catch (...) {
    return {};
  }
}
inline void inspector(QWidget *parent, Grid g) {
  QDialog d(parent);
  d.setWindowTitle("结构剖析 · 从扫描线反读");
  d.resize(950, 670);
  QVBoxLayout l(&d);
  auto name = new QLabel(names[g.kind] + " · " + QString::number(g.w) + " × " +
                         QString::number(g.h) + "\n" + lessons[g.kind]);
  name->setWordWrap(true);
  l.addWidget(name);
  auto image = new QLabel;
  image->setAlignment(Qt::AlignCenter);
  l.addWidget(image);
  auto y = new QSlider(Qt::Horizontal);
  y->setRange(0, g.h - 1);
  y->setValue(g.h / 2);
  l.addWidget(y);
  auto trace = new QPlainTextEdit;
  trace->setReadOnly(true);
  l.addWidget(trace);
  auto guess = new QLineEdit;
  guess->setPlaceholderText("试着输入当前行前八位（黑 1 白 0）");
  l.addWidget(guess);
  auto res = new QLabel;
  res->setTextFormat(Qt::PlainText);
  res->setWordWrap(true);
  l.addWidget(res);
  QString bits;
  auto refresh = [&] {
    int row = y->value();
    auto im = g.render(4).convertToFormat(QImage::Format_RGB32);
    QPainter p(&im);
    int pad = g.h == 1 ? 14 : 4;
    p.fillRect(4 * pad, 4 * (pad + row * g.dy()), 4 * g.w, 4 * g.dy(),
               QColor(240, 116, 36, 90));
    p.end();
    image->setPixmap(
        QPixmap::fromImage(im).scaled(850, 260, Qt::KeepAspectRatio));
    bits.clear();
    for (int i = 0; i < g.w; i++)
      bits += g.bits[row * g.w + i] ? '1' : '0';
    QString s =
        QString("第 %1 行 · 从左起 · %2\n条空连续长度：%3\n二进制：%4")
            .arg(row)
            .arg(bits[0] == '1' ? "黑起" : "白起", scanTrace(g, row), bits);
    if ((g.kind == 7 || g.kind == 9) && g.w == 95)
      s += "\n护栏 " + bits.left(3) + " / " + bits.mid(45, 5) + " / " +
           bits.right(3);
    if (!g.kind) {
      auto path = pathFor(g.w);
      QString raw;
      for (int i : path)
        raw += g.bits[i] ? '1' : '0';
      s += "\n蛇形位流（含掩码）：" + raw;
    }
    trace->setPlainText(s);
    res->clear();
  };
  QObject::connect(y, &QSlider::valueChanged, &d, refresh);
  l.addWidget(push(L22("核对读位", "Check bits"), [&] {
    res->setText(guess->text() == bits.left(8) ? "正确"
                                               : "下一组为 " + bits.left(8));
  }));
  l.addWidget(push(L22("独立解码并显示校验", "Decode and check"), [&] {
    auto s = readCode(g.render(), true);
    refresh();
    trace->appendPlainText(reverse(g));
    res->setText(s.isEmpty() ? "本次未能读出"
                             : s + ((g.kind == 7 || g.kind == 9)
                                        ? checkDigits(s.section('\n', -1))
                                        : QString()));
  }));
  refresh();
  d.exec();
}
} // namespace Lab
