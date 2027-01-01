// YakuSheds · Funciones hidrológicas que usan varios métodos.
#pragma once
#include "../core/numerico.h"
namespace ys {
double retencion_nc(double nc);                              // S en mm
double lamina_nc(double P, double nc, double lambda);        // escorrentía en mm
double nc_humedad(double nc, const std::string& condicion);  // "seca", "media", "humeda"
struct Tc {
  std::string id, nombre;
  double h;
  bool vale;
  std::string intervalo;
};
Vec hu_scs(double A, double D, double tc);  // m³/s por mm, cada D horas; volumen exacto de 1 mm
Vec convolucion(const Vec& u, const Vec& p);
}  // namespace ys
