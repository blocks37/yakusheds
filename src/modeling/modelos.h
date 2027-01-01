// YakuSheds · Modelos lluvia-caudal. Todos reciben mm/día y devuelven mm/día.
#pragma once
#include "../core/numerico.h"
#include "../core/registro.h"
namespace ys {
// X = {X1, X2, X3, X4}. cambio: agua que entra (+) o sale (−) por el intercambio en toda la serie, en mm
Vec gr4j(const Vec& P, const Vec& E, const Vec& X, double* cambio = nullptr);
struct Topo {
  Vec idx, area;  // índice topográfico ln(a/tan β) y parte del área, que suma 1
};
struct Par {
  std::string id, nombre, unidad;
  double ejemplo, lo, hi;
  bool log = false;  // se busca en logaritmos
};
struct Modelo {
  std::string id, nombre, proposito, ecuacion;
  std::vector<Par> par;
  std::function<Vec(const Vec& P, const Vec& E, const Vec& x, const Topo& t)> f;
  std::vector<std::string> supuestos, limites;
  std::vector<Fuente> fuentes;
  bool topo = false;
};
const std::vector<Modelo>& modelos();
const Modelo& modelo(const std::string& id);
}  // namespace ys
