// YakuSheds · Mapa: relieve, mapa base, varias cuencas, mapas temáticos, capas propias y herramientas de medir.
#pragma once
#include <QImage>
#include <QThreadPool>
#include <QTimer>
#include <QWidget>
#include "pintor.h"
namespace ys {
class Teselas;
struct CapaPropia {  // en coordenadas del terreno
  QString id, nombre;
  QColor color;
  bool visible = true, relleno = false;
  QVector<QPolygonF> lineas, poligonos;
  QVector<QPointF> puntos;
  QStringList rotulos;  // de los puntos
  bool letrero = false;  // los puntos son solo nombres: sin marca
  double grosor = 1.6;
};
class Mapa : public QWidget {
  Q_OBJECT
 public:
  enum Modo { Mover, Salida, Medir, Perfil };
  explicit Mapa(QWidget* p = nullptr);
  ~Mapa() override;
  void pon_terreno(std::shared_ptr<const Relieve> r);
  void pon_flujo(std::shared_ptr<const Flujo> f, std::shared_ptr<const RedGeneral> red);
  void pon_cuencas(const QVector<CuencaMapa>& c, const QString& activa);
  void pon_tema(std::shared_ptr<const Tematico> t);
  std::shared_ptr<const Tematico> tema() const { return tema_; }
  void pon_capas(const QVector<CapaPropia>& c);
  void pon_ver(const QString& capa, bool visible);  // sombra, altitud, rios, limites, cauce, rotulos, atenua
  bool ve(const QString& c) const { return ver_.contains(c); }
  void pon_base(const QString& id);
  void pon_opaco(double o);
  double curvas(const Encuadre& v) const;  // metros entre curvas de nivel para esa vista
  void modo(Modo m);
  Modo modo() const { return modo_; }
  void encuadra(const QString& cuenca = "activa");  // "activa", "todo", "tema" o el id de una cuenca
  void acerca(double f);
  void retema();
  void anima_agua(bool si);
  bool agua() const { return agua_.isActive(); }
  void pon_frente(double f);  // -1 apaga la onda
  void pon_marca(double x, double y);  // un punto señalado, por ejemplo desde el perfil; NaN lo quita
  void pon_espera(const QString& texto, double avance);  // aviso sobre el mapa mientras se prepara; vacío lo quita
  Escena escena() const;
  QImage imagen(QSize t, double dpr, bool adornos = true, const QString& cuenca = "activa");
  void dibuja_capas(QPainter& p, const Encuadre& v, double dpr, const Tematico* tema = nullptr) const;  // va encima del fondo
  Encuadre encuadre_de(const QString& cuenca, QSize t, double margen = .07) const;
  double escala() const;
  QString credito() const;
  Teselas* teselas() { return te_; }
 signals:
  void salida(double x, double y);
  void sobre(double x, double y, double z);
  void movido();
  void elige(const QString& cuenca);
  void linea(const QVector<QPointF>& p, bool acabada);
  void borra();

 protected:
  void paintEvent(QPaintEvent*) override;
  void showEvent(QShowEvent*) override;  // lo que se pidió con el mapa oculto se pinta al mostrarlo
  void wheelEvent(QWheelEvent*) override;
  void mousePressEvent(QMouseEvent*) override;
  void mouseMoveEvent(QMouseEvent*) override;
  void mouseReleaseEvent(QMouseEvent*) override;
  void mouseDoubleClickEvent(QMouseEvent*) override;
  void keyPressEvent(QKeyEvent*) override;
  void resizeEvent(QResizeEvent*) override;
  void leaveEvent(QEvent*) override;
  void changeEvent(QEvent*) override;

 private:
  std::shared_ptr<const Relieve> r_;
  std::shared_ptr<const Flujo> f_;
  std::shared_ptr<const RedGeneral> red_;
  std::shared_ptr<const Tematico> tema_;
  QVector<CuencaMapa> cu_;
  QVector<CapaPropia> capas_;
  QString activa_;
  QSet<QString> ver_{"sombra", "altitud", "limites", "cauce", "red", "rotulos", "atenua"};
  Teselas* te_;
  Modo modo_ = Mover;
  Encuadre v_, vf_;  // la vista y la del último fondo
  QImage fondo_;
  bool curso_ = false, sucio_ = false;
  std::atomic<bool> paro_{false};
  QThreadPool hilo_;
  QTimer agua_, espera_;
  double fase_ = 0, frente_ = -1, opaco_ = .85;
  QPoint ini_, ant_;
  bool arrastra_ = false, ajustada_ = false;
  QString fija_;  // mientras no se mueva, el mapa sigue encuadrando esto al cambiar de tamaño
  int iman_ = -1;  // celda a la que se pegaría la salida
  QVector<QPointF> l_;
  QPointF raton_, marca_{NaN, NaN};
  QString espera_t_;
  double espera_a_ = 0;
  void pide();
  void lanza();
  void pide_teselas();
  void limita();
  double dpr() const { return devicePixelRatioF(); }
  QPointF a_px(double x, double y, const Encuadre& v) const;
  QPointF a_mapa(QPointF logico) const;
  int busca_cauce(QPointF logico) const;
  const CuencaMapa* la_activa() const;
  void dibuja_espera(QPainter& p) const;
};
void dibuja_leyenda(QPainter& p, QRectF r, const Tematico& t, const QColor& tinta, bool areas = false);
QSizeF tam_leyenda(const Tematico& t, const QFontMetricsF& f, bool areas = false);
void dibuja_norte(QPainter& p, QPointF c, double r, const QColor& tinta);
void dibuja_escala(QPainter& p, QPointF abajo_izq, double metros_por_px, double ancho, const QColor& tinta);
}  // namespace ys
