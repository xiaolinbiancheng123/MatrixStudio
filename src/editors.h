#pragma once
#include "inspect.h"
namespace Lab {
struct Layers : QWidget {
  Grid g;
  QVector<QByteArray> planes;
  QVector<bool> visible, locked;
  QBitArray sel;
  QByteArray clipboard;
  QPolygonF poly;
  int layer = 0, tool = 0, anchor = -1, clipStart = 0;
  bool append = false;
  std::function<void()> changed;
  Layers(Grid a) : g(a), sel(g.bits.size(), true) {
    setMinimumSize(530, 510);
    add();
  }
  void add() {
    layer = planes.size();
    planes << QByteArray(g.bits.size(), 2);
    visible << true;
    locked << false;
  }
  Grid merged() const {
    Grid r = g;
    for (int j = 0; j < planes.size(); j++)
      if (visible[j])
        for (int i = 0; i < r.bits.size(); i++)
          if (planes[j][i] < 2)
            r.bits[i] = planes[j][i];
    return r;
  }
  double scale() const {
    return qMin(width() / double(g.w + 2), height() / double(g.h + 2));
  }
  QPointF offset() const {
    return QPointF((width() - g.w * scale()) / 2,
                   (height() - g.h * scale()) / 2);
  }
  int at(QPointF p) {
    p -= offset();
    int x = floor(p.x() / scale()), y = floor(p.y() / scale());
    return x >= 0 && x < g.w && y >= 0 && y < g.h ? y * g.w + x : -1;
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.fillRect(rect(), QColor("#101a26"));
    auto r = merged();
    p.translate(offset());
    double d = scale();
    for (int i = 0; i < g.bits.size(); i++) {
      QRectF box(i % g.w * d, i / g.w * d, d, d);
      p.fillRect(box, r.bits[i] ? Qt::black : Qt::white);
      if (!sel.testBit(i))
        p.fillRect(box, QColor(60, 127, 176, 155));
    }
    p.setPen(QPen(QColor("#fc8554"), 2));
    p.drawPolyline(poly);
  }
  void fill(int v) {
    if (locked[layer])
      return;
    for (int i = 0; i < sel.size(); i++)
      if (sel[i])
        planes[layer][i] = v;
    update();
  }
  void copy() {
    clipboard = QByteArray(sel.size(), 2);
    auto a = merged();
    clipStart = -1;
    int x = g.w, y = g.h;
    for (int i = 0; i < sel.size(); i++)
      if (sel[i]) {
        x = qMin(x, i % g.w);
        y = qMin(y, i / g.w);
        clipboard[i] = a.bits[i];
      }
    clipStart = y * g.w + x;
  }
  void paste(int target) {
    if (locked[layer])
      return;
    for (int i = 0; i < clipboard.size(); i++)
      if (clipboard[i] != 2) {
        int x = target % g.w + i % g.w - clipStart % g.w,
            y = target / g.w + i / g.w - clipStart / g.w;
        if (x >= 0 && x < g.w && y >= 0 && y < g.h)
          planes[layer][y * g.w + x] = clipboard[i];
      }
    update();
  }
  void point(QMouseEvent *e) {
    int i = at(e->position());
    if (i < 0)
      return;
    if (tool == 2) {
      poly << e->position() - offset();
      update();
      return;
    }
    if (tool == 0 && sel[i] && !locked[layer])
      planes[layer][i] = (e->buttons() & Qt::RightButton) ? 0 : 1;
    update();
  }
  void mousePressEvent(QMouseEvent *e) override {
    anchor = at(e->position());
    if (anchor < 0)
      return;
    append = e->modifiers() & Qt::ShiftModifier;
    poly.clear();
    if (tool == 3)
      paste(anchor);
    else
      point(e);
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    if (anchor >= 0)
      point(e);
  }
  void mouseReleaseEvent(QMouseEvent *e) override {
    int j = at(e->position());
    if (anchor >= 0 && j >= 0 && (tool == 1 || tool == 2)) {
      if (!append)
        sel.fill(false);
      QRect area(QPoint(anchor % g.w, anchor / g.w), QPoint(j % g.w, j / g.w));
      for (int i = 0; i < sel.size(); i++) {
        QPoint a(i % g.w, i / g.w);
        if (tool == 1
                ? area.normalized().contains(a)
                : poly.containsPoint(QPointF(a.x() + .5, a.y() + .5) * scale(),
                                     Qt::OddEvenFill))
          sel.setBit(i);
      }
    }
    anchor = -1;
    poly.clear();
    update();
  }
};
inline void layers(QWidget *parent, Grid g, std::function<void(Grid)> commit) {
  QDialog d(parent);
  d.resize(1050, 680);
  d.setWindowTitle("独立图层编辑器 · 合成后新建标签，不覆盖源图");
  QHBoxLayout l(&d);
  auto canvas = new Layers(g);
  l.addWidget(canvas, 1);
  auto r = new QVBoxLayout;
  l.addLayout(r);
  auto list = new QListWidget;
  list->setMaximumWidth(265);
  r->addWidget(list);
  auto tool = new QComboBox;
  tool->addItems({L22("画笔：左黑右白", "Brush: left black/right white"),
                  L22("矩形 · Shift 并选", "Rectangle + Shift to extend"),
                  L22("套索 · Shift 并选", "Lasso + Shift to extend"),
                  L22("粘贴：点击目标左上角", "Paste: click top left")});
  r->addWidget(tool);
  QObject::connect(tool, &QComboBox::currentIndexChanged, &d,
                   [&](int i) { canvas->tool = i; });
  auto sync = [&] {
    QSignalBlocker block(list);
    list->clear();
    for (int i = 0; i < canvas->planes.size(); i++)
      list->addItem(QString("%1  %2  图层 %3")
                        .arg(canvas->visible[i] ? L22("显示", "Visible")
                                                : L22("隐藏", "Hidden"),
                             canvas->locked[i] ? L22("锁定", "Locked")
                                               : L22("可写", "Editable"))
                        .arg(i + 1));
    list->setCurrentRow(canvas->layer);
    canvas->update();
  };
  QObject::connect(list, &QListWidget::currentRowChanged, &d, [&](int i) {
    if (i >= 0)
      canvas->layer = i;
  });
  auto b = [&](QString s, std::function<void()> f) {
    r->addWidget(push(s, f));
  };
  b(L22("新增上层", "Add layer"), [&] {
    canvas->add();
    sync();
  });
  b(L22("切换可见", "Visibility"), [&] {
    int i = canvas->layer;
    canvas->visible[i] = !canvas->visible[i];
    sync();
  });
  b(L22("锁定 / 解锁", "Lock / unlock"), [&] {
    int i = canvas->layer;
    canvas->locked[i] = !canvas->locked[i];
    sync();
  });
  b(L22("上移一层", "Move up"), [&] {
    int i = canvas->layer;
    if (i + 1 < canvas->planes.size()) {
      canvas->planes.swapItemsAt(i, i + 1);
      canvas->visible.swapItemsAt(i, i + 1);
      canvas->locked.swapItemsAt(i, i + 1);
      canvas->layer++;
      sync();
    }
  });
  b(L22("全选", "Select all"), [&] {
    canvas->sel.fill(true);
    canvas->update();
  });
  b(L22("反选", "Invert selection"), [&] {
    canvas->sel = ~canvas->sel;
    canvas->update();
  });
  b(L22("复制选区", "Copy selection"), [&] {
    canvas->copy();
    tool->setCurrentIndex(3);
  });
  b(L22("选区填黑", "Fill black"), [&] { canvas->fill(1); });
  b(L22("选区填白", "Fill white"), [&] { canvas->fill(0); });
  b(L22("擦至透明", "Erase to transparent"), [&] { canvas->fill(2); });
  b(L22("保存分层文件", "Save layers"), [&] {
    QString f =
        QFileDialog::getSaveFileName(&d, "保存图层", {}, "Layers (*.mlayers)");
    if (f.isEmpty())
      return;
    QJsonArray a;
    for (int i = 0; i < canvas->planes.size(); i++)
      a.append(QJsonObject{{"bits", QString(canvas->planes[i].toBase64())},
                           {"show", canvas->visible[i]},
                           {"lock", canvas->locked[i]}});
    if (!put(f, QJsonDocument(
                    QJsonObject{{"base", canvas->g.json()}, {"layers", a}})
                    .toJson()))
      QMessageBox::warning(&d, "写入失败", f);
  });
  b(L22("打开分层文件", "Load layers"), [&] {
    auto o = QJsonDocument::fromJson(
                 get(QFileDialog::getOpenFileName(&d, L22("打开", "Open"), {},
                                                  "Layers (*.mlayers)")))
                 .object();
    auto base = Grid::from(o["base"].toObject());
    auto a = o["layers"].toArray();
    if (!base.w || a.isEmpty())
      return;
    for (auto x : a)
      if (QByteArray::fromBase64(x.toObject()["bits"].toString().toLatin1())
              .size() != base.bits.size())
        return;
    canvas->g = base;
    canvas->planes.clear();
    canvas->locked.clear();
    canvas->visible.clear();
    canvas->clipboard.clear();
    canvas->sel = QBitArray(base.bits.size(), true);
    for (auto x : a) {
      auto m = x.toObject();
      canvas->add();
      canvas->planes.last() =
          QByteArray::fromBase64(m["bits"].toString().toLatin1());
      canvas->visible.last() = m["show"].toBool();
      canvas->locked.last() = m["lock"].toBool();
    }
    sync();
  });
  b(L22("合成到新标签", "Merge to new tab"), [&] {
    commit(canvas->merged());
    d.accept();
  });
  sync();
  d.exec();
}
struct PatchFile {
  QFile f;
  QMap<qint64, char> edits;
  bool save(QString name) {
    if (name.isEmpty() || QFileInfo(name) == QFileInfo(f) ||
        QFileInfo::exists(name) || !f.seek(0))
      return false;
    QSaveFile dst(name);
    if (!dst.open(QIODevice::WriteOnly))
      return false;
    while (!f.atEnd()) {
      auto pos = f.pos();
      auto a = f.read(1 << 20);
      if (a.isEmpty())
        return false;
      for (auto it = edits.lowerBound(pos);
           it != edits.end() && it.key() < pos + a.size(); ++it)
        a[it.key() - pos] = it.value();
      if (dst.write(a) != a.size())
        return false;
    }
    return dst.commit();
  }
};
inline void hexEdit(QWidget *parent) {
  PatchFile data;
  data.f.setFileName(
      QFileDialog::getOpenFileName(parent, "选择文件 · 原件只读"));
  if (!data.f.open(QIODevice::ReadOnly))
    return;
  QDialog d(parent);
  d.resize(1080, 680);
  d.setWindowTitle("分页编辑 · " + data.f.fileName());
  QVBoxLayout layout(&d);
  auto row = new QHBoxLayout;
  layout.addLayout(row);
  auto at = new QLineEdit("0");
  auto grid = new QTableWidget(16, 17);
  auto info = new QLabel;
  layout.addWidget(grid);
  layout.addWidget(info);
  grid->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
  for (int j = 0; j < 17; j++) {
    grid->setHorizontalHeaderItem(
        j, new QTableWidgetItem(j < 16 ? hx(j) : "ASCII"));
    grid->setColumnWidth(j, j < 16 ? 45 : 190);
  }
  qint64 start = 0;
  QByteArray buf;
  auto show = [&](qint64 offset) {
    QSignalBlocker block(grid);
    start = qBound<qint64>(0, offset, qMax<qint64>(0, data.f.size() - 1)) /
            256 * 256;
    at->setText(QString::number(start));
    data.f.seek(start);
    buf = data.f.read(256);
    grid->clearContents();
    for (int j = 0; j < 16; j++) {
      grid->setVerticalHeaderItem(
          j, new QTableWidgetItem(QString::number(start + j * 16, 16)));
      QString chars;
      for (int k = 0; k < 16; k++) {
        int i = j * 16 + k;
        auto b = new QTableWidgetItem;
        if (i >= buf.size())
          b->setFlags(Qt::NoItemFlags);
        else {
          int x = quint8(data.edits.value(start + i, buf[i]));
          b->setText(hx(x));
          if (data.edits.contains(start + i))
            b->setForeground(QColor("orange"));
          chars += QChar(x >= 32 && x < 127 ? x : 46);
        }
        grid->setItem(j, k, b);
      }
      auto text = new QTableWidgetItem(chars);
      text->setFlags(Qt::ItemIsEnabled);
      grid->setItem(j, 16, text);
    }
    info->setText(
        QString("%1 字节 · %2 个修改 · 输入两位十六进制，关闭将丢弃未导出修改")
            .arg(data.f.size())
            .arg(data.edits.size()));
  };
  QObject::connect(grid, &QTableWidget::cellChanged, &d, [&](int y, int x) {
    int i = y * 16 + x;
    if (x >= 16 || i >= buf.size())
      return;
    auto s = grid->item(y, x)->text();
    if (QRegularExpression("^[0-9a-fA-F]{2}$").match(s).hasMatch()) {
      char v = char(s.toInt(nullptr, 16));
      if (v == buf[i])
        data.edits.remove(start + i);
      else
        data.edits[start + i] = v;
    }
    QTimer::singleShot(0, &d, [&] { show(start); });
  });
  row->addWidget(push(L22("上一页", "Previous"), [&] { show(start - 256); }));
  row->addWidget(at);
  row->addWidget(push(L22("偏移跳转", "Go to offset"),
                      [&] { show(at->text().toLongLong()); }));
  row->addWidget(push(L22("下一页", "Next"), [&] { show(start + 256); }));
  row->addWidget(push(L22("导出新副本", "Export copy"), [&] {
    auto f = QFileDialog::getSaveFileName(&d, "使用未占用的新文件名");
    if (!f.isEmpty())
      info->setText(data.save(f) ? "已导出 " + f : "写入失败或目标已存在");
  }));
  show(0);
  d.exec();
}
} // namespace Lab
