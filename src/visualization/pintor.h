// YakuSheds · Pinta el fondo del mapa: relieve, altitudes, mapa temático, mapa base y ríos.
// Trabaja sobre lo que se ve, no sobre todo el terreno, y no toca la ventana: puede correr en otro hilo.
#pragma once
#include <QHash>
#include <QImage>
#include <QSet>
#include <atomic>
#include <memory>
#include "../geospatial/terreno.h"
class QPainter;
namespace ys {
// Terreno con copias cada vez más gruesas, para verlo de lejos sin recorrerlo entero.
struct Relieve {
  std::shared_ptr<const Malla> m;
  struct Nivel {
    int nx, ny;
    std::vector<float> z;
  };
  std::vector<Nivel> n;  // el nivel 0 es la propia malla
  double z0 = 0, z1 = 1;  // entre el 1 % y el 99 % de las alturas
  explicit Relieve(std::shared_ptr<const Malla> malla);
};
struct Rio {
  float area;  // km²
  float x0, y0, x1, y1;
  std::vector<std::pair<float, float>> p;  // en celdas del terreno
};
struct RedGeneral {
  std::vector<Rio> r;  // de mayor a menor área
  RedGeneral(const Malla& m, const Flujo& f, double minimo_km2);
};
enum class Rampa { Altitud, Pendiente, Rosa, Azul, Calor, Verde, Divergente, Clases };
// Un mapa temático: un valor por celda de la malla a la que pertenece.
struct Tematico {
  QString id, nombre, unidad;
  std::shared_ptr<const Malla> m;
  std::vector<float> v;  // NaN = no se pinta
  double v0 = 0, v1 = 1;
  Rampa rampa = Rampa::Azul;
  QVector<QPair<QString, QColor>> clases;  // para Rampa::Clases: el valor es el número de clase
  bool logaritmica = false;
  double paso = 0;  // con un paso, los colores van por escalones
  QVector<double> areas;  // km² de cada clase, para la leyenda de las láminas
  QVector<QPair<QPointF, QString>> rotulos;  // número de cada clase y dónde se escribe, en coordenadas del terreno
};
struct CuencaMapa {
  QString id, nombre;
  std::shared_ptr<const Cuenca> c;
  QColor color;
  bool visible = true;
  QPointF letrero{};  // dónde va el nombre, en coordenadas del terreno; lo pone el mapa
};
struct Escena {
  std::shared_ptr<const Relieve> relieve;
  std::shared_ptr<const RedGeneral> red;
  std::shared_ptr<const Tematico> tema;
  std::shared_ptr<const Cuenca> activa;
  bool sombra = true, altitud = true, rios = true, oscuro = false, atenua = true;
  double frente = -1;  // con un mapa temático, solo se pinta hasta este valor (animación)
  double opaco = .85;  // del mapa temático
  double curvas = 0;   // metros entre curvas de nivel; 0 = no se dibujan
  // Mapa base
  int zoom = -1;
  QHash<quint64, QImage> teselas;
  QString wkt;
};
struct Encuadre {
  double k = 1;    // píxeles por celda
  QPointF o;       // celda que cae en la esquina superior izquierda
  QSize t;         // tamaño en píxeles reales
  bool operator==(const Encuadre& e) const { return k == e.k && o == e.o && t == e.t; }
};
QColor color_rampa(Rampa r, double t);  // t de 0 a 1
QImage pinta_fondo(const Escena& e, const Encuadre& v, const std::atomic<bool>* paro = nullptr);
void pinta_rios(QPainter& p, const Escena& e, const Encuadre& v, double dpr);
inline quint64 clave_tesela(int z, int x, int y) { return (quint64)z << 48 | (quint64)x << 24 | (quint64)y; }
}  // namespace ys
