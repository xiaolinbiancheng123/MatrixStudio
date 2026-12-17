#pragma once
#include "academy.h"
namespace Lab {
inline int power(int n) {
  int v = 1;
  n = (n % 255 + 255) % 255;
  while (n--)
    v = mul(v, 2);
  return v;
}
inline int inverse(int v) {
  int u = 1;
  for (int i = 0; i < 254; i++)
    u = mul(u, v);
  return u;
}
inline QByteArray syndromes(QByteArray a, int n) {
  QByteArray s;
  for (int i = 0; i < n; i++) {
    int v = 0, x = power(i);
    for (unsigned char c : a)
      v = mul(v, x) ^ c;
    s.append(char(v));
  }
  return s;
}
inline QByteArray correct(QByteArray a, int n, QStringList &trace) {
  if (n < 2 || n >= a.size() || a.size() > 255)
    return {};
  auto s = syndromes(a, n);
  trace << "综合征 S：" + s.toHex(' ').toUpper();
  if (s == QByteArray(n, 0)) {
    trace << "满足所有校验式";
    return a;
  }
  QVector<int> C(n + 1), B(n + 1);
  C[0] = B[0] = 1;
  int len = 0, m = 1, b = 1;
  for (int i = 0; i < n; i++) {
    int d = quint8(s[i]);
    for (int j = 1; j <= len; j++)
      d ^= mul(C[j], quint8(s[i - j]));
    if (d == 0)
      m++;
    else {
      auto old = C;
      int scale = mul(d, inverse(b));
      for (int j = m; j <= n; j++)
        C[j] ^= mul(scale, B[j - m]);
      if (2 * len <= i) {
        len = i + 1 - len;
        B = old;
        b = d;
        m = 1;
      } else
        m++;
    }
    QStringList terms;
    for (int j = 0; j <= len; j++)
      terms << hx(C[j]);
    trace << QString("BM 轮 %1：偏差 %2，阶 %3，定位多项式（低次起） %4")
                 .arg(i + 1)
                 .arg(hx(d))
                 .arg(len)
                 .arg(terms.join(' '));
  }
  if (2 * len > n || len == 0)
    return {};
  QVector<int> loc;
  for (int i = 0; i < a.size(); i++) {
    int x = power(i + 1 - a.size()), v = 0;
    for (int j = len; j >= 0; j--)
      v = mul(v, x) ^ C[j];
    if (!v)
      loc << i;
  }
  if (loc.size() != len)
    return {};
  QVector<QVector<int>> A(len, QVector<int>(len + 1));
  for (int i = 0; i < len; i++) {
    for (int j = 0; j < len; j++)
      A[i][j] = power(i * (a.size() - 1 - loc[j]));
    A[i][len] = quint8(s[i]);
  }
  for (int i = 0; i < len; i++) {
    int pivot = i;
    while (pivot < len && !A[pivot][i])
      pivot++;
    if (pivot == len)
      return {};
    A.swapItemsAt(pivot, i);
    int u = inverse(A[i][i]);
    for (int j = i; j <= len; j++)
      A[i][j] = mul(A[i][j], u);
    for (int r = 0; r < len; r++)
      if (r != i) {
        int f = A[r][i];
        for (int j = i; j <= len; j++)
          A[r][j] ^= mul(A[i][j], f);
      }
  }
  for (int i = 0; i < len; i++) {
    int p = loc[i];
    int val = A[i][len];
    trace << QString("位置 %1（从零起）: %2 XOR %3 = %4")
                 .arg(p)
                 .arg(hx(quint8(a[p])), hx(val), hx(quint8(a[p]) ^ val));
    a[p] ^= char(val);
  }
  if (syndromes(a, n) != QByteArray(n, 0))
    return {};
  trace << "复算综合征全零。超出纠错半径仍可能误纠正，需另核对原文。";
  return a;
}
inline void decoder(QWidget *parent) {
  QDialog d(parent);
  d.resize(860, 640);
  d.setWindowTitle("RS 反解 · 单个 QR 纠错块 · 0x11D");
  QVBoxLayout l(&d);
  auto course = Course("Hello");
  auto input = new QLineEdit;
  auto n = new QSpinBox;
  n->setRange(2, 128);
  n->setValue(7);
  n->setPrefix("纠错字节数：");
  auto out = new QPlainTextEdit;
  out->setReadOnly(true);
  l.addWidget(new QLabel(
      "输入完整块（数据 + 纠错，十六进制）。多块二维码需先解交织。"));
  l.addWidget(input);
  l.addWidget(n);
  auto example = [&] {
    auto bytes = course.dc + course.ec;
    bytes[1] ^= 35;
    bytes[10] ^= 9;
    bytes[20] ^= 123;
    input->setText(bytes.toHex(' '));
    n->setValue(7);
  };
  example();
  l.addWidget(push(L22("还原三处损坏样例", "Reset 3-error example"), example));
  auto run = [&] {
    auto s = input->text().remove(QRegularExpression("\\s"));
    if (s.size() > 510 || s.size() % 2 ||
        s.contains(QRegularExpression("[^A-Fa-f0-9]"))) {
      out->setPlainText("不是有效十六进制块");
      return;
    }
    QStringList log;
    auto fixed = correct(QByteArray::fromHex(s.toLatin1()), n->value(), log);
    log << (fixed.isEmpty()
                ? QString("未找到有效纠正。请检查长度、分块与错误数量。")
                : "恢复的数据：" + fixed.chopped(n->value()).toHex(' ') +
                      "\n完整块：" + fixed.toHex(' '));
    out->setPlainText(log.join('\n'));
  };
  l.addWidget(push(L22("综合征 → 定位 → 求错误值 → 复核",
                       "Syndromes / Locator / Errors / Verify"),
                   run));
  l.addWidget(out);
  run();
  d.exec();
}
} // namespace Lab
