// YakuSheds · Relieve en 3D. Se dibuja con el procesador, en varios hilos: no depende de la tarjeta de video.
#pragma once
#include <QImage>
#include <QTimer>
#include <QWidget>
#include <memory>
#include "../geospatial/terreno.h"
namespace ys {
class Vista3D : public QWidget {
  Q_OBJECT
 public:
  explicit Vista3D(QWidget* p = nullptr);
  void pon(std::shared_ptr<const Cuenca> c, const QImage& textura);
  void pon_textura(const QImage& t);  // mismo recorte que la cuenca
  void pon_exageracion(double e);
  double exageracion() const { return ex_; }
  void pon_entorno(bool si);  // enseña también el terreno de alrededor
  void gira(bool si);
  void agua(bool si);
  bool girando() const { return giro_; }
  QImage imagen(QSize t);
  void vista(double giro, double altura);
  bool graba_gif(const QString& ruta, QSize t, int cuadros, const std::function<bool(double)>& avance);
 signals:
  void cambio();

 protected:
  void paintEvent(QPaintEvent*) override;
  void mousePressEvent(QMouseEvent*) override;
  void mouseMoveEvent(QMouseEvent*) override;
  void mouseReleaseEvent(QMouseEvent*) override;
  void wheelEvent(QWheelEvent*) override;
  void keyPressEvent(QKeyEvent*) override;
  void mouseDoubleClickEvent(QMouseEvent*) override;

 private:
  struct Red {  // malla de puntos
    int nx = 0, ny = 0, paso = 1;
    std::vector<float> x, y, z;
    std::vector<std::uint8_t> en;
  };
  struct Gota {
    int via;
    float s, v;
  };
  std::shared_ptr<const Cuenca> c_;
  QImage tex_, cuadro_;
  Red fina_, gruesa_;
  std::vector<std::vector<std::array<float, 3>>> vias_;  // cauces en coordenadas de la escena
  std::vector<Gota> gotas_;
  double a_ = -.5, p_ = .62, d_ = 2.55, ex_ = 1.6, px_ = 0, py_ = .1;
  bool entorno_ = false, giro_ = false, agua_ = false, mueve_ = false;
  QPoint ant_;
  QTimer t_, fino_;
  Red arma(int lado) const;
  void rasteriza(QImage& im, const Red& r, std::vector<float>* prof, bool suave) const;
  std::array<float, 3> proyecta(float x, float y, float z, QSizeF t) const;
  void dibuja_gotas(QPainter& p, const std::vector<float>& prof, QSize t) const;
  double base_ = -.1;
};
}  // namespace ys
