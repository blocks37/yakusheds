// YakuSheds · Distribuciones para análisis de frecuencia.
#pragma once
#include "../core/numerico.h"
namespace ys {
Vec momentos_L(Vec x);           // λ1, λ2, λ3, λ4 sin sesgo (Hosking, 1990)
double asimetria(const Vec& x);  // con corrección de muestra
// Una distribución: ajustar, probabilidad acumulada, densidad (en logaritmo) y cuantil.
struct Distribucion {
  std::string id, nombre;
  std::vector<std::string> parametros, metodos;
  bool positiva;
  std::function<Vec(const std::string& metodo, const Vec& x)> ajusta;
  std::function<double(double, const Vec&)> cdf, logpdf, cuantil;
};
const std::vector<Distribucion>& distribuciones();
const Distribucion& distribucion(const std::string& id);
// Las que usan también el análisis sobre umbral y el regional
Vec gpa_L(double l1, double l2, double t3);
Vec glo_L(double l1, double l2, double t3);
Vec gev_de_L(double l1, double l2, double t3);
double gpa_cdf(double x, const Vec& p);
double gpa_cu(double q, const Vec& p);
double gpa_lp(double x, const Vec& p);
double glo_cu(double q, const Vec& p);
double gev_cuantil(double q, const Vec& p);
double gev_log(double x, const Vec& p);
double ks_estadistico(const Distribucion&, const Vec& par, Vec x);
double ad_estadistico(const Distribucion&, const Vec& par, Vec x);
// Chi cuadrado con clases de igual probabilidad; devuelve {estadístico, grados de libertad, clases}
Vec chi_estadistico(const Distribucion&, const Vec& par, const Vec& x);
double log_verosimilitud(const Distribucion&, const Vec& par, const Vec& x);
}  // namespace ys
