// YakuSheds · Mapas y medidas que salen solos de una cuenca delimitada.
#pragma once
#include "terreno.h"
namespace ys {
struct Producto {
  std::string id, nombre, unidad, rampa = "azul";  // altitud, pendiente, rosa, azul, calor, verde, divergente o clases
  std::vector<float> v;                            // una por celda del recorte; NaN fuera de la cuenca
  double v0 = 0, v1 = 1;
  bool logaritmica = false;
  std::vector<std::pair<std::string, std::uint32_t>> clases;  // nombre y color 0xRRGGBB
  std::vector<Vec> tabla;                                     // clase, área en km², y lo que diga `columnas`
  std::vector<Columna> columnas;
  struct Cifra {
    std::string nombre, unidad;
    double v;
  };
  std::vector<Cifra> resumen;  // media o total de la cuenca
  std::vector<int> salidas;    // de las subcuencas: la celda donde termina cada una
};
struct ClaseProducto {
  std::string id, nombre, grupo, que;
};
const std::vector<ClaseProducto>& productos();  // los que se pueden pedir
// `par` lleva lo que cada mapa necesita: tc, area_minima, nivel, r, k, c, p, largo_max…
Producto producto(const Cuenca& c, const std::string& id, const json& par = json::object(), const Contexto& ctx = {});
// Una subcuenca del mapa «subcuencas» como cuenca propia, sin lo que le llega de aguas arriba
Cuenca parte(const Cuenca& c, const Producto& subcuencas, int cual, const Contexto& ctx = {});
// Resumen completo de la forma, el relieve y la red, con sus tablas y gráficos.
json morfologia(const Cuenca& c, const json& par = json::object(), const Contexto& ctx = {});
// Lee cualquier ráster sobre la malla de la cuenca. `vecino` para clases, bilineal para cantidades.
std::vector<float> raster_sobre(const Malla& m, const std::string& ruta, int banda = 1, bool vecino = false);
// Interpola estaciones {x, y, valor, altitud} sobre la cuenca.
// metodo: idw, kriging, spline, altitud (gradiente con residuos por distancia inversa)
struct Interpolado {
  Producto mapa;
  json detalle;  // variograma, gradiente y error dejando una fuera
};
Interpolado interpola_estaciones(const Cuenca& c, const std::vector<Vec>& est, const std::string& metodo,
                                 const json& par = json::object(), const Contexto& ctx = {});
}  // namespace ys
