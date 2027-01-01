#include "numerico.h"
#include <boost/math/distributions/chi_squared.hpp>
#include <boost/math/distributions/fisher_f.hpp>
#include <boost/math/distributions/gamma.hpp>
#include <boost/math/distributions/normal.hpp>
#include <boost/math/distributions/students_t.hpp>
#include <boost/math/special_functions/beta.hpp>
#include <boost/math/special_functions/digamma.hpp>
#include <boost/math/special_functions/expint.hpp>
namespace bm = boost::math;
namespace ys {
double desviacion(const Vec& x, int ddof) {
  double m = media(x), s = 0;
  for (double v : x) s += (v - m) * (v - m);
  return std::sqrt(s / (x.size() - ddof));
}
double cuantil(Vec x, double p) {
  std::sort(x.begin(), x.end());
  double h = p * (x.size() - 1);
  size_t i = (size_t)h;
  return i + 1 < x.size() ? x[i] + (h - i) * (x[i + 1] - x[i]) : x.back();
}
double interpola(double x, const Vec& xs, const Vec& y) {
  if (x <= xs.front()) return y.front();
  if (x >= xs.back()) return y.back();
  size_t i = std::upper_bound(xs.begin(), xs.end(), x) - xs.begin();
  return y[i - 1] + (y[i] - y[i - 1]) * (x - xs[i - 1]) / (xs[i] - xs[i - 1]);
}
double trapecio(const Vec& y, const Vec& x) {
  double s = 0;
  for (size_t i = 1; i < x.size(); i++) s += (y[i] + y[i - 1]) / 2 * (x[i] - x[i - 1]);
  return s;
}

double raiz(const std::function<double(double)>& f, double a, double b, double tol) {
  double fa = f(a), fb = f(b);
  if (fa == 0) return a;
  if (fb == 0) return b;
  if (!(fa * fb < 0)) throw Error("sin_solucion", "No hay solución dentro del intervalo buscado.");
  double c = a, fc = fa, d = b - a, e = d;
  for (int i = 0; i < 300; i++) {
    if (fb * fc > 0) {
      c = a;
      fc = fa;
      d = e = b - a;
    }
    if (std::fabs(fc) < std::fabs(fb)) {
      a = b;
      b = c;
      c = a;
      fa = fb;
      fb = fc;
      fc = fa;
    }
    double t = 2 * 2.2e-16 * std::fabs(b) + tol / 2, m = (c - b) / 2;
    if (std::fabs(m) <= t || fb == 0) return b;
    if (std::fabs(e) >= t && std::fabs(fa) > std::fabs(fb)) {
      double s = fb / fa, p, q;
      if (a == c) {
        p = 2 * m * s;
        q = 1 - s;
      } else {
        double r = fb / fc;
        q = fa / fc;
        p = s * (2 * m * q * (q - r) - (b - a) * (r - 1));
        q = (q - 1) * (r - 1) * (s - 1);
      }
      if (p > 0)
        q = -q;
      else
        p = -p;
      if (2 * p < std::min(3 * m * q - std::fabs(t * q), std::fabs(e * q))) {
        e = d;
        d = p / q;
      } else {
        d = m;
        e = m;
      }
    } else {
      d = m;
      e = m;
    }
    a = b;
    fa = fb;
    b += std::fabs(d) > t ? d : (m > 0 ? t : -t);
    fb = f(b);
  }
  return b;
}

double minimo1d(const std::function<double(double)>& f, double a, double b, double tol) {
  const double R = (3 - std::sqrt(5.0)) / 2;
  double x = a + R * (b - a), w = x, v = x, fx = f(x), fw = fx, fv = fx, d = 0, e = 0;
  for (int i = 0; i < 500; i++) {
    double m = (a + b) / 2, t1 = tol * std::fabs(x) + 1e-14, t2 = 2 * t1;
    if (std::fabs(x - m) <= t2 - (b - a) / 2) break;
    bool oro = true;
    if (std::fabs(e) > t1) {
      double r = (x - w) * (fx - fv), q = (x - v) * (fx - fw), p = (x - v) * q - (x - w) * r;
      q = 2 * (q - r);
      if (q > 0) p = -p;
      q = std::fabs(q);
      double g = e;
      e = d;
      if (std::fabs(p) < std::fabs(q * g / 2) && p > q * (a - x) && p < q * (b - x)) {
        d = p / q;
        double u = x + d;
        if (u - a < t2 || b - u < t2) d = x < m ? t1 : -t1;
        oro = false;
      }
    }
    if (oro) {
      e = x < m ? b - x : a - x;
      d = R * e;
    }
    double u = x + (std::fabs(d) >= t1 ? d : (d > 0 ? t1 : -t1)), fu = f(u);
    if (fu <= fx) {
      (u < x ? b : a) = x;
      v = w;
      fv = fw;
      w = x;
      fw = fx;
      x = u;
      fx = fu;
    } else {
      (u < x ? a : b) = u;
      if (fu <= fw || w == x) {
        v = w;
        fv = fw;
        w = u;
        fw = fu;
      } else if (fu <= fv || v == x || v == w) {
        v = u;
        fv = fu;
      }
    }
  }
  return x;
}

Vec simplex(const std::function<double(const Vec&)>& f, Vec x0, Vec paso, int maxit, double tol) {
  const size_t n = x0.size();
  std::vector<Vec> P(n + 1, x0);
  Vec F(n + 1);
  for (size_t i = 0; i < n; i++) P[i + 1][i] += paso[i];
  for (size_t i = 0; i <= n; i++) F[i] = f(P[i]);
  for (int it = 0; it < maxit; it++) {
    std::vector<size_t> o(n + 1);
    std::iota(o.begin(), o.end(), 0);
    std::sort(o.begin(), o.end(), [&](size_t a, size_t b) { return F[a] < F[b]; });
    std::vector<Vec> Q;
    Vec G;
    for (size_t i : o) {
      Q.push_back(P[i]);
      G.push_back(F[i]);
    }
    P = Q;
    F = G;
    double dx = 0;
    for (size_t i = 1; i <= n; i++)
      for (size_t j = 0; j < n; j++) dx = std::max(dx, std::fabs(P[i][j] - P[0][j]) / (1 + std::fabs(P[0][j])));
    if (std::fabs(F[n] - F[0]) <= tol * (std::fabs(F[0]) + tol) && dx < 1e-9) break;
    Vec c(n, 0);
    for (size_t i = 0; i < n; i++)
      for (size_t j = 0; j < n; j++) c[j] += P[i][j] / n;
    auto en = [&](double t) {
      Vec y(n);
      for (size_t j = 0; j < n; j++) y[j] = c[j] + t * (P[n][j] - c[j]);
      return y;
    };
    Vec r = en(-1);
    double fr = f(r);
    if (fr < F[0]) {
      Vec e = en(-2);
      double fe = f(e);
      if (fe < fr) {
        P[n] = e;
        F[n] = fe;
      } else {
        P[n] = r;
        F[n] = fr;
      }
    } else if (fr < F[n - 1]) {
      P[n] = r;
      F[n] = fr;
    } else {
      Vec k = en(fr < F[n] ? -0.5 : 0.5);
      double fk = f(k);
      if (fk < std::min(fr, F[n])) {
        P[n] = k;
        F[n] = fk;
      } else
        for (size_t i = 1; i <= n; i++) {
          for (size_t j = 0; j < n; j++) P[i][j] = P[0][j] + (P[i][j] - P[0][j]) / 2;
          F[i] = f(P[i]);
        }
    }
  }
  return P[std::min_element(F.begin(), F.end()) - F.begin()];
}

Recta recta(const Vec& x, const Vec& y) {
  double mx = media(x), my = media(y), sxx = 0, sxy = 0, syy = 0;
  for (size_t i = 0; i < x.size(); i++) {
    sxx += (x[i] - mx) * (x[i] - mx);
    sxy += (x[i] - mx) * (y[i] - my);
    syy += (y[i] - my) * (y[i] - my);
  }
  if (sxx == 0) throw Error("dato", "Todos los valores de x son iguales: no se puede ajustar una recta.");
  Recta r;
  r.b = sxy / sxx;
  r.a = my - r.b * mx;
  r.r2 = syy > 0 ? sxy * sxy / sxx / syy : NaN;
  double s2 = std::max(0.0, syy - r.b * sxy) / ((double)x.size() - 2);
  r.se_b = std::sqrt(s2 / sxx);
  return r;
}
Vec minimos_cuadrados(const std::vector<Vec>& X, const Vec& y) {
  const size_t p = X[0].size();
  std::vector<Vec> A(p, Vec(p + 1, 0));
  for (size_t i = 0; i < X.size(); i++)
    for (size_t a = 0; a < p; a++) {
      for (size_t b = 0; b < p; b++) A[a][b] += X[i][a] * X[i][b];
      A[a][p] += X[i][a] * y[i];
    }
  for (size_t c = 0; c < p; c++) {
    size_t m = c;
    for (size_t r = c + 1; r < p; r++)
      if (std::fabs(A[r][c]) > std::fabs(A[m][c])) m = r;
    if (std::fabs(A[m][c]) < 1e-14)
      throw Error("dato", "Los datos no alcanzan para ajustar la ecuación: hay variables que no cambian.");
    std::swap(A[c], A[m]);
    for (size_t r = 0; r < p; r++)
      if (r != c) {
        double k = A[r][c] / A[c][c];
        for (size_t q = c; q <= p; q++) A[r][q] -= k * A[c][q];
      }
  }
  Vec s(p);
  for (size_t c = 0; c < p; c++) s[c] = A[c][p] / A[c][c];
  return s;
}

double normal_cdf(double z) { return bm::cdf(bm::normal(), z); }
double normal_q(double p) { return bm::quantile(bm::normal(), p); }
double t_cdf(double t, double g) { return bm::cdf(bm::students_t(g), t); }
double t_q(double p, double g) { return bm::quantile(bm::students_t(g), p); }
double f_q(double p, double a, double b) { return bm::quantile(bm::fisher_f(a, b), p); }
double chi2_q(double p, double g) { return bm::quantile(bm::chi_squared(g), p); }
double chi2_sf(double x, double g) { return bm::cdf(bm::complement(bm::chi_squared(g), x)); }
double gamma_cdf(double x, double a, double b) { return x <= 0 ? 0 : bm::gamma_p(a, x / b); }
double gamma_q(double p, double a, double b) { return b * bm::gamma_p_inv(a, p); }
double digamma(double x) { return bm::digamma(x); }
double beta_inc(double a, double b, double x) { return bm::ibeta(a, b, x); }
double expint_e1(double x) { return bm::expint(1, x); }
}  // namespace ys
