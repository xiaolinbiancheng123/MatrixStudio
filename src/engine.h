#pragma once
#include <QtConcurrent/QtConcurrentRun>
#include <QtWidgets/QtWidgets>
#include <ZXing/ReadBarcode.h>
#include <atomic>
#include <lua.hpp>
#include <memory>
#include <random>
#include <sqlite3.h>
#include <zint.h>
static const QStringList names = {
    "QR Code",  "Micro QR", "rMQR",    "Data Matrix", "Aztec", "PDF417",
    "Code 128", "EAN-13",   "Code 39", "UPC-A",       "ITF",   "Codabar"};
static const int codes[] = {58, 97, 145, 71, 92, 55, 20, 13, 8, 34, 3, 18};
struct Grid {
  int w = 0, h = 0, kind = 0;
  QString text, err;
  QByteArray bits, base;
  int dy() const { return h == 1 ? 45 : kind == 5 ? 3 : 1; }
  QImage render(int size = 6) const {
    if (!w)
      return {};
    int pad = h == 1 ? 14 : 4;
    QImage im((w + 2 * pad) * size, (h * dy() + 2 * pad) * size,
              QImage::Format_Grayscale8);
    im.fill(255);
    QPainter p(&im);
    for (int i = 0; i < bits.size(); i++)
      if (bits[i])
        p.fillRect((pad + i % w) * size, (pad + i / w * dy()) * size, size,
                   size * dy(), Qt::black);
    return im;
  }
  QJsonObject json() const {
    return {{"w", w},
            {"h", h},
            {"type", kind},
            {"text", text},
            {"bits", QString(bits.toBase64())},
            {"base", QString(base.toBase64())}};
  }
  static Grid from(QJsonObject o) {
    Grid g;
    g.w = o["w"].toInt();
    g.h = o["h"].toInt();
    g.kind = o["type"].toInt();
    g.text = o["text"].toString();
    g.bits = QByteArray::fromBase64(o["bits"].toString().toLatin1());
    g.base = QByteArray::fromBase64(o["base"].toString().toLatin1());
    if (g.w < 1 || g.w > 1152 || g.h < 1 || g.h > 200 ||
        g.bits.size() != g.w * g.h || g.base.size() != g.bits.size() ||
        g.kind < 0 || g.kind >= 12)
      return {};
    return g;
  }
};
static Grid generate(QString s, int k = 0, int v = 0, int l = 1,
                     int mask = -1) {
  Grid g;
  g.text = s;
  g.kind = k;
  if (k < 0 || k > 11 || s.isEmpty() || s.size() > 8000) {
    g.err = "请检查内容长度或码制";
    return g;
  }
  std::unique_ptr<zint_symbol, decltype(&ZBarcode_Delete)> z(ZBarcode_Create(),
                                                             ZBarcode_Delete);
  z->symbology = codes[k];
  z->input_mode = UNICODE_MODE;
  if (!k) {
    z->option_1 = l + 1;
    z->option_2 = v;
    z->option_3 = (mask + 1) << 8;
    if (s.toUtf8().size() != s.size())
      z->eci = 26;
  }
  auto b = s.toUtf8();
  if (ZBarcode_Encode(z.get(), (const unsigned char *)b.constData(),
                      b.size()) >= ZINT_ERROR) {
    g.err = QString::fromUtf8(z->errtxt);
    return g;
  }
  g.w = z->width;
  g.h = z->rows;
  for (int y = 0; y < g.h; y++)
    for (int x = 0; x < g.w; x++)
      g.bits.append(char((z->encoded_data[y][x / 8] >> (x % 8)) & 1));
  g.base = g.bits;
  return g;
}
static QString readCode(QImage im, bool info = false) {
  if (im.isNull())
    return {};
  im = im.convertToFormat(QImage::Format_Grayscale8);
  try {
    auto r =
        ZXing::ReadBarcode({im.constBits(), im.width(), im.height(),
                            ZXing::ImageFormat::Lum, int(im.bytesPerLine())});
    if (!r.isValid())
      return {};
    auto text = QString::fromStdString(r.text());
    return !info ? text
                 : QString::fromStdString(ZXing::ToString(r.format())) + "  V" +
                       QString::fromStdString(r.version()) + "  ECC " +
                       QString::fromStdString(r.ecLevel()) + "\n" + text;
  } catch (...) {
    return {};
  }
}
static bool put(QString file, QByteArray data) {
  QSaveFile f(file);
  return f.open(QIODevice::WriteOnly) && f.write(data) == data.size() &&
         f.commit();
}
static QByteArray get(QString file) {
  QFile f(file);
  if (f.open(QIODevice::ReadOnly) && f.size() < 64000000)
    return f.readAll();
  return {};
}
static QVector<int> pathFor(int n) {
  QVector<int> out;
  int v = (n - 17) / 4;
  if (v < 1 || v > 40 || n != 17 + 4 * v)
    return out;
  int count = v / 7 + 2,
      step = v == 32 ? 26 : ((v * 4 + count * 2 + 1) / (2 * count - 2)) * 2;
  QList<int> centers;
  if (v > 1) {
    centers << 6;
    for (int j = 0; j < count - 1; j++)
      centers << n - 7 - j * step;
  }
  bool up = true;
  for (int c = n - 1; c > 0; c -= 2) {
    if (c == 6)
      c--;
    for (int t = 0; t < n; t++)
      for (int dx = 0; dx < 2; dx++) {
        int x = c - dx, y = up ? n - 1 - t : t;
        if (x == 6 || y == 6 || (x < 9 && y < 9) || (x >= n - 8 && y < 9) ||
            (y >= n - 8 && x < 9) ||
            (v >= 7 && ((x >= n - 11 && y < 6) || (y >= n - 11 && x < 6))))
          continue;
        bool hit = false;
        for (int a : centers)
          for (int b : centers)
            if (!((a == 6 && (b == 6 || b == n - 7)) ||
                  (a == n - 7 && b == 6)) &&
                abs(x - a) <= 2 && abs(y - b) <= 2)
              hit = true;
        if (!hit)
          out << y * n + x;
      }
    up = !up;
  }
  return out;
}
