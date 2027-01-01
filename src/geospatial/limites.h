// YakuSheds · Límites políticos: dónde queda una cuenca y los contornos para las láminas.
// Los polígonos vienen de datos/limites/peru.gpkg, en longitud y latitud. Son de referencia: no sirven para demarcar.
#pragma once
#include <array>
#include "terreno.h"
namespace ys {
struct Poligono {
  std::string nombre, provincia, departamento;
  std::vector<std::vector<std::pair<double, double>>> anillos;  // longitud y latitud
  std::array<double, 4> caja{};                                 // oeste, sur, este, norte
};
// capa: "departamentos", "provincias", "distritos" o "paises". Con caja, solo los que la tocan.
std::vector<Poligono> limites(const std::string& gpkg, const std::string& capa, const std::array<double, 4>* caja = nullptr, const std::string& departamento = "");
bool contiene(const Poligono& p, double lon, double lat);
// {"departamento", "provincia", "distrito"}: los de la salida. {"partes": [{"nivel", "nombre", "parte"}]}: qué porción de la
// cuenca cae en cada uno. Fuera del Perú devuelve un objeto vacío.
json lugar_de(const Cuenca& c, const std::string& gpkg);
std::vector<std::vector<std::pair<double, double>>> contorno_lonlat(const Cuenca& c);
// Serie de un ráster con muchas fechas (NetCDF como PISCO, o un GeoTIFF con una banda por fecha): media de la cuenca en cada una.
struct SerieRaster {
  std::vector<int> fechas;  // AAAAMMDD; cero si el archivo no lo dice
  Vec v;
  std::string variable, unidad;
  double cubre = 0;  // parte de la cuenca con dato, de 0 a 1
};
std::vector<std::string> variables_raster(const std::string& ruta);  // nombres de las variables de un NetCDF; vacío si no tiene varias
int bandas_raster(const std::string& ruta);
SerieRaster serie_raster(const Cuenca& c, const std::string& ruta, const std::string& variable = "", const Contexto& ctx = {});
}  // namespace ys
