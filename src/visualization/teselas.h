// YakuSheds · Mapa base por teselas: las pide, las guarda en disco y las sirve. Sin internet, usa lo guardado.
#pragma once
#include <QHash>
#include <QImage>
#include <QObject>
#include <QSet>
class QNetworkAccessManager;
namespace ys {
struct FuenteBase {
  QString id, nombre, url, credito;  // url con {z}, {x}, {y}
  int maximo;
};
const QVector<FuenteBase>& fuentes_base();
class Teselas : public QObject {
  Q_OBJECT
 public:
  explicit Teselas(QObject* p = nullptr);
  void usa(const QString& id);  // vacío: sin mapa base
  bool activa() const { return !f_.url.isEmpty(); }
  const FuenteBase& fuente() const { return f_; }
  void pide(int z, int x0, int y0, int x1, int y1);
  const QHash<quint64, QImage>& listas() const { return m_; }
  QString falla() const { return falla_; }
 signals:
  void llego();
  void cambio_estado(const QString& falla);

 private:
  FuenteBase f_;
  QNetworkAccessManager* r_;
  QHash<quint64, QImage> m_;
  QSet<quint64> curso_, perdidas_;
  QString dir_, falla_;
  int serie_ = 0;
};
}  // namespace ys
