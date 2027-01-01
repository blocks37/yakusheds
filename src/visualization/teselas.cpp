#include "teselas.h"
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSettings>
#include <QStandardPaths>
#include "../core/tipos.h"
#include "pintor.h"
namespace ys {
const QVector<FuenteBase>& fuentes_base() {
  static QVector<FuenteBase> F;
  F = {{"osm", "Calles y pueblos", "https://tile.openstreetmap.org/{z}/{x}/{y}.png", "© Colaboradores de OpenStreetMap", 19},
       {"topo", "Topográfico", "https://a.tile.opentopomap.org/{z}/{x}/{y}.png",
        "© OpenStreetMap, SRTM · Estilo © OpenTopoMap (CC-BY-SA)", 17},
       {"satelite", "Satélite",
        "https://tiles.maps.eox.at/wmts/1.0.0/s2cloudless_3857/default/g/{z}/{y}/{x}.jpg",
        "Sentinel-2 cloudless, EOX IT Services GmbH (contiene datos Copernicus Sentinel modificados 2016 y 2017)", 14}};
  QString u = QSettings().value("base_propia").toString();
  if (!u.isEmpty()) F.push_back({"propia", "Propio", u, QSettings().value("base_propia_credito").toString(), 20});
  return F;
}
Teselas::Teselas(QObject* p) : QObject(p), r_(new QNetworkAccessManager(this)) {
  r_->setTransferTimeout(20000);
}
void Teselas::usa(const QString& id) {
  serie_++;
  f_ = {};
  m_.clear();
  curso_.clear();
  perdidas_.clear();
  falla_.clear();
  for (auto& q : fuentes_base())
    if (q.id == id) f_ = q;
  if (!activa()) return;
  dir_ = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/teselas/" + id;
  if (id == "propia") dir_ += QString::number(qHash(f_.url), 16);
}
void Teselas::pide(int z, int x0, int y0, int x1, int y1) {
  if (!activa()) return;
  if (m_.size() > 900) m_.clear();
  const int n = 1 << z;
  for (int y = std::max(0, y0); y <= std::min(n - 1, y1); y++)
    for (int x = std::max(0, x0); x <= std::min(n - 1, x1); x++) {
      quint64 k = clave_tesela(z, x, y);
      if (m_.contains(k) || curso_.contains(k) || perdidas_.contains(k)) continue;
      QString ruta = QString("%1/%2/%3/%4").arg(dir_).arg(z).arg(x).arg(y);
      QImage im;
      if (im.load(ruta)) {
        m_.insert(k, im.convertToFormat(QImage::Format_RGB32));
        continue;
      }
      if (curso_.size() > 60) continue;
      curso_.insert(k);
      QString u = f_.url;
      u.replace("{z}", QString::number(z)).replace("{x}", QString::number(x)).replace("{y}", QString::number(y));
      QNetworkRequest q{QUrl(u)};
      q.setRawHeader("User-Agent", QByteArray("YakuSheds/") + VERSION + " (programa de escritorio de hidrologia)");
      q.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
      auto* a = r_->get(q);
      const int s = serie_;
      connect(a, &QNetworkReply::finished, this, [=, this] {
        a->deleteLater();
        if (s != serie_) return;
        curso_.remove(k);
        QByteArray d = a->readAll();
        QImage t;
        if (a->error() == QNetworkReply::NoError && t.loadFromData(d)) {
          m_.insert(k, t.convertToFormat(QImage::Format_RGB32));
          QDir().mkpath(QFileInfo(ruta).path());
          QFile w(ruta);
          if (w.open(QIODevice::WriteOnly)) w.write(d);
          if (!falla_.isEmpty()) emit cambio_estado(falla_ = "");
        } else {
          perdidas_.insert(k);
          if (falla_.isEmpty()) emit cambio_estado(falla_ = "No llega el mapa base: " + a->errorString());
        }
        emit llego();
      });
    }
}
}  // namespace ys
