#pragma once
#include "editors.h"
namespace Lab {
inline QImage rectify(QImage src, QPolygonF points, int n) {
  QTransform t;
  QPolygonF box{QPointF(0, 0), QPointF(n, 0), QPointF(n, n), QPointF(0, n)};
  if (!QTransform::quadToQuad(points, box, t))
    return {};
  QImage dst(n, n, QImage::Format_RGB32);
  dst.fill(Qt::white);
  QPainter p(&dst);
  p.setRenderHint(QPainter::SmoothPixmapTransform);
  p.setTransform(t);
  p.drawImage(0, 0, src);
  return dst;
}
inline QImage filter(QImage src, int kind, int cutoff) {
  auto a = src.convertToFormat(QImage::Format_Grayscale8);
  QImage dst = a.copy();
  for (int y = 0; y < a.height(); y++) {
    auto out = dst.scanLine(y);
    const auto row = a.constScanLine(y);
    for (int x = 0; x < a.width(); x++) {
      int v = row[x];
      if (kind == 1)
        v = v < cutoff ? 0 : 255;
      if (kind == 2)
        v = 255 - v;
      if (kind >= 3) {
        int w[9], sum = 0, j = 0;
        for (int dy = -1; dy <= 1; dy++)
          for (int dx = -1; dx <= 1; dx++) {
            int q = a.constScanLine(qBound(
                0, y + dy, a.height() - 1))[qBound(0, x + dx, a.width() - 1)];
            w[j++] = q;
            sum += q;
          }
        std::sort(w, w + 9);
        v = kind == 3   ? w[4]
            : kind == 4 ? qBound(0, 2 * v - sum / 9, 255)
            : kind == 5 ? w[0]
                        : w[8];
      }
      out[x] = v;
    }
  }
  return dst;
}
inline Grid sample(QImage a, int version, int threshold, bool repair) {
  int n = 17 + version * 4;
  Grid g;
  g.w = g.h = n;
  g.bits = QByteArray(n * n, 0);
  auto stdg = generate("A", 0, version, 0, 0);
  QBitArray fixed(n * n, true);
  for (int i : pathFor(n))
    fixed.clearBit(i);
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++) {
      int i = y * n + x, sum = 0;
      for (double dx : {.3, .5, .7})
        for (double dy : {.3, .5, .7})
          sum += qGray(a.pixel(int((x + dx) * a.width() / n),
                               int((y + dy) * a.height() / n)));
      g.bits[i] = sum < 9 * threshold;
    }
  g.base = g.bits;
  if (repair)
    for (int i = 0; i < n * n; i++) {
      int x = i % n, y = i / n;
      if (fixed[i] && !((x == 8 && (y <= 8 || y >= n - 7)) ||
                        (y == 8 && (x <= 8 || x >= n - 8))))
        g.bits[i] = stdg.bits[i];
    }
  g.text = readCode(g.render());
  return g;
}
struct Photo : QLabel {
  QPolygonF pts;
  QImage im;
  Photo() {
    setFixedSize(620, 510);
    setAlignment(Qt::AlignCenter);
  }
  void showImage(QImage a) {
    im = a;
    pts.clear();
    setPixmap(QPixmap::fromImage(im));
  }
  void mousePressEvent(QMouseEvent *e) override {
    auto pos = e->position() - QPointF((width() - im.width()) / 2.,
                                       (height() - im.height()) / 2.);
    if (pts.size() == 4 || e->button() == Qt::RightButton)
      pts.clear();
    if (im.rect().contains(pos.toPoint()) && e->button() == Qt::LeftButton)
      pts << pos;
    auto a = QPixmap::fromImage(im);
    QPainter p(&a);
    p.setPen(QPen(QColor("#ff5f2a"), 3));
    p.drawPolyline(pts);
    for (auto pt : pts)
      p.drawEllipse(pt, 4, 4);
    if (pts.size() == 4)
      p.drawLine(pts[3], pts[0]);
    p.end();
    setPixmap(a);
  }
};
inline void workshop(QWidget *parent, Grid g,
                     std::function<void(Grid)> commit) {
  QDialog d(parent);
  d.setWindowTitle("图像修复 · 依次点码区左上、右上、右下、左下角，不含白边");
  QHBoxLayout l(&d);
  auto img = new Photo;
  l.addWidget(img);
  auto r = new QVBoxLayout;
  l.addLayout(r);
  QImage initial = g.render(), current = initial;
  auto refresh = [&] {
    img->showImage(current.scaled(img->size(), Qt::KeepAspectRatio));
  };
  auto b = [&](QString n, std::function<void()> fn) {
    r->addWidget(push(n, fn));
  };
  auto result = new QLabel;
  result->setMaximumWidth(260);
  result->setWordWrap(true);
  result->setTextFormat(Qt::PlainText);
  b(L22("载入图像", "Open image"), [&] {
    auto f = QFileDialog::getOpenFileName(&d);
    QImage a(f);
    if (!a.isNull()) {
      current = initial = a.scaled(2000, 2000, Qt::KeepAspectRatio);
      refresh();
    }
  });
  auto modes = new QComboBox;
  modes->addItems({L22("灰度", "Grayscale"), L22("阈值二值化", "Threshold"),
                   L22("反色", "Invert"), L22("中值去噪", "Median"),
                   L22("锐化", "Sharpen"), L22("扩张黑色", "Dilate"),
                   L22("收缩黑色", "Erode")});
  r->addWidget(modes);
  auto threshold = new QSpinBox;
  threshold->setRange(1, 254);
  threshold->setValue(128);
  threshold->setPrefix(L22("阈值 ", "Threshold "));
  r->addWidget(threshold);
  b(L22("应用滤镜", "Apply filter"), [&] {
    current = filter(current, modes->currentIndex(), threshold->value());
    refresh();
  });
  b(L22("四角透视校正", "Rectify four corners"), [&] {
    auto pts = img->pts;
    if (pts.size() != 4) {
      result->setText("请先标四个角");
      return;
    }
    for (auto &p : pts) {
      p.rx() *= double(current.width()) / img->im.width();
      p.ry() *= double(current.height()) / img->im.height();
    }
    auto a = rectify(current, pts, 1062);
    if (!a.isNull()) {
      current = a;
      refresh();
    } else
      result->setText("四角无效");
  });
  b(L22("还原图片", "Reset"), [&] {
    current = initial;
    refresh();
  });
  auto v = new QSpinBox;
  v->setRange(1, 40);
  v->setValue(g.kind ? 1 : (g.w - 17) / 4);
  v->setPrefix(L22("采样二维码 V", "Sample QR V"));
  r->addWidget(v);
  auto fix = new QCheckBox(
      L22("重建定位、时序和校正图案", "Restore function patterns"));
  fix->setChecked(true);
  r->addWidget(fix);
  b(L22("识别当前图", "Decode image"), [&] {
    auto txt = readCode(current, true);
    result->setText(txt.isEmpty() ? "未读出" : txt);
  });
  b(L22("按无边框正方形采样到新标签", "Sample square to new tab"), [&] {
    commit(sample(current, v->value(), threshold->value(), fix->isChecked()));
    d.accept();
  });
  b(L22("导出处理图", "Export processed image"), [&] {
    auto f = QFileDialog::getSaveFileName(&d, L22("保存", "Save"), {},
                                          "PNG (*.png)");
    if (!f.isEmpty() && !current.save(f))
      result->setText("写入失败");
  });
  r->addWidget(result);
  refresh();
  d.exec();
}
} // namespace Lab
