// YakuSheds · Escribe una ecuación en su forma matemática: fracciones, potencias, subíndices y raíces.
// Recibe el mismo texto que da el motor, por ejemplo «tc = 0.3·(L/S^0.25)^0.76». Si no lo entiende, lo deja como texto.
#pragma once
#include <QColor>
#include <QImage>
#include <QPainter>
#include <QWidget>
namespace ys {
// Dibuja la ecuación desde (x, y), arriba a la izquierda, sin pasar de `ancho`. Devuelve el tamaño que ocupa.
QSizeF pinta_formula(QPainter* p, const QString& texto, QPointF en, double ancho, double cuerpo, const QColor& tinta);
class Formula : public QWidget {
 public:
  Formula(const QString& texto, double cuerpo = 17, QWidget* p = nullptr);
  QSize sizeHint() const override;
  int heightForWidth(int w) const override;
  bool hasHeightForWidth() const override { return true; }

 protected:
  void paintEvent(QPaintEvent*) override;

 private:
  QString t_;
  double c_;
};
QImage imagen_formula(const QString& texto, double cuerpo, double escala, const QColor& tinta = Qt::black, double ancho = 520);
}  // namespace ys
