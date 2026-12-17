#pragma once
#include "engine.h"
struct Canvas : QWidget {
  Grid g;
  QList<QByteArray> past, future;
  int tool = 0, zoom = 100, anchor = -1, last = -1, mark = -1;
  bool lines = true, diff = true, original = false, drag = false;
  QVector<int> path;
  std::function<void()> changed;
  std::function<void(QString)> hover;
  Canvas(Grid a) : g(a) {
    setMouseTracking(true);
    if (!g.kind)
      path = pathFor(g.w);
    setMinimumSize(420, 410);
  }
  double cell() const {
    return qMin(width() / double(g.w + 16),
                height() / double(g.h * g.dy() + 16));
  }
  QPointF origin() const {
    return QPointF((width() - cell() * g.w) / 2,
                   (height() - cell() * g.h * g.dy()) / 2);
  }
  QRectF box(int i) const {
    return QRectF(origin() +
                      QPointF(i % g.w * cell(), i / g.w * cell() * g.dy()),
                  QSizeF(cell(), cell() * g.dy()));
  }
  int index(QPointF p) {
    auto q = p - origin();
    int x = floor(q.x() / cell()), y = floor(q.y() / cell() / g.dy());
    return x >= 0 && x < g.w && y >= 0 && y < g.h ? x + y * g.w : -1;
  }
  void remember() {
    past << g.bits;
    if (past.size() > 80)
      past.removeFirst();
    future.clear();
  }
  void finish() {
    update();
    if (changed)
      changed();
  }
  void undo(bool redo = false) {
    auto &a = redo ? future : past, &b = redo ? past : future;
    if (a.isEmpty())
      return;
    b << g.bits;
    g.bits = a.takeLast();
    finish();
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.fillRect(rect(), QColor("#0c1722"));
    auto d = cell();
    p.fillRect(QRectF(origin() - QPointF(5 * d, 5 * d),
                      QSizeF((g.w + 10) * d, (g.h * g.dy() + 10) * d)),
               Qt::white);
    for (int i = 0; i < g.bits.size(); i++) {
      auto b = box(i);
      if ((original ? g.base : g.bits)[i])
        p.fillRect(b, Qt::black);
      if (lines && d >= 7) {
        p.setPen(QColor(112, 137, 160, 80));
        p.drawRect(b);
      }
      if (diff && !original && g.base[i] != g.bits[i])
        p.fillRect(b, QColor(251, 84, 76, 115));
    }
    if (mark >= 0 && mark < g.bits.size()) {
      p.setPen(QPen(QColor("#ff9c19"), 2));
      p.drawRect(box(mark));
      int k = path.indexOf(mark);
      if (k >= 0 && k + 1 < path.size()) {
        auto a = box(mark).center(), b = box(path[k + 1]).center();
        p.drawLine(a, b);
        auto v = (a - b) * .35, perp = QPointF(v.y(), -v.x()) * .55;
        p.drawLine(b, b + v + perp);
        p.drawLine(b, b + v - perp);
      }
    }
  }
  void set(int i, bool white) {
    if (i >= 0)
      g.bits[i] = white       ? 0
                  : tool == 2 ? !g.bits[i]
                  : tool == 3 ? g.base[i]
                              : 1;
  }
  void mousePressEvent(QMouseEvent *e) override {
    int i = index(e->position());
    if (original || i < 0)
      return;
    anchor = last = i;
    remember();
    drag = true;
    if (tool < 4)
      set(i, e->button() == Qt::RightButton || tool == 1);
    update();
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    int i = index(e->position());
    if (i < 0)
      return;
    int k = path.indexOf(i);
    if (hover)
      hover(QString("X %1   Y %2   •   原稿 %3 → 当前 %4   %5")
                .arg(i % g.w)
                .arg(i / g.w)
                .arg(int(g.base[i]))
                .arg(int(g.bits[i]))
                .arg(k < 0 ? ""
                           : QString(" 码流第 %1 位 / 码字 %2")
                                 .arg(k + 1)
                                 .arg(k / 8 + 1)));
    if (!drag || i == last)
      return;
    bool white = e->buttons() & Qt::RightButton || tool == 1;
    int j = tool >= 4 ? anchor : last;
    if (tool >= 4)
      g.bits = past.last();
    int x = j % g.w, y = j / g.w, dx = i % g.w - x, dy = i / g.w - y,
        n = qMax(abs(dx), abs(dy));
    if (tool == 5) {
      for (int a = qMin(x, x + dx); a <= qMax(x, x + dx); a++)
        for (int b = qMin(y, y + dy); b <= qMax(y, y + dy); b++)
          set(a + b * g.w, white);
    } else if (n)
      for (int t = tool >= 4 ? 0 : 1; t <= n; t++)
        set(x + qRound(dx * t / double(n)) +
                (y + qRound(dy * t / double(n))) * g.w,
            white);
    last = i;
    update();
  }
  void mouseReleaseEvent(QMouseEvent *) override {
    if (drag) {
      drag = false;
      finish();
    }
  }
  void magnify(int dz) {
    zoom = dz ? qBound(100, zoom + dz, 900) : 100;
    setMinimumSize(420 * zoom / 100, 410 * zoom / 100);
    updateGeometry();
  }
  void wheelEvent(QWheelEvent *e) override {
    magnify(e->angleDelta().y() > 0 ? 50 : -50);
    e->accept();
  }
};
