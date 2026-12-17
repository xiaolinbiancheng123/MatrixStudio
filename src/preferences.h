#pragma once
#include "engine.h"
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>
namespace Pref {
inline bool en = false;
inline QString tr2(const char *zh, const char *english) {
  return QString::fromUtf8(en ? english : zh);
}
inline QString dark;
inline void apply(QSettings &cfg) {
  if (dark.isEmpty())
    dark = qApp->styleSheet();
  en = cfg.value("en", false).toBool();
  QString css = dark;
  if (cfg.value("light", false).toBool()) {
    for (auto pair :
         QStringList{"152130:f6f8fc", "e1eef5:172333", "32485d:c3d0df",
                     "1e3345:dae5f0", "23675e:116356", "0e1924:ffffff",
                     "395269:9aaabc", "274259:dbe6ee", "78eac7:126555"})
      css.replace(pair.left(6), pair.right(6));
  }
  css.replace("10pt",
              QString::number(qBound(9, cfg.value("font", 10).toInt(), 16)) +
                  "pt");
  qApp->setStyleSheet(css);
}
inline bool config(QWidget *parent, QSettings &cfg) {
  QDialog d(parent);
  d.setWindowTitle("Settings · 设置");
  QFormLayout l(&d);
  QComboBox lang, style;
  lang.addItems({"简体中文", "English"});
  lang.setCurrentIndex(en);
  style.addItems({"深色 / Dark", "浅色 / Light"});
  style.setCurrentIndex(cfg.value("light", false).toBool());
  QSpinBox font, seconds;
  font.setRange(9, 16);
  font.setValue(cfg.value("font", 10).toInt());
  seconds.setRange(2, 300);
  seconds.setValue(cfg.value("save", 5).toInt());
  l.addRow("Language · 语言", &lang);
  l.addRow("Theme · 主题", &style);
  l.addRow("Font · 字号", &font);
  l.addRow("Autosave · 存档秒数", &seconds);
  QDialogButtonBox bb(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  l.addRow(&bb);
  QObject::connect(&bb, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  QObject::connect(&bb, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  if (!d.exec())
    return false;
  bool restart = en != bool(lang.currentIndex());
  cfg.setValue("en", bool(lang.currentIndex()));
  cfg.setValue("light", bool(style.currentIndex()));
  cfg.setValue("font", font.value());
  cfg.setValue("save", seconds.value());
  cfg.sync();
  bool old = en;
  apply(cfg);
  en = old;
  if (restart)
    QMessageBox::information(parent, "Matrix Studio",
                             "Restart to switch language. 重启后切换语言。");
  return true;
}
inline void check(QWidget *owner) {
  auto mgr = new QNetworkAccessManager(owner);
  QNetworkRequest req(QUrl("https://api.github.com/repos/xiaolinbiancheng123/"
                           "MatrixStudio/releases/latest"));
  req.setTransferTimeout(12000);
  req.setHeader(QNetworkRequest::UserAgentHeader, "MatrixStudio/2.2.0");
  auto r = mgr->get(req);
  QObject::connect(r, &QNetworkReply::finished, owner, [=] {
    auto name =
        QJsonDocument::fromJson(r->readAll()).object()["tag_name"].toString();
    auto v =
        QVersionNumber::fromString(name.startsWith('v') ? name.mid(1) : name);
    mgr->deleteLater();
    if (r->error() != QNetworkReply::NoError || v.isNull()) {
      QMessageBox::warning(
          owner, "Matrix Studio",
          tr2("未取得版本信息。离线功能正常。",
              "Release check failed. Offline tools are available."));
      return;
    }
    auto msg = QString("Local: 2.2.0\nGitHub: ") + v.toString();
    if (v > QVersionNumber(2, 2, 0)) {
      if (QMessageBox::question(
              owner, "Matrix Studio",
              msg + tr2("\n打开下载页？", "\nOpen downloads?")) ==
          QMessageBox::Yes)
        QDesktopServices::openUrl(QUrl("https://github.com/xiaolinbiancheng123/"
                                       "MatrixStudio/releases/latest"));
    } else
      QMessageBox::information(owner, "Matrix Studio", msg);
  });
}
inline bool recover(QByteArray b) {
  auto o = QJsonDocument::fromJson(b).object();
  if (o["format"] != "MSD1" || o["documents"].toArray().isEmpty())
    return false;
  for (auto d : o["documents"].toArray())
    if (!Grid::from(d.toObject()).w)
      return false;
  return true;
}
} // namespace Pref
