// YakuSheds · Revisiones y cuentas pequeñas que repiten muchos métodos.
#pragma once
#include "numerico.h"
#include "registro.h"
namespace ys {
// Filas de una tabla sin celdas vacías en las columnas dadas (todas si no se dice)
inline std::vector<Vec> filas(const Datos& d, const std::string& k, size_t minimo, std::vector<int> cols = {}) {
  auto t = d.tabla(k);
  for (size_t i = 0; i < t.size(); i++)
    for (size_t c = 0; c < t[i].size(); c++)
      if ((cols.empty() || std::find(cols.begin(), cols.end(), (int)c) != cols.end()) && std::isnan(t[i][c]))
        throw Error("falta_dato", "La fila " + std::to_string(i + 1) + " tiene una celda vacía.", k);
  if (t.size() < minimo) throw Error("pocos_datos", "Hacen falta al menos " + std::to_string(minimo) + " filas.", k);
  return t;
}
inline Vec sin_nan(const Vec& v) {
  Vec o;
  for (double x : v)
    if (!std::isnan(x)) o.push_back(x);
  return o;
}
inline Vec llena(const Datos& d, const std::string& k, size_t minimo) {  // una lista sin huecos
  Vec v = d.lista(k);
  for (size_t i = 0; i < v.size(); i++)
    if (std::isnan(v[i])) throw Error("falta_dato", "El dato " + std::to_string(i + 1) + " está vacío.", k);
  if (v.size() < minimo) throw Error("pocos_datos", "Hacen falta al menos " + std::to_string(minimo) + " datos.", k);
  return v;
}
inline double correlacion(const Vec& a, const Vec& b) {
  const double ma = media(a), mb = media(b);
  double n = 0, x = 0, y = 0;
  for (size_t i = 0; i < a.size(); i++) n += (a[i] - ma) * (b[i] - mb), x += (a[i] - ma) * (a[i] - ma), y += (b[i] - mb) * (b[i] - mb);
  return n / std::sqrt(x * y);
}
inline Vec rangos(const Vec& v) {  // con promedio en los empates
  std::vector<size_t> o(v.size());
  std::iota(o.begin(), o.end(), 0);
  std::sort(o.begin(), o.end(), [&](size_t a, size_t b) { return v[a] < v[b]; });
  Vec r(v.size());
  for (size_t i = 0; i < o.size();) {
    size_t j = i;
    while (j + 1 < o.size() && v[o[j + 1]] == v[o[i]]) j++;
    for (size_t k = i; k <= j; k++) r[o[k]] = (i + j) / 2.0 + 1;
    i = j + 1;
  }
  return r;
}
struct Bondad {
  double nse, kge, r, pbias, rmse;
};
inline Bondad bondad(const Vec& o, const Vec& s) {  // observado y simulado, sin huecos
  const double mo = media(o), ms = media(s);
  double e = 0, v = 0, w = 0;
  for (size_t i = 0; i < o.size(); i++) e += (o[i] - s[i]) * (o[i] - s[i]), v += (o[i] - mo) * (o[i] - mo), w += (s[i] - ms) * (s[i] - ms);
  const double r = correlacion(o, s), a = std::sqrt(w / v), b = ms / mo;
  return {1 - e / v, 1 - std::sqrt((r - 1) * (r - 1) + (a - 1) * (a - 1) + (b - 1) * (b - 1)), r, 100 * (mo - ms) / mo, std::sqrt(e / o.size())};
}
static const char* const MES3[] = {"Ene", "Feb", "Mar", "Abr", "May", "Jun", "Jul", "Ago", "Set", "Oct", "Nov", "Dic"};
static const Fuente F_CHOW{"Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.", ""};
static const Fuente F_VILLON{"Villón, M. (2002). Hidrología. Instituto Tecnológico de Costa Rica.", ""};
static const Fuente F_MTC{"MTC (2011). Manual de Hidrología, Hidráulica y Drenaje. Ministerio de Transportes y Comunicaciones, Lima.", ""};
static const Fuente F_WMO{"WMO (2010). Manual on Stream Gauging. WMO-No. 1044. Geneva.", ""};
}  // namespace ys
