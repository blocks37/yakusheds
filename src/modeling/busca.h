// YakuSheds · Búsqueda del mejor valor, sensibilidad y muestreo. No saben de hidrología.
#pragma once
#include "../core/numerico.h"
namespace ys {
using Fun = std::function<double(const Vec&)>;
struct Busqueda {
  Vec x;
  double v = -INF;
  int n = 0;                                    // evaluaciones hechas
  std::vector<std::pair<int, double>> avance;  // evaluaciones y mejor valor hallado
};
// Busca el máximo de f en la caja [lo, hi]. algoritmo: "de" (evolución diferencial), "sce" (SCE-UA), "ga" (genético), "pso" (enjambre).
Busqueda busca(const std::string& algoritmo, const Fun& f, const Vec& lo, const Vec& hi, int evaluaciones, const Contexto& ctx);
// Varios objetivos a la vez, todos por maximizar: NSGA-II. Devuelve el frente de soluciones no dominadas.
struct Solucion {
  Vec x, f;
};
std::vector<Solucion> nsga2(const std::function<Vec(const Vec&)>& f, const Vec& lo, const Vec& hi, int poblacion, int generaciones, const Contexto& ctx);
// Sensibilidad de f en el cubo unidad
struct Morris {
  Vec mu, mu_abs, sigma;
};
Morris morris(const Fun& f, int k, int trayectorias, const Contexto& ctx);
struct Sobol {
  Vec s1, st, s1_err, st_err;  // índices y error de muestreo (bootstrap)
  double media = NaN, varianza = NaN;
};
Sobol sobol(const Fun& f, int k, int n, const Contexto& ctx);
std::vector<Vec> hipercubo(int n, int k, Azar& g);  // hipercubo latino
}  // namespace ys
