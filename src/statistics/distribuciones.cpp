#include "distribuciones.h"
namespace ys {
Vec momentos_L(Vec x) {
  std::sort(x.begin(), x.end());
  const double n = x.size();
  if (n < 4) throw Error("pocos_datos", "Hacen falta al menos 4 datos para los momentos L.");
  double b0 = 0, b1 = 0, b2 = 0, b3 = 0;
  for (size_t j = 0; j < x.size(); j++) {
    double i = (double)j;
    b0 += x[j];
    b1 += x[j] * i / (n - 1);
    b2 += x[j] * i * (i - 1) / ((n - 1) * (n - 2));
    b3 += x[j] * i * (i - 1) * (i - 2) / ((n - 1) * (n - 2) * (n - 3));
  }
  b0 /= n;
  b1 /= n;
  b2 /= n;
  b3 /= n;
  return {b0, 2 * b1 - b0, 6 * b2 - 6 * b1 + b0, 20 * b3 - 30 * b2 + 12 * b1 - b0};
}
double asimetria(const Vec& x) {
  const double n = x.size(), m = media(x), s = desviacion(x);
  double k = 0;
  for (double v : x) k += std::pow((v - m) / s, 3);
  return n / ((n - 1) * (n - 2)) * k;
}

static Vec logs(const Vec& x) {
  Vec y;
  for (double v : x) {
    if (v <= 0)
      throw Error("dato",
                  "Esta distribución trabaja con logaritmos y la serie tiene valores iguales o menores que cero.");
    y.push_back(std::log(v));
  }
  return y;
}
static Error sin_metodo(const std::string& m) {
  return Error("metodo_ajuste", "El método de ajuste «" + m + "» no está disponible para esta distribución.");
}

// ---------- Normal: μ, σ
static Vec normal_aj(const std::string& m, const Vec& x) {
  if (m == "momentos") return {media(x), desviacion(x)};
  if (m == "momentos_l") return {media(x), momentos_L(x)[1] * std::sqrt(PI)};
  if (m == "verosimilitud") return {media(x), desviacion(x, 0)};
  throw sin_metodo(m);
}
static double normal_lp(double x, double m, double s) {
  double z = (x - m) / s;
  return -0.5 * z * z - std::log(s) - 0.5 * std::log(2 * PI);
}

// ---------- Gumbel: ξ, α
static Vec gumbel_aj(const std::string& m, const Vec& x) {
  if (m == "momentos") {
    double a = desviacion(x) * std::sqrt(6.0) / PI;
    return {media(x) - EULER * a, a};
  }
  if (m == "momentos_l") {
    Vec l = momentos_L(x);
    double a = l[1] / std::log(2.0);
    return {l[0] - EULER * a, a};
  }
  if (m == "verosimilitud") {
    const double mx = media(x), mn = *std::min_element(x.begin(), x.end());
    auto w = [&](double a) {
      double s = 0, sx = 0;
      for (double v : x) {
        double e = std::exp(-(v - mn) / a);
        s += e;
        sx += v * e;
      }
      return std::make_pair(s, sx);
    };
    double a0 = desviacion(x) * std::sqrt(6.0) / PI, a = raiz(
                                                         [&](double q) {
                                                           auto [s, sx] = w(q);
                                                           return mx - sx / s - q;
                                                         },
                                                         a0 / 20, a0 * 20);
    return {mn - a * std::log(w(a).first / x.size()), a};
  }
  throw sin_metodo(m);
}
static double gumbel_cdf(double x, double u, double a) { return std::exp(-std::exp(-(x - u) / a)); }
static double gumbel_lp(double x, double u, double a) {
  double z = (x - u) / a;
  return -z - std::exp(-z) - std::log(a);
}
static double gumbel_cu(double p, double u, double a) { return u - a * std::log(-std::log(p)); }

// ---------- GEV: ξ, α, k con el signo de Hosking (k < 0: cola pesada)
static double gev_cdf(double x, const Vec& p) {
  double k = p[2], z = (x - p[0]) / p[1];
  if (std::fabs(k) < 1e-9) return std::exp(-std::exp(-z));
  double t = 1 - k * z;
  if (t <= 0) return k > 0 ? 1 : 0;
  return std::exp(-std::pow(t, 1 / k));
}
static double gev_lp(double x, const Vec& p) {
  double k = p[2], z = (x - p[0]) / p[1];
  if (p[1] <= 0) return -INF;
  if (std::fabs(k) < 1e-9) return -z - std::exp(-z) - std::log(p[1]);
  double t = 1 - k * z;
  if (t <= 0) return -INF;
  double y = -std::log(t) / k;
  return -(1 - k) * y - std::exp(-y) - std::log(p[1]);
}
static double gev_cu(double q, const Vec& p) {
  double y = -std::log(-std::log(q));
  return std::fabs(p[2]) < 1e-9 ? p[0] + p[1] * y : p[0] + p[1] / p[2] * (1 - std::exp(-p[2] * y));
}
static Vec gev_L(const Vec& x) {
  Vec l = momentos_L(x);
  double t3 = l[2] / l[1];
  if (std::fabs(t3) >= 1) throw Error("ajuste", "La asimetría de la serie no permite ajustar la GEV.");
  auto f = [&](double k) {
    return (std::fabs(k) < 1e-8 ? 2 * std::log(3.0) / std::log(2.0)
                                : 2 * (1 - std::pow(3, -k)) / (1 - std::pow(2, -k))) -
           3 - t3;
  };
  double k = raiz(f, -0.99, 20);
  if (std::fabs(k) < 1e-9) {
    double a = l[1] / std::log(2.0);
    return {l[0] - EULER * a, a, 0};
  }
  double g = std::tgamma(1 + k), a = l[1] * k / ((1 - std::pow(2, -k)) * g);
  return {l[0] - a * (1 - g) / k, a, k};
}
static Vec gev_aj(const std::string& m, const Vec& x) {
  if (m == "momentos_l") return gev_L(x);
  if (m == "verosimilitud") {
    Vec p0 = gev_L(x);
    double e = p0[1];
    auto nl = [&](const Vec& q) {
      double s = 0;
      Vec p{q[0], std::exp(q[1]), q[2]};
      if (std::fabs(p[2]) > 0.99) return 1e10 * (1 + std::fabs(p[2]));
      for (double v : x) {
        double l = gev_lp(v, p);
        if (!std::isfinite(l)) return 1e10;
        s -= l;
      }
      return s;
    };
    Vec b;
    double fb = INF;
    for (double k0 : {p0[2], 0.0, -0.15}) {
      Vec q = simplex(nl, {p0[0], std::log(e), k0}, {0.1 * e, 0.1, 0.05}, 8000, 1e-14);
      q = simplex(nl, q, {0.02 * e, 0.02, 0.01}, 8000, 1e-15);
      double f = nl(q);
      if (f < fb) {
        fb = f;
        b = q;
      }
    }
    if (fb >= 1e9) throw Error("ajuste", "La máxima verosimilitud no converge con esta serie. Pruebe con momentos L.");
    return {b[0], std::exp(b[1]), b[2]};
  }
  if (m == "momentos") {
    double g = asimetria(x), s = desviacion(x);
    auto sk = [&](double k) {
      double a = std::tgamma(1 + k), b = std::tgamma(1 + 2 * k), c = std::tgamma(1 + 3 * k);
      return (k > 0 ? 1 : -1) * (-c + 3 * a * b - 2 * a * a * a) / std::pow(b - a * a, 1.5) - g;
    };
    double k = std::fabs(g - 1.1395470994) < 1e-7 ? 0 : g > 1.1395470994 ? raiz(sk, -0.3330, -1e-5) : raiz(sk, 1e-5, 3);
    if (k == 0) return gumbel_aj("momentos", x);
    double g1 = std::tgamma(1 + k), a = s * std::fabs(k) / std::sqrt(std::tgamma(1 + 2 * k) - g1 * g1);
    return {media(x) - a * (1 - g1) / k, a, k};
  }
  throw sin_metodo(m);
}

// ---------- Gamma: forma κ, escala θ
static Vec gamma_aj(const std::string& m, const Vec& x) {
  for (double v : x)
    if (v <= 0) throw Error("dato", "La distribución Gamma pide valores mayores que cero.");
  double mx = media(x), a;
  if (m == "momentos") {
    double s = desviacion(x);
    a = mx * mx / (s * s);
  } else if (m == "verosimilitud") {
    double ml = media(logs(x)), s = std::log(mx) - ml;
    a = raiz([&](double q) { return std::log(q) - digamma(q) - s; }, 1e-3, 1e6);
  } else if (m == "momentos_l") {
    Vec l = momentos_L(x);
    double t = l[1] / l[0];
    a = raiz([&](double q) { return std::exp(std::lgamma(q + 0.5) - std::lgamma(q + 1)) / std::sqrt(PI) - t; }, 1e-3,
             1e6);
  } else
    throw sin_metodo(m);
  return {a, mx / a};
}
static double gamma_lp(double x, double a, double b) {
  return x <= 0 ? -INF : (a - 1) * std::log(x) - x / b - std::lgamma(a) - a * std::log(b);
}

// ---------- Pearson III: media μ, desviación σ, asimetría γ
static Vec p3_aj(const std::string& m, const Vec& x) {
  if (m == "momentos") return {media(x), desviacion(x), asimetria(x)};
  if (m == "momentos_l") {
    Vec l = momentos_L(x);
    double t3 = l[2] / l[1];
    if (std::fabs(t3) < 1e-6) return {l[0], l[1] * std::sqrt(PI), 0};
    double a = raiz([&](double q) { return 6 * beta_inc(q, 2 * q, 1.0 / 3) - 3 - std::fabs(t3); }, 1e-3, 1e6);
    double s = l[1] * std::sqrt(PI) * std::exp(0.5 * std::log(a) + std::lgamma(a) - std::lgamma(a + 0.5));
    return {l[0], s, std::copysign(2 / std::sqrt(a), t3)};
  }
  throw sin_metodo(m);
}
static double p3_cdf(double x, const Vec& p) {
  double g = p[2];
  if (std::fabs(g) < 1e-5) return normal_cdf((x - p[0]) / p[1]);
  double a = 4 / (g * g), b = p[1] * std::fabs(g) / 2, x0 = p[0] - 2 * p[1] / g;
  return g > 0 ? gamma_cdf(x - x0, a, b) : 1 - gamma_cdf(x0 - x, a, b);
}
static double p3_lp(double x, const Vec& p) {
  double g = p[2];
  if (std::fabs(g) < 1e-5) return normal_lp(x, p[0], p[1]);
  double a = 4 / (g * g), b = p[1] * std::fabs(g) / 2, x0 = p[0] - 2 * p[1] / g;
  return gamma_lp(g > 0 ? x - x0 : x0 - x, a, b);
}
static double p3_cu(double q, const Vec& p) {
  double g = p[2];
  if (std::fabs(g) < 1e-5) return p[0] + p[1] * normal_q(q);
  double a = 4 / (g * g), b = p[1] * std::fabs(g) / 2, x0 = p[0] - 2 * p[1] / g;
  return g > 0 ? x0 + gamma_q(q, a, b) : x0 - gamma_q(1 - q, a, b);
}

// ---------- Weibull de dos parámetros: escala β, forma k
static Vec weibull_aj(const std::string& m, const Vec& x) {
  for (double v : x)
    if (v <= 0) throw Error("dato", "La distribución Weibull pide valores mayores que cero.");
  const double mx = media(x);
  double k;
  if (m == "momentos_l")
    k = -std::log(2.0) / std::log(1 - momentos_L(x)[1] / mx);
  else if (m == "momentos") {
    double cv = desviacion(x) / mx;
    k = raiz([&](double q) { return std::sqrt(std::exp(std::lgamma(1 + 2 / q) - 2 * std::lgamma(1 + 1 / q)) - 1) - cv; }, .1, 500);
  } else if (m == "verosimilitud") {
    const double ml = media(logs(x)), mm = *std::max_element(x.begin(), x.end());
    k = raiz(
        [&](double q) {
          double s = 0, t = 0;
          for (double v : x) {
            double e = std::pow(v / mm, q);
            s += e;
            t += e * std::log(v);
          }
          return t / s - 1 / q - ml;
        },
        1e-2, 500);
    double s = 0;
    for (double v : x) s += std::pow(v / mm, k);
    return {mm * std::pow(s / x.size(), 1 / k), k};
  } else
    throw sin_metodo(m);
  return {mx / std::tgamma(1 + 1 / k), k};
}
// ---------- Exponencial de dos parámetros: posición ξ, escala α
static Vec expo_aj(const std::string& m, const Vec& x) {
  if (m == "momentos") return {media(x) - desviacion(x), desviacion(x)};
  if (m == "momentos_l") {
    Vec l = momentos_L(x);
    return {l[0] - 2 * l[1], 2 * l[1]};
  }
  if (m == "verosimilitud") {
    double a = *std::min_element(x.begin(), x.end());
    return {a, media(x) - a};
  }
  throw sin_metodo(m);
}
// ---------- Pareto generalizada (GPA) y logística generalizada (GLO): ξ, α, k con el signo de Hosking
Vec gpa_L(double l1, double l2, double t3) {
  double k = (1 - 3 * t3) / (1 + t3), a = l2 * (1 + k) * (2 + k);
  return {l1 - l2 * (2 + k), a, k};
}
Vec glo_L(double l1, double l2, double t3) {
  double k = -t3;
  if (std::fabs(k) < 1e-8) return {l1, l2, 0};
  double a = l2 * std::sin(k * PI) / (k * PI);
  return {l1 - a * (1 / k - PI / std::sin(k * PI)), a, k};
}
static double yk(double x, const Vec& p) {  // variable reducida común a GPA y GLO
  double z = (x - p[0]) / p[1], k = p[2];
  if (std::fabs(k) < 1e-9) return z;
  double t = 1 - k * z;
  return t <= 0 ? (k > 0 ? INF : -INF) : -std::log(t) / k;
}
double gpa_cdf(double x, const Vec& p) { return x <= p[0] ? 0 : 1 - std::exp(-yk(x, p)); }
double gpa_cu(double q, const Vec& p) {
  return std::fabs(p[2]) < 1e-9 ? p[0] - p[1] * std::log(1 - q) : p[0] + p[1] / p[2] * (1 - std::pow(1 - q, p[2]));
}
double gpa_lp(double x, const Vec& p) {
  if (x < p[0] || p[1] <= 0) return -INF;
  double y = yk(x, p);
  return std::isfinite(y) ? -(1 - p[2]) * y - std::log(p[1]) : -INF;
}
double glo_cdf(double x, const Vec& p) { return 1 / (1 + std::exp(-yk(x, p))); }
double glo_cu(double q, const Vec& p) {
  double y = std::log(q / (1 - q));
  return std::fabs(p[2]) < 1e-9 ? p[0] + p[1] * y : p[0] + p[1] / p[2] * (1 - std::exp(-p[2] * y));
}
double glo_lp(double x, const Vec& p) {
  double y = yk(x, p);
  if (p[1] <= 0 || !std::isfinite(y)) return -INF;
  return -(1 - p[2]) * y - 2 * std::log1p(std::exp(-y)) - std::log(p[1]);
}
Vec gev_de_L(double l1, double l2, double t3) {
  auto f = [&](double k) { return (std::fabs(k) < 1e-8 ? 2 * std::log(3.0) / std::log(2.0) : 2 * (1 - std::pow(3, -k)) / (1 - std::pow(2, -k))) - 3 - t3; };
  double k = raiz(f, -0.99, 20);
  if (std::fabs(k) < 1e-9) return {l1 - EULER * l2 / std::log(2.0), l2 / std::log(2.0), 0};
  double g = std::tgamma(1 + k), a = l2 * k / ((1 - std::pow(2, -k)) * g);
  return {l1 - a * (1 - g) / k, a, k};
}
double gev_cuantil(double q, const Vec& p) { return gev_cu(q, p); }
double gev_log(double x, const Vec& p) { return gev_lp(x, p); }

const std::vector<Distribucion>& distribuciones() {
  static const std::vector<std::string> TRES{"momentos_l", "momentos", "verosimilitud"}, DOS{"momentos_l", "momentos"};
  static const std::vector<Distribucion> D = {
      {"normal",
       "Normal",
       {"Media μ", "Desviación σ"},
       TRES,
       false,
       normal_aj,
       [](double x, const Vec& p) { return normal_cdf((x - p[0]) / p[1]); },
       [](double x, const Vec& p) { return normal_lp(x, p[0], p[1]); },
       [](double q, const Vec& p) { return p[0] + p[1] * normal_q(q); }},
      {"lognormal",
       "Log-normal",
       {"Media de ln x", "Desviación de ln x"},
       TRES,
       true,
       [](const std::string& m, const Vec& x) { return normal_aj(m, logs(x)); },
       [](double x, const Vec& p) { return x <= 0 ? 0 : normal_cdf((std::log(x) - p[0]) / p[1]); },
       [](double x, const Vec& p) { return x <= 0 ? -INF : normal_lp(std::log(x), p[0], p[1]) - std::log(x); },
       [](double q, const Vec& p) { return std::exp(p[0] + p[1] * normal_q(q)); }},
      {"gumbel",
       "Gumbel",
       {"Posición ξ", "Escala α"},
       TRES,
       false,
       gumbel_aj,
       [](double x, const Vec& p) { return gumbel_cdf(x, p[0], p[1]); },
       [](double x, const Vec& p) { return gumbel_lp(x, p[0], p[1]); },
       [](double q, const Vec& p) { return gumbel_cu(q, p[0], p[1]); }},
      {"log_gumbel",
       "Log-Gumbel",
       {"Posición de ln x", "Escala de ln x"},
       TRES,
       true,
       [](const std::string& m, const Vec& x) { return gumbel_aj(m, logs(x)); },
       [](double x, const Vec& p) { return x <= 0 ? 0 : gumbel_cdf(std::log(x), p[0], p[1]); },
       [](double x, const Vec& p) { return x <= 0 ? -INF : gumbel_lp(std::log(x), p[0], p[1]) - std::log(x); },
       [](double q, const Vec& p) { return std::exp(gumbel_cu(q, p[0], p[1])); }},
      {"gev",
       "General de valores extremos (GEV)",
       {"Posición ξ", "Escala α", "Forma k"},
       TRES,
       false,
       gev_aj,
       gev_cdf,
       gev_lp,
       gev_cu},
      {"gamma",
       "Gamma",
       {"Forma κ", "Escala θ"},
       TRES,
       true,
       gamma_aj,
       [](double x, const Vec& p) { return gamma_cdf(x, p[0], p[1]); },
       [](double x, const Vec& p) { return gamma_lp(x, p[0], p[1]); },
       [](double q, const Vec& p) { return gamma_q(q, p[0], p[1]); }},
      {"pearson3", "Pearson III", {"Media μ", "Desviación σ", "Asimetría γ"}, DOS, false, p3_aj, p3_cdf, p3_lp, p3_cu},
      {"log_pearson3",
       "Log-Pearson III",
       {"Media de log x", "Desviación de log x", "Asimetría de log x"},
       DOS,
       true,
       [](const std::string& m, const Vec& x) {
         Vec y = logs(x);
         for (double& v : y) v /= std::log(10.0);
         return p3_aj(m, y);
       },
       [](double x, const Vec& p) { return x <= 0 ? 0 : p3_cdf(std::log10(x), p); },
       [](double x, const Vec& p) { return x <= 0 ? -INF : p3_lp(std::log10(x), p) - std::log(x * std::log(10.0)); },
       [](double q, const Vec& p) { return std::pow(10, p3_cu(q, p)); }},
      {"weibull",
       "Weibull",
       {"Escala β", "Forma k"},
       TRES,
       true,
       weibull_aj,
       [](double x, const Vec& p) { return x <= 0 ? 0 : -std::expm1(-std::pow(x / p[0], p[1])); },
       [](double x, const Vec& p) {
         return x <= 0 ? -INF : std::log(p[1] / p[0]) + (p[1] - 1) * std::log(x / p[0]) - std::pow(x / p[0], p[1]);
       },
       [](double q, const Vec& p) { return p[0] * std::pow(-std::log1p(-q), 1 / p[1]); }},
      {"exponencial",
       "Exponencial",
       {"Posición ξ", "Escala α"},
       TRES,
       false,
       expo_aj,
       [](double x, const Vec& p) { return x <= p[0] ? 0 : -std::expm1(-(x - p[0]) / p[1]); },
       [](double x, const Vec& p) { return x < p[0] ? -INF : -(x - p[0]) / p[1] - std::log(p[1]); },
       [](double q, const Vec& p) { return p[0] - p[1] * std::log1p(-q); }},
      {"pareto",
       "Pareto generalizada",
       {"Posición ξ", "Escala α", "Forma k"},
       {"momentos_l"},
       false,
       [](const std::string& m, const Vec& x) {
         if (m != "momentos_l") throw sin_metodo(m);
         Vec l = momentos_L(x);
         return gpa_L(l[0], l[1], l[2] / l[1]);
       },
       gpa_cdf,
       gpa_lp,
       gpa_cu},
      {"logistica",
       "Logística generalizada",
       {"Posición ξ", "Escala α", "Forma k"},
       {"momentos_l"},
       false,
       [](const std::string& m, const Vec& x) {
         if (m != "momentos_l") throw sin_metodo(m);
         Vec l = momentos_L(x);
         return glo_L(l[0], l[1], l[2] / l[1]);
       },
       glo_cdf,
       glo_lp,
       glo_cu},
  };
  return D;
}
const Distribucion& distribucion(const std::string& id) {
  for (auto& d : distribuciones())
    if (d.id == id) return d;
  throw Error("dato", "No existe la distribución «" + id + "».");
}

double ks_estadistico(const Distribucion& d, const Vec& p, Vec x) {
  std::sort(x.begin(), x.end());
  double n = x.size(), D = 0;
  for (size_t i = 0; i < x.size(); i++) {
    double F = d.cdf(x[i], p);
    D = std::max({D, (i + 1) / n - F, F - i / n});
  }
  return D;
}
double ad_estadistico(const Distribucion& d, const Vec& p, Vec x) {
  std::sort(x.begin(), x.end());
  const size_t n = x.size();
  double s = 0;
  for (size_t i = 0; i < n; i++) {
    double a = std::clamp(d.cdf(x[i], p), 1e-300, 1 - 1e-16), b = std::clamp(d.cdf(x[n - 1 - i], p), 1e-300, 1 - 1e-16);
    s += (2.0 * i + 1) * (std::log(a) + std::log1p(-b));
  }
  return -(double)n - s / n;
}
Vec chi_estadistico(const Distribucion& d, const Vec& p, const Vec& x) {
  const double n = x.size();
  const int k = std::min((int)(n / 5), std::max((int)p.size() + 2, (int)std::ceil(1 + 3.322 * std::log10(n))));
  if (k < (int)p.size() + 2) return {NaN, NaN, (double)k};
  Vec o(k, 0);
  for (double v : x) o[std::clamp((int)(k * d.cdf(v, p)), 0, k - 1)]++;
  double c = 0;
  for (double q : o) c += (q - n / k) * (q - n / k) / (n / k);
  return {c, (double)k - 1 - p.size(), (double)k};
}
double log_verosimilitud(const Distribucion& d, const Vec& p, const Vec& x) {
  double s = 0;
  for (double v : x) s += d.logpdf(v, p);
  return s;
}
}  // namespace ys
