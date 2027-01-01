// YakuSheds · Terreno, red de drenaje y cuenca.
#pragma once
#include <cstdint>
#include <cstring>
#include <memory>
#include "../core/numerico.h"
namespace ys {
// Las celdas del mar son NaN, como las que no tienen dato, pero con una marca para pintarlas de agua.
inline float celda_mar() {
  const std::uint32_t b = 0x7fc0a5a5u;
  float f;
  std::memcpy(&f, &b, 4);
  return f;
}
inline bool es_mar(float v) {
  std::uint32_t b;
  std::memcpy(&b, &v, 4);
  return b == 0x7fc0a5a5u;
}
struct Malla {
  int nx = 0, ny = 0;
  double x0 = 0, y0 = 0, celda = 0;  // esquina superior izquierda y tamaño de celda en metros
  std::vector<float> z;              // NaN = sin dato
  std::string wkt, crs;
  int epsg = 0;
  bool reproyectada = false;
  double zmin = 0, zmax = 0;  // de las celdas con dato
  std::int64_t mar = 0;       // celdas de mar
  std::string origen;
  int i(int c, int f) const { return f * nx + c; }
  double x(int k) const { return x0 + (k % nx + .5) * celda; }
  double y(int k) const { return y0 - (k / nx + .5) * celda; }
  int celda_en(double px, double py) const {
    int c = (int)std::floor((px - x0) / celda), f = (int)std::floor((y0 - py) / celda);
    return c < 0 || f < 0 || c >= nx || f >= ny ? -1 : i(c, f);
  }
};
struct Flujo {
  std::vector<std::int8_t> dir;     // 0 a 7 desde el este y hacia el sur; -1 si no sale a otra celda
  std::vector<std::uint32_t> acum;  // celdas que drenan por cada una, contándola
  int hundidas = 0;
};
struct Salida {
  int celda;
  double area_km2, distancia_m;
};  // una propuesta de punto de salida
struct Tramo {
  int orden;
  std::vector<int> celdas;
  double area_km2;
};  // de arriba hacia abajo
// Todo lo de una cuenca vive en su recorte del terreno: así el tamaño del terreno original no la hace más lenta.
// Altura sin hoyos. Solo guarda las celdas que subieron; las demás son las del terreno
class Relleno {
  std::shared_ptr<const Malla> m_;
  std::vector<bool> sube_;
  std::vector<std::pair<int, float>> v_;  // en orden de celda

 public:
  Relleno() = default;
  Relleno(std::shared_ptr<const Malla> m, const std::vector<float>& z);
  float operator[](int i) const;
};
struct Cuenca {
  std::shared_ptr<Malla> m;       // recorte con margen; conserva las alturas de fuera de la cuenca
  std::vector<std::uint8_t> dentro;
  std::vector<std::int8_t> dir;   // -1 fuera de la cuenca y en la salida
  std::vector<std::uint32_t> acum;
  Relleno relleno;                // altura sin hoyos; igual al terreno fuera de la cuenca
  std::vector<int> orden;         // celdas de la cuenca, de la salida hacia arriba
  std::vector<std::uint8_t> strahler;  // 0 donde no hay río
  int salida = -1;
  double x = 0, y = 0, umbral = 1;
  std::vector<std::vector<std::pair<double, double>>> contorno;  // anillos en coordenadas del terreno
  std::vector<Tramo> red;
  std::vector<int> cauce;  // cauce principal, de la salida hacia arriba
  double area = 0, perimetro_celdas = 0, perimetro_suave = 0, zmin = 0, zmax = 0, zmed = 0, zmediana = 0, pendiente = 0,
         cauce_km = 0, desnivel = 0, dd = 0, centroide_x = 0, centroide_y = 0, lc_km = 0;
  int grado = 0;  // orden de Strahler en la salida
  bool toca_borde = false;
  std::vector<Vec> hipsometrica, perfil, ordenes;  // {% por encima, z}; {m desde la salida, z}; {orden, número, km}
};

// Lee un terreno. Si está en grados lo pasa a la zona UTM de su centro (WGS 84), bilineal. Con `epsg`, a ese sistema en metros.
Malla lee_terreno(const std::string& ruta, double celda = 0, const Contexto& ctx = {}, int epsg = 0);
// Pasa puntos de un sistema a otro. Cada sistema es un WKT o un código como "EPSG:32718".
void cambia_sistema(const std::string& de, const std::string& a, std::vector<std::pair<double, double>>& p);
void aparta_mar(Malla& m);                                      // marca como mar los llanos de altura cero que llegan al borde
Flujo calcula_flujo(const Malla& m, const Contexto& ctx = {});  // relleno por prioridad y D8
std::vector<float> rellena_hoyos(const Malla& m, const Contexto& ctx = {});
std::vector<float> largos(const Cuenca& c);  // metros por el cauce hasta la salida, celda por celda; -1 fuera
std::vector<Salida> propone_salidas(const Malla& m, const Flujo& f, double x, double y, double radio_m);
// `cortes`: celdas de las que no se sube. Con ellas sale una intercuenca, sin lo que llega de aguas arriba
Cuenca delimita(const Malla& m, const Flujo& f, int salida, double umbral_km2, const Contexto& ctx = {}, const std::vector<int>& cortes = {});
void traza_red(Cuenca& c, double umbral_km2);                             // rehace la red con otra área mínima
bool pendiente_en(const Malla& m, int i, double& gx, double& gy);         // Horn (1981); falso en el borde
json cuenca_json(const Cuenca& c);
// Escribe contorno, red y salida. El formato sale de la extensión: .gpkg, .geojson, .shp, .kml
void exporta_cuenca(const Cuenca& c, const json& atributos, const std::string& ruta);
void exporta_malla(const Malla& m, const std::vector<float>& v, const std::string& ruta);
// Capa propia en SHP, GeoPackage, GeoJSON o KML, ya en el sistema del terreno
struct CapaLeida {
  using Linea = std::vector<std::pair<double, double>>;
  std::vector<Linea> lineas, poligonos;
  Linea puntos;
  std::vector<std::string> rotulos;  // de los puntos
};
CapaLeida lee_capa(const Malla& m, const std::string& ruta);
void a_terreno(const Malla& m, double& x, double& y);  // de longitud y latitud WGS 84 al sistema del terreno
// Pasa puntos del sistema de un terreno a otro por su código EPSG. Un objeto por hilo.
class Proyector {
 public:
  Proyector(const std::string& wkt, int epsg, bool inverso = false);
  ~Proyector();
  void pasa(std::vector<double>& x, std::vector<double>& y) const;

 private:
  void* t_ = nullptr;
};
std::string version_gdal();
void datos_gdal(const std::string& carpeta);  // dónde están proj.db y los datos de GDAL
}  // namespace ys
