// YakuSheds · Rutinas numéricas compartidas. Ninguna sabe de hidrología.
#pragma once
#include <algorithm>
#include <functional>
#include <numeric>
#include <random>
#include "tipos.h"
namespace ys {
constexpr double PI = 3.14159265358979323846, EULER = 0.57721566490153286061;

inline double suma(const Vec& x) { return std::accumulate(x.begin(), x.end(), 0.0); }
inline double media(const Vec& x) { return suma(x) / x.size(); }
double desviacion(const Vec& x, int ddof = 1);
double cuantil(Vec x, double p);                           // interpolación lineal (tipo 7)
double interpola(double x, const Vec& xs, const Vec& ys);  // xs creciente; fuera del intervalo da el extremo
double trapecio(const Vec& y, const Vec& x);
double raiz(const std::function<double(double)>& f, double a, double b, double tol = 1e-13);  // Brent
double minimo1d(const std::function<double(double)>& f, double a, double b, double tol = 1e-11);
Vec simplex(const std::function<double(const Vec&)>& f, Vec x0, Vec paso, int maxit = 6000,
            double tol = 1e-12);  // Nelder y Mead
struct Recta {
  double a, b, r2, se_b;
};  // y = a + b·x
Recta recta(const Vec& x, const Vec& y);
Vec minimos_cuadrados(const std::vector<Vec>& X, const Vec& y);  // por ecuaciones normales con pivote

// Distribuciones de referencia (Boost.Math por debajo).
double normal_cdf(double z);
double normal_q(double p);
double t_cdf(double t, double gl);
double t_q(double p, double gl);
double f_q(double p, double g1, double g2);
double chi2_q(double p, double gl);
double chi2_sf(double x, double gl);
double gamma_cdf(double x, double a, double b);
double gamma_q(double p, double a, double b);  // forma a, escala b
double digamma(double x);
double beta_inc(double a, double b, double x);
double expint_e1(double x);

// Azar reproducible: el mismo número en Windows y en Linux para la misma semilla.
class Azar {
 public:
  explicit Azar(std::uint64_t s) : g_(s) {}
  double u() { return (double)(g_() >> 11) * 0x1.0p-53 + 0x1.0p-54; }  // (0, 1)
  double n() { return normal_q(u()); }
  int entero(int n) { return std::min(n - 1, (int)(u() * n)); }

 private:
  std::mt19937_64 g_;
};
}  // namespace ys
