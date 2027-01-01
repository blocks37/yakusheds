// YakuSheds · Colores, iconos y estilo de la ventana.
#pragma once
#include <QColor>
#include <QIcon>
#include <QString>
#include <QVector>
namespace ys {
struct Colores {
  QColor fondo, panel, lienzo, linea, tinta, tinta2, acento, acentoF, sobre, agua, lluvia, aviso, avisoF, error, errorF,
      ok, okF, sup, supF;
  QVector<QColor> series;
};
const Colores& colores();  // los del tema en uso
bool tema_oscuro();
void pon_tema(bool oscuro);  // cambia la paleta y la hoja de estilo de toda la aplicación
QIcon icono(const QString& nombre, const QColor& c = {});
QIcon icono_color(const QString& nombre);  // el mismo dibujo en claro y oscuro, con la paleta del programa; si no hay, el de trazo
bool hay_color(const QString& nombre);
QPixmap marca(const QString& archivo, QSize t, double dpr = 1);  // dibuja un SVG de recursos
struct Insignia {
  QString texto;
  QColor tinta, fondo;
};
Insignia insignia_estado(const QString& estado);
Insignia insignia_origen(const QString& origen);
}  // namespace ys
