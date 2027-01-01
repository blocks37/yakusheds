// YakuSheds · Gráfico de un resultado. Dibuja lo que dice la especificación «graficos» del motor; no calcula nada.
#pragma once
#include <QTimer>
#include <QWidget>
#include "../core/tipos.h"
namespace ys {
class Grafica : public QWidget {
  Q_OBJECT
 public:
  explicit Grafica(QWidget* p = nullptr);
  void pon(const json& grafico, const json& tablas, bool anima = true);
  // Una línea vertical con su rótulo, por ejemplo el punto que se señala en el mapa
  void marca_x(double x);
  void dibuja(QPainter& p, const QRectF& r, bool impresion = false) const;  // pantalla, imagen e informe
  QImage imagen(QSize t, double escala = 2, bool titulo = true) const;
  QString titulo() const { return titulo_; }
  void sin_titulo(bool si);  // el título ya está en la tarjeta que la contiene
  void reproduce();  // vuelve a dibujar la figura desde el principio, a la velocidad de los datos
  void copia_imagen();
  void copia_datos();
  void guarda_dialogo();
  bool animable() const { return !rosa_ && escala_ != 3 && x_.size() > 20; }
 signals:
  void senala(double x);  // el valor bajo el ratón; NaN al salir

 protected:
  void paintEvent(QPaintEvent*) override;
  void mousePressEvent(QMouseEvent*) override;
  void mouseMoveEvent(QMouseEvent*) override;
  void mouseReleaseEvent(QMouseEvent*) override;
  void mouseDoubleClickEvent(QMouseEvent*) override;
  void wheelEvent(QWheelEvent*) override;
  void leaveEvent(QEvent*) override;
  void contextMenuEvent(QContextMenuEvent*) override;
  void keyPressEvent(QKeyEvent*) override;
  void focusOutEvent(QFocusEvent*) override;
  QSize sizeHint() const override { return {520, 320}; }
  QSize minimumSizeHint() const override { return {240, 180}; }

 private:
  struct S {
    QString nombre, unidad, tipo;
    std::vector<double> y;
    bool arriba = false, abajo = false, oculta = false, medido = false;
    int color = 0;
  };
  struct Marca {
    double x, y;
    QString t;
  };
  QString titulo_, ejeX_, unidadX_, ejeY_;
  std::vector<Marca> marcas_;
  QStringList caja_;
  bool sin_titulo_ = false, logy_ = false;
  int grados_ = 0;  // series en orden (2, 5, 10 años…): el color va de ámbar a violeta
  int escala_ = 0;  // 0 lineal, 1 logarítmica, 2 Gumbel, 3 clases, 4 fecha
  bool entero_ = false, rosa_ = false, fecha_mes_ = false;
  std::vector<double> x_;
  QStringList rotulos_;
  std::vector<S> s_;
  int sobre_ = -1;
  double marca_ = NaN, prog_ = 1, z0_ = 0, z1_ = 1;  // z: parte del eje que se ve
  QTimer t_;
  double paso_ = .03;
  double fx(double v) const;
  struct Marco {
    QRectF p, a, b;  // principal, lluvia (arriba) y segunda medida (abajo)
    double x0, x1, y0, y1, l1, c0, c1;
    bool ly = false, dentro = false;  // eje vertical logarítmico; leyenda dentro del marco
  };
  Marco marco(const QRectF& r, const QFontMetricsF& f) const;
  std::vector<int> leyenda() const;
  QString nombre_ley(int i) const;
  void guarda(const QString& f);
  int cerca(double px) const;
  QString texto_x(double v, bool largo = false) const;
  void dibuja_rosa(QPainter& p, const QRectF& r, bool imp) const;
  void dibuja_echadas(QPainter& p, const QRectF& r, bool imp) const;  // barras horizontales, para nombres largos
  bool echadas(const QRectF& r, const QFontMetricsF& f) const;
  mutable Marco ult_{};
  mutable std::vector<std::pair<QRectF, int>> ley_;
  QPointF ini_;
  double iz0_ = 0, iz1_ = 1;
  bool arrastra_ = false;
};
QString numero_es(double v, int cifras = 5);  // número para leer: punto decimal y espacio fino en los miles
}  // namespace ys
