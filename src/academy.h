#pragma once
#include "canvas.h"
namespace Lab {
inline QString bit(int x, int n = 8) {
  return QString::number(x, 2).rightJustified(n, '0');
}
inline QString hx(int x) {
  return QString::number(x, 16).rightJustified(2, '0').toUpper();
}
inline int mul(int a, int b, QStringList *log = nullptr) {
  int r = 0;
  while (b) {
    if (b & 1)
      r ^= a;
    if (log)
      *log << hx(a) + " × " + hx(b) + " → " + hx(r);
    a = (a << 1) ^ ((a & 128) ? 285 : 0);
    b >>= 1;
  }
  return r;
}
inline QByteArray rs(QByteArray input, int n, QStringList *log = nullptr) {
  QByteArray g(1, 1), r(n, 0);
  int factor = 1;
  for (int k = 0; k < n; k++) {
    QByteArray next(k + 2, 0);
    for (int i = 0; i < g.size(); i++) {
      next[i] ^= g[i];
      next[i + 1] ^= char(mul(quint8(g[i]), factor));
    }
    g = next;
    factor = mul(factor, 2);
  }
  if (log)
    *log << "生成多项式：" + g.toHex(' ').toUpper();
  int row = 0;
  for (unsigned char x : input) {
    int f = x ^ quint8(r[0]);
    r.remove(0, 1);
    r.append(char(0));
    QString a = r.toHex(' '), p;
    for (int i = 0; i < n; i++) {
      int v = mul(f, quint8(g[i + 1]));
      p += hx(v) + " ";
      r[i] ^= char(v);
    }
    if (log)
      *log << QString("%1 · 输入 %2 · 反馈 %3\n移位 %4\n乘积 %5\n异或 %6")
                  .arg(++row)
                  .arg(hx(x), hx(f), a, p, r.toHex(' ').toUpper());
  }
  return r;
}
inline QString binary(QByteArray b) {
  QString s;
  for (unsigned char x : b)
    s += bit(x);
  return s;
}
struct Course {
  Grid g;
  QStringList title = {
      L22("认识二维码", "Introduction"), L22("创建网格", "Grid"),
      L22("定位图案", "Finders"),        L22("白色分隔", "Separators"),
      L22("时序图案", "Timing"),         L22("固定黑块", "Dark module"),
      L22("UTF-8 字节", "UTF-8 bytes"),  L22("组装位串", "Bit stream"),
      L22("补齐数据", "Padding"),        L22("RS 余数", "RS parity"),
      L22("蛇形填充", "Zigzag"),         L22("应用掩码", "Mask"),
      L22("两份格式", "Format copies"),  L22("扫码验收", "Verify")};
  QStringList hint = {"V1-L 字节模式，掩码 0。点击下一步。",
                      "边长 17+4×1=21。灰色未填，左黑右白，也可用下方按键。",
                      "7×7 黑外框、白色内环、3×3 黑心。",
                      "在定位方块外补白色边界。",
                      "第 6 行与列，偶数位黑，奇数位白。",
                      "坐标 (8,13) 固定为黑色。",
                      "每个 UTF-8 字节写八位，空格可选。",
                      "0100 + 8 位字节数 + 正文 + 四个零。",
                      "只填新增部分：交替 EC 和 11，补到 19 字节。",
                      "填写 7 字节余数。可在计算台逐轮核对。",
                      "右下开始，列对之内先右后左，填入掩码前的位。",
                      "仅翻转行列之和为偶数的码流格，填写翻转后的颜色。",
                      "L=01，掩码 000，BCH 余数后异或 5412，按提示填两份。",
                      "下方显示真实矩阵识别结果，可将作品送到编辑器。"};
  QVector<int> cells[14];
  QString answer[14];
  QByteArray dc, ec;
  QStringList rounds;
  Course(QString s) {
    auto body = s.toUtf8();
    if (body.isEmpty() || body.size() > 17)
      return;
    g.w = g.h = 21;
    g.text = s;
    g.bits = QByteArray(441, 0);
    auto path = pathFor(21);
    QString raw = "0100" + bit(body.size()) + binary(body) + "0000";
    answer[6] = binary(body);
    answer[7] = raw;
    for (int j = 0; j < raw.size(); j += 8)
      dc.append(char(raw.mid(j, 8).toInt(nullptr, 2)));
    bool flip = false;
    while (dc.size() < 19) {
      dc.append(char(flip ? 17 : 236));
      flip = !flip;
    }
    answer[8] = binary(dc).mid(raw.size());
    ec = rs(dc, 7, &rounds);
    answer[9] = binary(ec);
    QString stream = binary(dc + ec);
    auto set = [&](int k, int x, int y, int z) {
      cells[k] << y * 21 + x;
      answer[k] += QString::number(z);
      g.bits[y * 21 + x] = char(z);
    };
    for (QPoint p : {QPoint(3, 3), QPoint(17, 3), QPoint(3, 17)})
      for (int dy = -4; dy <= 4; dy++)
        for (int dx = -4; dx <= 4; dx++) {
          int x = p.x() + dx, y = p.y() + dy, d = qMax(abs(dx), abs(dy));
          if (x >= 0 && x < 21 && y >= 0 && y < 21)
            set(d == 4 ? 3 : 2, x, y, d != 2 && d != 4);
        }
    for (int i = 8; i <= 12; i++) {
      set(4, i, 6, 1 - i % 2);
      set(4, 6, i, 1 - i % 2);
    }
    set(5, 8, 13, 1);
    for (int j = 0; j < path.size(); j++) {
      int i = path[j], v = stream[j].digitValue();
      set(10, i % 21, i / 21, v);
      if (i % 2 == 0)
        set(11, i % 21, i / 21, 1 - v);
    }
    int data = 8, r = data << 10;
    for (int i = 14; i >= 10; i--)
      if (r & (1 << i))
        r ^= 0x537 << (i - 10);
    int f = ((data << 10) | r) ^ 0x5412;
    for (int i = 14; i >= 0; i--)
      set(12, 8, i < 6 ? i : i < 8 ? i + 1 : 6 + i, (f >> i) & 1);
    for (int i = 14; i >= 0; i--)
      set(12, i < 8 ? 20 - i : i == 8 ? 7 : 14 - i, 8, (f >> i) & 1);
    g.base = g.bits;
  }
};
struct LessonBoard : QWidget {
  QByteArray a;
  int mark = -1;
  std::function<void(int, int)> paint;
  LessonBoard() { setMinimumSize(330, 330); }
  int sizeCell() const { return qMin(width(), height()) / 29; }
  QPoint start() const {
    return rect().center() - QPoint(21 * sizeCell() / 2, 21 * sizeCell() / 2);
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    int d = sizeCell();
    p.fillRect(rect(), Qt::white);
    for (int i = 0; i < a.size(); i++) {
      QRect r(start() + QPoint(i % 21 * d, i / 21 * d), QSize(d, d));
      p.fillRect(r, a[i] == 2 ? QColor("#bdccdc")
                    : a[i]    ? Qt::black
                              : Qt::white);
      if (mark >= 0) {
        p.setPen(i == mark ? QPen(QColor("#ff7849"), 3)
                           : QPen(QColor("#798da7"), 1));
        p.drawRect(r.adjusted(1, 1, -1, -1));
      }
    }
  }
  void mousePressEvent(QMouseEvent *e) override {
    auto v = e->position().toPoint() - start();
    if (v.x() >= 0 && v.y() >= 0 && v.x() < 21 * sizeCell() &&
        v.y() < 21 * sizeCell())
      paint(v.y() / sizeCell() * 21 + v.x() / sizeCell(),
            e->button() == Qt::RightButton ? 0 : 1);
  }
};
inline QPushButton *push(QString text, std::function<void()> fn) {
  auto b = new QPushButton(text);
  QObject::connect(b, &QPushButton::clicked, b, fn);
  return b;
}
inline void calc(QWidget *parent,
                 QByteArray initial = QByteArray::fromHex(
                     "40548454c4c4f0ec11ec11ec11ec11ec11ec11")) {
  QDialog d(parent);
  d.setWindowTitle("有限域与 Reed–Solomon · GF(256) / 0x11D");
  d.resize(770, 660);
  QVBoxLayout l(&d);
  auto row = new QHBoxLayout;
  l.addLayout(row);
  auto a = new QLineEdit("40"), b = new QLineEdit("7F"),
       bytes = new QLineEdit(initial.toHex(' '));
  auto count = new QSpinBox;
  count->setRange(1, 128);
  count->setValue(7);
  auto out = new QPlainTextEdit;
  out->setReadOnly(true);
  row->addWidget(a);
  row->addWidget(b);
  auto op = new QComboBox;
  op->addItems({L22("乘法", "Multiply"), L22("除法", "Divide"),
                L22("异或", "XOR"), L22("逆元", "Inverse"),
                L22("对数 / 指数表", "Log / power table")});
  row->addWidget(op);
  row->addWidget(push(L22("计算", "Calculate"), [&] {
    bool xok, yok;
    int x = a->text().toInt(&xok, 16), y = b->text().toInt(&yok, 16);
    if (!xok || !yok || x < 0 || x > 255 || y < 0 || y > 255) {
      out->setPlainText("请输入 00–FF");
      return;
    }
    QStringList log;
    int v = 0, k = op->currentIndex();
    if (k == 4) {
      int z = 1;
      for (int i = 0; i < 255; i++) {
        log << QString("α^%1 = %2   log(%2) = %1").arg(i).arg(hx(z));
        z = mul(z, 2);
      }
    } else {
      if (k == 0)
        v = mul(x, y, &log);
      if (k == 2)
        v = x ^ y;
      if (k == 1 || k == 3) {
        int base = k == 1 ? y : x;
        if (!base) {
          out->setPlainText("零没有逆元");
          return;
        }
        int inv = 1;
        for (int i = 0; i < 254; i++)
          inv = mul(inv, base);
        log << "逆元 " + hx(inv);
        v = k == 1 ? mul(x, inv, &log) : inv;
      }
      log << "结果 " + hx(v);
    }
    out->setPlainText(log.join('\n'));
  }));
  l.addWidget(new QLabel("数据（十六进制，每字节两位） / 纠错字节数量"));
  l.addWidget(bytes);
  l.addWidget(count);
  auto run = [&] {
    auto s = bytes->text().remove(QRegularExpression("\\s"));
    if (s.isEmpty() || s.size() % 2 ||
        s.contains(QRegularExpression("[^a-fA-F0-9]")) ||
        s.size() / 2 + count->value() > 255) {
      out->setPlainText("检查字节，总长度不得超过 255");
      return;
    }
    QStringList lines;
    auto r = rs(QByteArray::fromHex(s.toLatin1()), count->value(), &lines);
    out->setPlainText("余数：" + r.toHex(' ').toUpper() + "\n" +
                      lines.join('\n'));
  };
  l.addWidget(push(
      L22("计算 RS · 查看寄存器每轮变化", "Compute RS register trace"), run));
  l.addWidget(out);
  run();
  d.exec();
}
inline void lesson(QWidget *parent, QString s,
                   std::function<void(Grid)> commit) {
  Course course(s);
  if (!course.g.w) {
    QMessageBox::information(parent, "内容过长",
                             "请在左侧输入 1 至 17 个 UTF-8 字节的内容。");
    return;
  }
  QDialog d(parent);
  d.resize(1150, 690);
  d.setWindowTitle("十四步手搓课 · V1-L / 0 · " + s);
  QHBoxLayout layout(&d);
  auto list = new QListWidget;
  list->setMaximumWidth(188);
  for (int i = 0; i < 14; i++)
    list->addItem(QString::number(i + 1) + "   " + course.title[i]);
  layout.addWidget(list);
  auto board = new LessonBoard;
  layout.addWidget(board, 2);
  auto l = new QVBoxLayout;
  layout.addLayout(l, 1);
  auto desc = new QLabel, feedback = new QLabel;
  for (auto label : {desc, feedback}) {
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
  }
  auto input = new QPlainTextEdit;
  auto progress = new QProgressBar;
  auto buttons = new QGridLayout;
  l->addWidget(desc);
  l->addWidget(input);
  l->addWidget(progress);
  l->addWidget(feedback);
  l->addLayout(buttons);
  l->addStretch();
  int step = 0, cursor = 0;
  QString attempts[14];
  QTimer play;
  QString path = dataDir + "/course.json";
  auto stored = QJsonDocument::fromJson(get(path)).object();
  if (stored["text"].toString() == s) {
    step = qBound(0, stored["step"].toInt(), 13);
    for (int i = 0; i < 14; i++)
      attempts[i] = stored[QString::number(i)].toString();
  }
  auto render = [&] {
    auto &ids = course.cells[step];
    auto expected = course.answer[step];
    QString cur = attempts[step];
    board->a = QByteArray(441, 2);
    for (int k = 0; k < step; k++)
      for (int i : course.cells[k])
        board->a[i] = k == 10
                          ? char(course.answer[10][course.cells[10].indexOf(i)]
                                     .digitValue())
                          : course.g.bits[i];
    int good = 0;
    cursor = -1;
    for (int j = 0; j < expected.size(); j++) {
      bool has = j < cur.size() && (cur[j] == '0' || cur[j] == '1');
      if (has && !ids.isEmpty())
        board->a[ids[j]] = char(cur[j].digitValue());
      if (has && cur[j] == expected[j])
        good++;
      else if (cursor < 0)
        cursor = j;
    }
    board->mark = ids.isEmpty() || cursor < 0 ? -1 : ids[cursor];
    progress->setRange(0, qMax(1, int(expected.size())));
    progress->setValue(expected.isEmpty() ? 1 : good);
    desc->setText(course.title[step] + "\n" + course.hint[step]);
    feedback->setText(step == 13   ? "独立识别：" + readCode(course.g.render())
                      : cursor < 0 ? "已完成，点击下一步"
                                   : QString("正确 %1 / %2 · 下一个第 %3 位")
                                         .arg(good)
                                         .arg(expected.size())
                                         .arg(cursor + 1));
    input->setVisible(ids.isEmpty() && !expected.isEmpty());
    board->update();
  };
  auto save = [&] {
    QJsonObject o{{"text", s}, {"step", step}};
    for (int i = 0; i < 14; i++)
      o[QString::number(i)] = attempts[i];
    put(path, QJsonDocument(o).toJson());
  };
  auto go = [&](int k) {
    play.stop();
    k = qBound(0, k, 13);
    for (int i = step; i < k; i++)
      attempts[i] = course.answer[i];
    step = k;
    QSignalBlocker b(list), c(input);
    list->setCurrentRow(k);
    input->setPlainText(attempts[k]);
    render();
  };
  auto fill = [&](int j, int v) {
    if (j < 0 || j >= course.answer[step].size())
      return;
    auto &a = attempts[step];
    a = a.leftJustified(course.answer[step].size(), '?');
    a[j] = QChar('0' + v);
    QSignalBlocker b(input);
    input->setPlainText(a);
    render();
  };
  board->paint = [&](int i, int v) { fill(course.cells[step].indexOf(i), v); };
  QObject::connect(input, &QPlainTextEdit::textChanged, &d, [&] {
    attempts[step] = input->toPlainText().remove(QRegularExpression("\\s"));
    render();
  });
  QObject::connect(list, &QListWidget::currentRowChanged, &d, go);
  QObject::connect(&play, &QTimer::timeout, &d, [&] {
    if (cursor < 0)
      play.stop();
    else
      fill(cursor, course.answer[step][cursor].digitValue());
  });
  int n = 0;
  auto add = [&](QString text, std::function<void()> fn) {
    buttons->addWidget(push(text, fn), n / 2, n % 2);
    n++;
  };
  add(L22("0 白", "0 White"), [&] { fill(cursor, 0); });
  add(L22("1 黑", "1 Black"), [&] { fill(cursor, 1); });
  add(L22("提示", "Hint"), [&] {
    if (cursor >= 0)
      feedback->setText("从当前位开始：" + course.answer[step].mid(cursor, 8));
  });
  add(L22("播放 / 停", "Play / Stop"), [&] {
    if (play.isActive())
      play.stop();
    else
      play.start(65);
  });
  add(L22("重做", "Redo"), [&] {
    attempts[step].clear();
    go(step);
  });
  add(L22("自动完成", "Auto-fill"), [&] {
    attempts[step] = course.answer[step];
    go(step);
  });
  add(L22("上一步", "Back"), [&] { go(step - 1); });
  add(L22("跳过 →", "Skip"), [&] { go(step + 1); });
  add(L22("GF 与 RS", "GF and RS"), [&] { calc(&d, course.dc); });
  add(L22("下一步 / 交付", "Next / Apply"), [&] {
    if (attempts[step] != course.answer[step])
      feedback->setText("请纠正位串或跳过");
    else if (step == 13) {
      commit(course.g);
      d.accept();
    } else
      go(step + 1);
  });
  go(step);
  d.exec();
  save();
}
} // namespace Lab
