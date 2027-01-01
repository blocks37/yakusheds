// YakuSheds · Lámina de mapa lista para imprimir: marco con coordenadas, ubicación, leyenda, escala, norte, medidas y cajetín.
#pragma once
#include <QDate>
#include <QPageSize>
#include <QString>
#include "mapa.h"
namespace ys {
struct Zona {
  QString nombre;
  QVector<QPolygonF> anillos;  // longitud y latitud
  int clase = 0;               // 0 otra, 1 la que contiene la cuenca, 2 país vecino
};
struct Inserto {  // un mapa pequeño de ubicación
  QString titulo;
  QRectF caja;  // longitud y latitud: izquierda, abajo, ancho, alto
  QVector<Zona> zonas;
  bool nombres = false;
};
struct Cajetin {
  QString empresa, proyecto, cliente, elaboro, reviso, responsable, cip, fecha, fuente, nota;
  QImage logo;
};
struct Lamina {
  QString titulo, cuenca, lugar, numero;
  Cajetin c;
  QSizeF papel{420, 297};  // mm, ya con su orientación
  bool rejilla = true;
  QVector<Inserto> insertos;
  QVector<QPolygonF> contorno;             // la cuenca en longitud y latitud, para los insertos
  QVector<QPair<QString, QString>> datos;  // medidas de la cuenca
};
// Dibuja la lámina en un rectángulo; `dpi` dice cuántos puntos tiene una pulgada en ese dibujo.
void dibuja_lamina(QPainter& p, const QRectF& r, const Lamina& l, const Mapa& mapa, std::shared_ptr<const Tematico> tema,
                   double dpi);
}  // namespace ys
