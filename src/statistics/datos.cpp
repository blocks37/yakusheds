// YakuSheds · Histograma, intervalos, regresiones, posiciones de graficación, cópulas, pronóstico mensual y series sintéticas.
#include "../core/apoyo.h"
#include "distribuciones.h"
namespace ys {
namespace {
const std::string M = "Estadística";
double f_sf(double f, double a, double b) { return f <= 0 ? 1 : beta_inc(b / 2, a / 2, b / (b + a * f)); }
std::vector<Columna> doce() {
  std::vector<Columna> c{{"a", "Año", ""}};
  for (int i = 0; i < 12; i++) c.push_back({"m" + std::to_string(i + 1), MES3[i], ""});
  return c;
}
// La tabla de años por meses como una sola serie seguida, de enero del primer año a diciembre del último
struct Meses {
  int a0 = 0;
  Vec v;
};
Meses seguida(const Datos& d, const std::string& k, size_t minimo) {
  std::map<int, Vec> G;
  for (auto& f : d.tabla(k)) {
    if (std::isnan(f[0])) throw Error("dato", "Hay una fila sin año.", k);
    if (!G.emplace((int)f[0], Vec(f.begin() + 1, f.end())).second) throw Error("anio_repetido", "El año " + cifra(f[0]) + " aparece dos veces.", k);
  }
  if (G.size() < minimo) throw Error("pocos_datos", "Hacen falta al menos " + std::to_string(minimo) + " años.", k);
  Meses m;
  m.a0 = G.begin()->first;
  for (int a = m.a0; a <= G.rbegin()->first; a++) {
    auto q = G.find(a);
    for (int i = 0; i < 12; i++) m.v.push_back(q == G.end() ? NaN : q->second[i]);
  }
  return m;
}

// ---------- Histograma y ojiva
Resultado histograma(const Datos& d, Contexto&) {
  Resultado r;
  Vec x = sin_nan(d.lista("serie"));
  if (x.size() < 5) throw Error("pocos_datos", "Hacen falta al menos 5 datos.", "serie");
  std::sort(x.begin(), x.end());
  const int n = x.size(), k = d.op("clases") == "sturges" ? (int)std::ceil(1 + 3.322 * std::log10((double)n)) : d.ent("numero");
  const double R = x.back() - x.front();
  if (!(R > 0)) throw Error("dato", "Todos los datos son iguales.", "serie");
  const double w = R / k;
  auto& T = r.tabla("clases", "Frecuencias", {{"a", "Desde", ""}, {"b", "Hasta", ""}, {"m", "Marca", ""}, {"f", "Frecuencia", ""}, {"p", "Parte", "%"}, {"F", "Acumulada", ""}, {"P", "Parte acumulada", "%"}});
  int ac = 0, km = 0, fm = 0;
  std::vector<int> F;
  for (int i = 0; i < k; i++) {
    const double a = x.front() + i * w, b = i + 1 == k ? x.back() : a + w;
    int f = 0;
    for (double v : x) f += v >= a && (v < b || (i + 1 == k && v <= b));
    ac += f;
    F.push_back(f);
    if (f > fm) fm = f, km = i;
    T.filas.push_back({a, b, (a + b) / 2, (double)f, 100. * f / n, (double)ac, 100. * ac / n});
  }
  const double d1 = fm - (km ? F[km - 1] : 0), d2 = fm - (km + 1 < k ? F[km + 1] : 0);
  r.da("clases", "Número de clases", "", k);
  r.da("ancho", "Ancho de clase", "", w);
  r.da("media", "Media", "", media(x));
  r.da("mediana", "Mediana", "", cuantil(x, .5));
  r.da("moda", "Moda de los datos agrupados", "", x.front() + km * w + w * (d1 + d2 > 0 ? d1 / (d1 + d2) : .5));
  r.da("desviacion", "Desviación", "", desviacion(x));
  r.paso("Clases", "k = 1 + 3.322·log₁₀ n", "k = " + std::to_string(k));
  r.graficos.push_back({"Histograma", "clases", "m", "clases", {{"f", "barras"}}, {}, {}, "Frecuencia"});
  r.graficos.push_back({"Ojiva", "clases", "b", "lineal", {{"P", "linea"}}, {}, {}, "Parte acumulada"});
  return r;
}
// ---------- Intervalos de confianza
Resultado intervalos(const Datos& d, Contexto&) {
  Resultado r;
  const Vec x = sin_nan(d.lista("serie"));
  const int n = x.size();
  if (n < 4) throw Error("pocos_datos", "Hacen falta al menos 4 datos.", "serie");
  const double c = d.num("confianza") / 100, m = media(x), s = desviacion(x), t = t_q((1 + c) / 2, n - 1), e = t * s / std::sqrt(n), a = chi2_q((1 - c) / 2, n - 1), b = chi2_q((1 + c) / 2, n - 1);
  r.da("media", "Media", "", m);
  r.da("media_min", "Media, límite inferior", "", m - e);
  r.da("media_max", "Media, límite superior", "", m + e);
  r.da("variancia", "Variancia", "", s * s);
  r.da("variancia_min", "Variancia, límite inferior", "", (n - 1) * s * s / b);
  r.da("variancia_max", "Variancia, límite superior", "", (n - 1) * s * s / a);
  r.da("desviacion", "Desviación", "", s);
  r.da("desviacion_min", "Desviación, límite inferior", "", s * std::sqrt((n - 1) / b));
  r.da("desviacion_max", "Desviación, límite superior", "", s * std::sqrt((n - 1) / a));
  const double rel = d.num("error");
  r.da("n_pide", "Datos para conocer la media con ese error", "", std::ceil(std::pow(normal_q((1 + c) / 2) * s / (rel / 100 * std::fabs(m)), 2)));
  const double g = asimetria(x);
  if (std::fabs(g) > 1) r.avisa("aviso", "La serie es muy asimétrica (" + cifra(g, 3) + "): el intervalo de la variancia supone una distribución normal y puede errar.", "serie");
  r.paso("Media", "x̄ ± t·s/√n", "t = " + cifra(t, 4));
  r.paso("Variancia", "(n − 1)s²/χ²", "χ² = " + cifra(a, 4) + " y " + cifra(b, 4));
  return r;
}
// ---------- Regresión múltiple
Resultado multiple(const Datos& d, Contexto&) {
  Resultado r;
  const auto t = d.tabla("datos");
  const bool po = d.op("forma") == "potencial";  // y = a₀·x₁^b₁·x₂^b₂…: recta en logaritmos
  std::vector<int> us;
  for (int j = 1; j <= 6; j++)
    for (auto& f : t)
      if (!std::isnan(f[j])) {
        us.push_back(j);
        break;
      }
  if (us.empty()) throw Error("pocos_datos", "Ponga al menos una variable x.", "datos");
  std::vector<Vec> X;
  Vec y;
  int h = 0;
  for (auto& f : t) {
    bool ok = !std::isnan(f[0]);
    for (int j : us) ok &= !std::isnan(f[j]);
    if (!ok) {
      h++;
      continue;
    }
    Vec q{1};
    for (int j : us) q.push_back(po ? std::log(f[j]) : f[j]);
    if (po && (!(f[0] > 0) || std::any_of(us.begin(), us.end(), [&](int j) { return !(f[j] > 0); }))) throw Error("dato", "La forma potencial pide datos mayores que cero.", "datos");
    X.push_back(q), y.push_back(po ? std::log(f[0]) : f[0]);
  }
  const int n = y.size(), p = us.size();
  if (n < p + 3) throw Error("pocos_datos", "Hacen falta al menos " + std::to_string(p + 3) + " filas completas.", "datos");
  if (h) r.avisa("nota", "No entran " + std::to_string(h) + " filas con huecos.", "datos");
  // Columnas normalizadas: los coeficientes salen con buena precisión aunque las variables tengan escalas muy distintas
  Vec mu(p), de(p);
  for (int j = 0; j < p; j++) {
    Vec c;
    for (auto& f : X) c.push_back(f[j + 1]);
    mu[j] = media(c), de[j] = desviacion(c);
    if (!(de[j] > 0)) throw Error("dato", "La variable x" + std::to_string(us[j]) + " es constante.", "datos");
  }
  std::vector<Vec> Z;
  for (auto& f : X) {
    Vec q{1};
    for (int j = 0; j < p; j++) q.push_back((f[j + 1] - mu[j]) / de[j]);
    Z.push_back(q);
  }
  const Vec b = minimos_cuadrados(Z, y);
  double e = 0, v = 0;
  const double my = media(y);
  Vec c(n);
  for (int i = 0; i < n; i++) {
    c[i] = 0;
    for (int j = 0; j <= p; j++) c[i] += b[j] * Z[i][j];
    e += std::pow(y[i] - c[i], 2), v += std::pow(y[i] - my, 2);
  }
  const int gl = n - p - 1;
  const double s2 = e / gl, R2 = 1 - e / v, F = (v - e) / p / s2;
  auto& T = r.tabla("coeficientes", "Coeficientes", {{"b", "Coeficiente", ""}, {"s", "Error típico", ""}, {"t", "t", ""}, {"p", "Valor p", ""}, {"vif", "Inflación de la variancia", ""}});
  // Error típico: variancia de cada coeficiente = s²·VIF/(n − 1)/desviación²; VIF con la regresión de cada x sobre las demás
  double b0 = b[0], peor = 0;
  std::vector<Vec> filas_c;
  for (int j = 0; j < p; j++) {
    double vif = 1;
    if (p > 1) {
      std::vector<Vec> W;
      Vec q;
      for (auto& f : Z) {
        Vec g{1};
        for (int k = 0; k < p; k++)
          if (k != j) g.push_back(f[k + 1]);
        W.push_back(g), q.push_back(f[j + 1]);
      }
      const Vec g = minimos_cuadrados(W, q);
      double se = 0, sv = 0;
      for (int i = 0; i < n; i++) {
        double k = 0;
        for (size_t m = 0; m < g.size(); m++) k += g[m] * W[i][m];
        se += std::pow(q[i] - k, 2), sv += q[i] * q[i];
      }
      vif = sv / se;
    }
    const double bj = b[j + 1] / de[j], sj = std::sqrt(s2 * vif / (n - 1)) / de[j], tj = bj / sj;
    b0 -= bj * mu[j];
    peor = std::max(peor, vif);
    filas_c.push_back({bj, sj, tj, 2 * (1 - t_cdf(std::fabs(tj), gl)), vif});
  }
  // Error del término independiente: el de la predicción en x = 0
  std::vector<Vec> N(p + 1, Vec(p + 1, 0));
  for (auto& f : Z)
    for (int i = 0; i <= p; i++)
      for (int j = 0; j <= p; j++) N[i][j] += f[i] * f[j];
  Vec x0{1};
  for (int j = 0; j < p; j++) x0.push_back(-mu[j] / de[j]);
  const Vec s = minimos_cuadrados(N, x0);
  double h0 = 0;
  for (int j = 0; j <= p; j++) h0 += s[j] * x0[j];
  const double sb = std::sqrt(s2 * h0);
  T.filas.push_back({b0, sb, b0 / sb, 2 * (1 - t_cdf(std::fabs(b0 / sb), gl)), NaN});
  T.rotulos.push_back("Término independiente");
  r.da("b0", po ? "Coeficiente a₀" : "Término independiente", "", po ? std::exp(b0) : b0);
  std::string ec = "y = " + cifra(po ? std::exp(b0) : b0, 5);
  for (int j = 0; j < p; j++) {
    T.filas.push_back(filas_c[j]), T.rotulos.push_back("x" + std::to_string(us[j]));
    r.da("b" + std::to_string(us[j]), (po ? "Exponente de x" : "Coeficiente de x") + std::to_string(us[j]), "", filas_c[j][0]);
    if (po) ec += "·x" + std::to_string(us[j]) + "^(" + cifra(filas_c[j][0], 4) + ")";
    else ec += (filas_c[j][0] < 0 ? " − " : " + ") + cifra(std::fabs(filas_c[j][0]), 5) + "·x" + std::to_string(us[j]);
    if (filas_c[j][3] > .05) r.avisa("nota", "x" + std::to_string(us[j]) + " no aporta de forma clara (p = " + cifra(filas_c[j][3], 2) + ").", "datos");
  }
  r.da("r2", "R²", "", R2);
  r.da("r2_ajustado", "R² ajustado", "", 1 - (1 - R2) * (n - 1) / gl);
  r.da("error", "Error típico", "", std::sqrt(s2));
  r.da("f", "F", "", F);
  r.da("p", "Valor p de la regresión", "", f_sf(F, p, gl));
  if (peor > 10) r.avisa("aviso", "Hay variables x casi repetidas (inflación de la variancia de " + cifra(peor, 3) + "). Quite alguna: sus coeficientes no son fiables.", "datos");
  auto& A = r.tabla("ajuste", "Dato y ajuste", {{"i", "Fila", ""}, {"y", "Dato", ""}, {"c", "Ajuste", ""}, {"e", "Residuo", ""}});
  if (po) {
    double se = 0, sv = 0, m = 0;
    for (double x : y) m += std::exp(x) / n;
    for (int i = 0; i < n; i++) y[i] = std::exp(y[i]), c[i] = std::exp(c[i]), se += std::pow(y[i] - c[i], 2), sv += std::pow(y[i] - m, 2);
    r.da("r2_y", "R² en las unidades de y", "", 1 - se / sv);
    r.avisa("nota", "Los coeficientes se hallan en logaritmos: los errores, R² y F de arriba son de los logaritmos.");
  }
  for (int i = 0; i < n; i++) A.filas.push_back({i + 1., y[i], c[i], y[i] - c[i]});
  r.paso("Ecuación", ec);
  r.graficos.push_back({"Dato y ajuste", "ajuste", "i", "lineal", {{"y", "puntos"}, {"c", "linea"}}});
  return r;
}
// ---------- Posición de graficación
Resultado posicion(const Datos& d, Contexto&) {
  static const std::map<std::string, std::pair<double, double>> K{{"weibull", {0, 1}}, {"gringorten", {.44, .12}}, {"cunnane", {.4, .2}}, {"hazen", {.5, 0}}, {"blom", {.375, .25}}, {"chegodayev", {.3, .4}}, {"california", {0, 0}}};  // P = (m − a)/(n + b)
  Resultado r;
  Vec x = sin_nan(d.lista("serie"));
  if (x.size() < 3) throw Error("pocos_datos", "Hacen falta al menos 3 datos.", "serie");
  std::sort(x.rbegin(), x.rend());
  const auto [a, b] = K.at(d.op("formula"));
  const double n = x.size();
  auto& T = r.tabla("orden", "Serie ordenada", {{"m", "Orden", ""}, {"x", "Valor", ""}, {"p", "Probabilidad de que se supere", "%"}, {"t", "Periodo de retorno", "años"}});
  for (size_t i = 0; i < x.size(); i++) {
    const double p = (i + 1 - a) / (n + b);
    T.filas.push_back({i + 1., x[i], 100 * p, 1 / p});
  }
  const double t1 = (n + b) / (1 - a);
  r.da("t_max", "Periodo del mayor valor", "años", t1);
  r.da("mayor", "Mayor valor", "", x[0]);
  r.da("n", "Datos", "", n);
  r.paso("Posición", "P = (m − a)/(n + 1 − 2a)", "a = " + cifra(a) + ", n = " + cifra(n));
  if (d.op("formula") == "california") r.avisa("aviso", "California da 100 % al menor dato: dice que siempre se superará. Se incluye solo para comparar.", "formula");
  r.graficos.push_back({"Valor según el periodo", "orden", "t", "log", {{"x", "puntos"}}});
  return r;
}
// ---------- Distribución con parámetros dados
Resultado conocidos(const Datos& d, Contexto&) {
  Resultado r;
  const Distribucion& D = distribucion(d.op("distribucion"));
  Vec p;
  for (size_t i = 0; i < D.parametros.size(); i++) p.push_back(d.num("p" + std::to_string(i + 1)));
  const bool es = D.id == "normal" || D.id == "lognormal" || D.id == "gumbel" || D.id == "log_gumbel" || D.id == "gev" || D.id == "pearson3" || D.id == "log_pearson3" || D.id == "pareto" || D.id == "logistica" || D.id == "exponencial";
  if ((es && !(p[1] > 0)) || (!es && !(p[0] > 0 && p[1] > 0))) throw Error("dato", "La escala y la desviación deben ser mayores que cero.", es ? "p2" : "p1");
  auto& T = r.tabla("periodos", "Valor de cada periodo", {{"t", "Periodo", "años"}, {"p", "Probabilidad de no superarse", "%"}, {"x", "Valor", ""}});
  for (double t : llena(d, "periodos", 1)) T.filas.push_back({t, 100 * (1 - 1 / t), D.cuantil(1 - 1 / t, p)});
  const double x = d.num("valor"), F = D.cdf(x, p);
  r.da("x", "Valor del mayor periodo de la lista", "", T.filas.back()[2]);
  r.da("f", "Probabilidad de no superar el valor dado", "%", 100 * F);
  r.da("t", "Periodo de retorno del valor dado", "años", F < 1 ? 1 / (1 - F) : INF);
  r.da("densidad", "Densidad en el valor dado", "", std::exp(D.logpdf(x, p)));
  std::string n;
  for (size_t i = 0; i < p.size(); i++) n += (i ? "; " : "") + D.parametros[i] + " = " + cifra(p[i]);
  r.paso(D.nombre, "F(x) y x(F) con los parámetros dados", n);
  r.avisa("nota", "Los parámetros los puso usted: aquí no se comprueba si describen alguna serie.");
  r.graficos.push_back({"Valor según el periodo", "periodos", "t", "log", {{"x", "linea"}}});
  return r;
}
// ---------- Persistencia mensual
Resultado persistencia(const Datos& d, Contexto&) {
  Resultado r;
  const Meses m = seguida(d, "meses", 5);
  const Vec P = llena(d, "persistencias", 1);
  std::vector<Columna> c{{"m", "Mes", ""}, {"media", "Media", "m³/s"}};
  for (double p : P) c.push_back({"p" + cifra(p), cifra(p) + " %", "m³/s"});
  auto& T = r.tabla("persistencia", "Caudal que se iguala o supera", c);
  Vec an(P.size(), 0);
  size_t menos = 1000;
  for (int k = 0; k < 12; k++) {
    Vec x;
    for (size_t i = k; i < m.v.size(); i += 12)
      if (!std::isnan(m.v[i])) x.push_back(m.v[i]);
    if (x.size() < 5) throw Error("pocos_datos", std::string("El mes de ") + MES3[k] + " tiene menos de 5 años con dato.", "meses");
    menos = std::min(menos, x.size());
    std::sort(x.rbegin(), x.rend());
    Vec f{k + 1., media(x)};
    for (size_t j = 0; j < P.size(); j++) {  // Weibull: P = m/(n + 1); entre órdenes, en línea recta
      const double o = P[j] / 100 * (x.size() + 1) - 1;
      const double q = o <= 0 ? x[0] : o >= x.size() - 1. ? x.back() : x[(size_t)o] + (o - std::floor(o)) * (x[(size_t)o + 1] - x[(size_t)o]);
      f.push_back(q), an[j] += q / 12;
    }
    T.filas.push_back(f), T.rotulos.push_back(MES3[k]);
  }
  for (size_t j = 0; j < P.size(); j++) r.da("p" + cifra(P[j]), "Media anual al " + cifra(P[j]) + " %", "m³/s", an[j]);
  r.da("anios", "Años del mes con menos datos", "", menos);
  for (double p : P)
    if (p / 100 * (menos + 1) > menos) r.avisa("aviso", "Con " + std::to_string(menos) + " años no se puede estimar el " + cifra(p) + " %: se da el menor caudal medido.", "persistencias");
  if (menos < 20) r.avisa("nota", "La ANA pide series largas para acreditar disponibilidad. Con menos de 20 años el 75 % y el 95 % son inciertos.", "meses");
  r.paso("Persistencia", "P = m/(n + 1), con los caudales de cada mes de mayor a menor");
  Grafico g{"Persistencia mensual", "persistencia", "m", "lineal", {}};
  for (size_t i = 1; i < c.size(); i++) g.series.push_back({c[i].id, "linea"});
  g.eje_y = "Caudal";
  r.graficos.push_back(g);
  return r;
}

// ---------- Dos variables a la vez: cópulas
double normal2(double h, double k, double ro) {  // P(X ≤ h, Y ≤ k): Drezner y Wesolowsky, con 48 puntos de Gauss en ángulo
  static const auto GL = [] {
    std::vector<std::pair<double, double>> g;
    const int n = 48;
    for (int i = 1; i <= n; i++) {
      double x = std::cos(PI * (i - .25) / (n + .5)), dp = 0;
      for (int z = 0; z < 60; z++) {
        double a = 1, b = x;
        for (int j = 2; j <= n; j++) {
          const double c = ((2 * j - 1) * x * b - (j - 1) * a) / j;
          a = b, b = c;
        }
        dp = n * (x * b - a) / (x * x - 1);
        const double q = b / dp;
        x -= q;
        if (std::fabs(q) < 1e-15) break;
      }
      g.push_back({x, 2 / ((1 - x * x) * dp * dp)});
    }
    return g;
  }();
  const double L = std::asin(ro);
  double s = 0;
  for (auto [x, w] : GL) {
    const double t = std::sin(L * (x + 1) / 2);
    s += w * std::exp(-(h * h - 2 * t * h * k + k * k) / (2 * (1 - t * t)));
  }
  return normal_cdf(h) * normal_cdf(k) + s * L / (4 * PI);
}
struct Copula {
  std::string id, nombre;
  double lo, hi;
  double (*C)(double, double, double);
  double (*lc)(double, double, double);  // ln de la densidad
};
const std::vector<Copula>& copulas() {
  static const std::vector<Copula> K{
      {"gumbel", "Gumbel", 1.0001, 40, [](double u, double v, double t) { return std::exp(-std::pow(std::pow(-std::log(u), t) + std::pow(-std::log(v), t), 1 / t)); },
       [](double u, double v, double t) {
         const double a = -std::log(u), b = -std::log(v), S = std::pow(a, t) + std::pow(b, t), q = std::pow(S, 1 / t);
         return -q + a + b + (t - 1) * (std::log(a) + std::log(b)) + (2 / t - 2) * std::log(S) + std::log(1 + (t - 1) / q);
       }},
      {"clayton", "Clayton", 1e-4, 40, [](double u, double v, double t) { return std::pow(std::pow(u, -t) + std::pow(v, -t) - 1, -1 / t); },
       [](double u, double v, double t) { return std::log(1 + t) - (1 + t) * (std::log(u) + std::log(v)) - (2 + 1 / t) * std::log(std::pow(u, -t) + std::pow(v, -t) - 1); }},
      {"frank", "Frank", -40, 40, [](double u, double v, double t) { return std::fabs(t) < 1e-6 ? u * v : -std::log1p(std::expm1(-t * u) * std::expm1(-t * v) / std::expm1(-t)) / t; },
       [](double u, double v, double t) {
         if (std::fabs(t) < 1e-6) return 0.;
         const double D = std::expm1(-t) + std::expm1(-t * u) * std::expm1(-t * v);
         return std::log(-t * std::expm1(-t)) - t * (u + v) - 2 * std::log(std::fabs(D));
       }},
      {"joe", "Joe", 1.0001, 40, [](double u, double v, double t) {
         const double a = std::pow(1 - u, t), b = std::pow(1 - v, t);
         return 1 - std::pow(a + b - a * b, 1 / t);
       },
       [](double u, double v, double t) {
         const double a = std::pow(1 - u, t), b = std::pow(1 - v, t), W = a + b - a * b;
         return (1 / t - 2) * std::log(W) + (t - 1) * (std::log(1 - u) + std::log(1 - v)) + std::log(t - 1 + W);
       }},
      {"gaussiana", "Gaussiana", -.999, .999, [](double u, double v, double t) { return normal2(normal_q(u), normal_q(v), t); },
       [](double u, double v, double t) {
         const double x = normal_q(u), y = normal_q(v), q = 1 - t * t;
         return -.5 * std::log(q) - (t * t * (x * x + y * y) - 2 * t * x * y) / (2 * q);
       }}};
  return K;
}
double kendall_c(const Copula& K, double t, double th) {  // P(C(U,V) ≤ t)
  if (K.id == "clayton") return t + t * (1 - std::pow(t, th)) / th;
  if (K.id == "gumbel") return t - t * std::log(t) / th;
  if (K.id == "joe") {
    const double q = std::pow(1 - t, th);
    return t - std::log(1 - q) * (1 - q) / (th * std::pow(1 - t, th - 1));
  }
  if (K.id == "frank") {
    if (std::fabs(th) < 1e-6) return t - t * std::log(t);
    const double a = std::expm1(-th * t);
    return t + std::log(a / std::expm1(-th)) * a / (th * std::exp(-th * t));
  }
  // Gaussiana: K(t) = t + ∫ₜ¹ P(V ≤ v(u) | u) du, con C(u, v(u)) = t. En la variable normal de u el integrando es suave
  const int n = 400;
  double s = 0;
  const double za = normal_q(t), zb = 8.2, h = (zb - za) / n;
  for (int i = 0; i <= n; i++) {
    const double z = za + i * h;
    double c = 1;
    if (i) {
      const double zv = raiz([&](double y) { return normal2(z, y, th) - t; }, -9, 9, 1e-10);
      c = normal_cdf((zv - th * z) / std::sqrt(1 - th * th));
    }
    s += (i == 0 || i == n ? 1 : i % 2 ? 4 : 2) * c * std::exp(-z * z / 2) / std::sqrt(2 * PI);
  }
  return t + s * h / 3;
}
Resultado copula(const Datos& d, Contexto& ctx) {
  Resultado r;
  Vec X, Y;
  for (auto& f : d.tabla("pares"))
    if (!std::isnan(f[0]) && !std::isnan(f[1])) X.push_back(f[0]), Y.push_back(f[1]);
  const int n = X.size();
  if (n < 10) throw Error("pocos_datos", "Hacen falta al menos 10 pares.", "pares");
  double con = 0, ex = 0, ey = 0;
  for (int i = 0; i < n; i++)
    for (int j = 0; j < i; j++) {
      const double a = X[i] - X[j], b = Y[i] - Y[j];
      con += (a * b > 0) - (a * b < 0), ex += a == 0, ey += b == 0;
    }
  const double N = n * (n - 1) / 2., tau = con / std::sqrt((N - ex) * (N - ey)), vt = std::sqrt(2 * (2. * n + 5) / (9. * n * (n - 1))), pt = 2 * (1 - normal_cdf(std::fabs(tau) / vt));
  // Cada variable con la distribución de menor AICc
  auto marginal = [&](const Vec& x, const char* q) {
    const Distribucion* D = nullptr;
    Vec p;
    double m = INF;
    auto& T = r.tabla(std::string("marginal_") + q, std::string("Distribuciones para ") + q, {{"aicc", "AICc", ""}, {"ks", "Distancia KS", ""}});
    for (auto id : {"normal", "lognormal", "gumbel", "gamma", "gev", "weibull"}) {
      const Distribucion& z = distribucion(id);
      if (z.positiva && *std::min_element(x.begin(), x.end()) <= 0) continue;
      try {
        const Vec y = z.ajusta("verosimilitud", x);
        const double k = y.size(), a = -2 * log_verosimilitud(z, y, x) + 2 * k + 2 * k * (k + 1) / (n - k - 1);
        if (!std::isfinite(a)) continue;
        T.filas.push_back({a, ks_estadistico(z, y, x)}), T.rotulos.push_back(z.nombre);
        if (a < m) m = a, D = &z, p = y;
      } catch (const Error&) {
      }
    }
    if (!D) throw Error("sin_solucion", "Ninguna distribución se ajusta a esa variable.", "pares");
    return std::make_pair(D, p);
  };
  const auto [Dx, px] = marginal(X, "x");
  const auto [Dy, py] = marginal(Y, "y");
  ctx.informa(.3);
  const Vec rx = rangos(X), ry = rangos(Y);
  Vec u, v;
  for (int i = 0; i < n; i++) u.push_back(rx[i] / (n + 1)), v.push_back(ry[i] / (n + 1));
  auto& T = r.tabla("copulas", "Cópulas probadas", {{"theta", "Parámetro", ""}, {"aic", "AIC", ""}, {"sn", "Distancia a los datos", ""}});
  const Copula* K = nullptr;
  double th = 0, ma = INF;
  const std::string pide = d.op("copula");
  for (auto& c : copulas()) {
    auto L = [&](double t) {
      double s = 0;
      for (int i = 0; i < n; i++) s -= c.lc(u[i], v[i], t);
      return std::isfinite(s) ? s : 1e300;
    };
    double b = c.lo, mb = INF;
    for (int i = 0; i <= 400; i++) {
      const double w = i / 400., t = c.id == "frank" || c.id == "gaussiana" ? c.lo + w * (c.hi - c.lo) : c.lo * std::pow(c.hi / c.lo, w);
      if (const double q = L(t); q < mb) mb = q, b = t;
    }
    const double paso = c.id == "frank" || c.id == "gaussiana" ? (c.hi - c.lo) / 400 : b * (std::pow(c.hi / c.lo, 1 / 400.) - 1);
    const double t = minimo1d(L, std::max(c.lo, b - 1.5 * paso), std::min(c.hi, b + 1.5 * paso)), tt = L(t) <= mb ? t : b;
    double sn = 0;
    for (int i = 0; i < n; i++) {
      double e = 0;
      for (int j = 0; j < n; j++) e += u[j] <= u[i] && v[j] <= v[i];
      sn += std::pow(e / n - c.C(u[i], v[i], tt), 2);
    }
    const double a = 2 * L(tt) + 2;
    T.filas.push_back({tt, a, sn}), T.rotulos.push_back(c.nombre);
    if (pide == c.id || (pide == "mejor" && a < ma)) ma = a, K = &c, th = tt;
  }
  ctx.informa(.7);
  const double mu = d.num("intervalo"), x0 = d.tiene("x0") ? d.num("x0") : Dx->cuantil(.98, px), y0 = d.tiene("y0") ? d.num("y0") : Dy->cuantil(.98, py);
  const double Fx = Dx->cdf(x0, px), Fy = Dy->cdf(y0, py), C = K->C(std::clamp(Fx, 1e-12, 1 - 1e-12), std::clamp(Fy, 1e-12, 1 - 1e-12), th);
  r.da("t_y", "Periodo de que se superen las dos", "años", mu / (1 - Fx - Fy + C));
  r.da("t_o", "Periodo de que se supere una u otra", "años", mu / (1 - C));
  r.da("t_kendall", "Periodo de Kendall", "años", mu / (1 - kendall_c(*K, C, th)));
  r.da("t_x", "Periodo de x sola", "años", mu / (1 - Fx));
  r.da("t_yy", "Periodo de y sola", "años", mu / (1 - Fy));
  r.da("tau", "τ de Kendall", "", tau);
  r.da("p", "Valor p de τ", "", pt);
  r.da("theta", "Parámetro de la cópula", "", th);
  r.avisa("nota", "Cópula de " + K->nombre + "; x con " + Dx->nombre + ", y con " + Dy->nombre + ".");
  if (pt > .05) r.avisa("aviso", "Las dos variables no muestran una relación clara. Tratarlas juntas aporta poco.", "pares");
  if (K->id != "frank" && K->id != "gaussiana" && tau < 0) r.avisa("aviso", "La relación es inversa y esta cópula solo describe relaciones directas. Use Frank o Gaussiana.", "copula");
  auto& Q = r.tabla("iguales", "Pares con el mismo periodo por separado", {{"t", "Periodo de cada una", "años"}, {"x", "x", ""}, {"y", "y", ""}, {"ty", "Se superan las dos", "años"}, {"to", "Se supera una u otra", "años"}});
  for (double t : {2., 5., 10., 25., 50., 100., 200.}) {
    const double p = 1 - mu / t;
    if (p <= 0) continue;
    const double c = K->C(p, p, th);
    Q.filas.push_back({t, Dx->cuantil(p, px), Dy->cuantil(p, py), mu / (1 - 2 * p + c), mu / (1 - c)});
  }
  auto& W = r.tabla("datos", "Datos", {{"x", "x", ""}, {"y", "y", ""}, {"u", "Posición de x", ""}, {"v", "Posición de y", ""}});
  for (int i = 0; i < n; i++) W.filas.push_back({X[i], Y[i], u[i], v[i]});
  r.paso("Las dos", "T = μ/(1 − Fx − Fy + C(Fx, Fy))");
  r.paso("Una u otra", "T = μ/(1 − C(Fx, Fy))");
  r.paso("Kendall", "T = μ/(1 − K(C)), con K(t) = P[C(U, V) ≤ t]");
  r.graficos.push_back({"Datos", "datos", "x", "lineal", {{"y", "puntos"}}});
  r.graficos.push_back({"Periodo conjunto", "iguales", "t", "loglog", {{"ty", "linea"}, {"to", "linea"}}, {}, {}, "Periodo conjunto"});
  return r;
}

// ---------- Pronóstico mensual
struct Patron {  // media y desviación de cada mes, en la escala en que se trabaja
  bool lg;
  double c;
  Vec m, s;
  double z(double x, int k) const { return std::isnan(x) ? NaN : ((lg ? std::log(x + c) : x) - m[k]) / s[k]; }
  double x(double q, int k) const { return lg ? std::exp(m[k] + s[k] * q) - c : m[k] + s[k] * q; }
};
Patron patron(const Vec& v, size_t hasta, bool lg, double c) {
  Patron p{lg, c, Vec(12), Vec(12)};
  for (int k = 0; k < 12; k++) {
    Vec w;
    for (size_t i = k; i < hasta; i += 12)
      if (!std::isnan(v[i])) w.push_back(lg ? std::log(v[i] + c) : v[i]);
    if (w.size() < 4) throw Error("pocos_datos", std::string("El mes de ") + MES3[k] + " tiene menos de 4 años con dato.", "meses");
    p.m[k] = media(w), p.s[k] = std::max(desviacion(w), 1e-9);
  }
  return p;
}
const char* const METODOS_P[] = {"Promedio del mes", "Persistencia", "Regresión con rezagos", "Años parecidos", "Suavizado"};
// Anomalía esperada h meses después de t (último dato conocido, incluido) con cada método
Vec regresion_h(const Vec& z, int t, int h, int p) {  // coeficientes de z(t+h) sobre z(t), z(t−1)…, sin término independiente
  std::vector<Vec> X;
  Vec y;
  for (int i = p - 1; i + h <= t; i++) {
    Vec f;
    for (int j = 0; j < p; j++) f.push_back(z[i - j]);
    bool ok = !std::isnan(z[i + h]);
    for (double q : f) ok &= !std::isnan(q);
    if (ok) X.push_back(f), y.push_back(z[i + h]);
  }
  return (int)y.size() < 10 * p ? Vec{} : minimos_cuadrados(X, y);
}
double espera(int m, const Vec& z, int t, int h, int p) {
  auto ult = [&] {
    for (int i = t; i > t - 3 && i >= 0; i--)
      if (!std::isnan(z[i])) return z[i];
    return 0.;
  };
  if (m == 0) return 0;
  if (m == 1) return ult();
  if (m == 2) {
    const Vec b = regresion_h(z, t, h, p);
    double s = 0;
    for (size_t j = 0; j < b.size(); j++) s += b[j] * (std::isnan(z[t - j]) ? 0 : z[t - j]);
    return s;
  }
  if (m == 3) {  // los k años cuyo mismo mes tuvo los últimos p valores más parecidos
    std::vector<std::pair<double, double>> q;
    for (int i = t - 12; i >= p - 1; i -= 12) {
      double e = 0;
      bool ok = i + h <= t && !std::isnan(z[i + h]);
      for (int j = 0; j < p; j++) ok &= !std::isnan(z[i - j]) && !std::isnan(z[t - j]), e += std::pow(z[i - j] - z[t - j], 2);
      if (ok) q.push_back({std::sqrt(e), z[i + h]});
    }
    if (q.size() < 3) return 0;
    std::sort(q.begin(), q.end());
    const int k = std::max(3, (int)std::lround(std::sqrt((double)q.size())));
    double a = 0, b = 0;
    for (int i = 0; i < std::min<int>(k, q.size()); i++) a += q[i].second / (i + 1), b += 1. / (i + 1);
    return a / b;
  }
  double s = 0;  // suavizado exponencial con 0.3
  for (int i = 0; i <= t; i++)
    if (!std::isnan(z[i])) s += .3 * (z[i] - s);
  return s;
}
double crps_normal(double y, double m, double s) {
  const double z = (y - m) / s;
  return s * (z * (2 * normal_cdf(z) - 1) + 2 * std::exp(-z * z / 2) / std::sqrt(2 * PI) - 1 / std::sqrt(PI));
}
Resultado pronostico(const Datos& d, Contexto& ctx) {
  Resultado r;
  const Meses M0 = seguida(d, "meses", 8);
  Vec v = M0.v;
  while (!v.empty() && std::isnan(v.back())) v.pop_back();
  const int n = v.size(), H = d.ent("adelanto"), p = d.ent("rezagos"), val = 12 * d.ent("anios_prueba"), t0 = n - val - 1;
  if (t0 < 72) throw Error("pocos_datos", "Quedan menos de 6 años para aprender. Baje los años de prueba.", "anios_prueba");
  const bool lg = d.op("escala") == "log";
  double c = 0;
  if (lg) {
    const Vec s = sin_nan(v);
    if (*std::min_element(s.begin(), s.end()) < 0) throw Error("dato", "Con logaritmos no puede haber valores negativos.", "escala");
    if (*std::min_element(s.begin(), s.end()) == 0) c = .01 * media(s);
  }
  // Prueba con origen móvil: en cada mes solo se usa lo anterior, también para la media y la desviación
  std::vector<std::vector<Vec>> E(5, std::vector<Vec>(H)), CR(5, std::vector<Vec>(H));
  // Variancia de partida: la de los errores en los años de aprendizaje
  for (int t = std::max(60, p); t < n - 1; t++) {
    ctx.informa((t - 60.) / (n - 60.));
    const Patron q = patron(v, std::min<size_t>(t + 1, n), lg, c);
    Vec z;
    for (int i = 0; i < n; i++) z.push_back(q.z(v[i], i % 12));
    for (int h = 1; h <= H && t + h < n; h++) {
      if (std::isnan(z[t + h])) continue;
      for (int m = 0; m < 5; m++) {
        const double f = espera(m, z, t, h, p), e = z[t + h] - f;
        if (t > t0 && E[m][h - 1].size() > 5) {  // solo errores ya conocidos en t
          double s = 0;
          int k = 0;
          const Vec& w = E[m][h - 1];
          for (int i = 0; i + h - 1 < (int)w.size(); i++) s += w[i] * w[i], k++;
          CR[m][h - 1].push_back(crps_normal(z[t + h], f, std::sqrt(s / k)));
        }
        E[m][h - 1].push_back(e);
      }
    }
  }
  auto& T = r.tabla("metodos", "Cuánto acierta cada método", [&] {
    std::vector<Columna> k{{"crps", "CRPS medio", ""}, {"mejora", "Mejora sobre el promedio", "%"}};
    for (int h = 1; h <= H; h++) k.push_back({"h" + std::to_string(h), "A " + std::to_string(h) + (h == 1 ? " mes" : " meses"), ""});
    return k;
  }());
  Vec cm;
  for (int m = 0; m < 5; m++) {
    Vec f{0, 0};
    for (int h = 0; h < H; h++) f.push_back(CR[m][h].empty() ? NaN : media(CR[m][h]));
    const Vec w = sin_nan(Vec(f.begin() + 2, f.end()));
    cm.push_back(f[0] = media(w));
    f[1] = 100 * (1 - f[0] / cm[0]);
    T.filas.push_back(f), T.rotulos.push_back(METODOS_P[m]);
  }
  const std::string pm = d.op("metodo");
  const int b = pm == "mejor" ? (int)(std::min_element(cm.begin(), cm.end()) - cm.begin()) : pm == "promedio" ? 0 : pm == "persistencia" ? 1 : pm == "regresion" ? 2 : pm == "parecidos" ? 3 : 4;
  const Patron q = patron(v, n, lg, c);
  Vec z;
  for (int i = 0; i < n; i++) z.push_back(q.z(v[i], i % 12));
  auto& P = r.tabla("pronostico", "Pronóstico", {{"m", "Mes", ""}, {"x", "Lo más probable", ""}, {"a", "10 %", ""}, {"b", "90 %", ""}, {"c", "Promedio del mes", ""}, {"d", "Respecto al promedio", "%"}, {"i", "Meses de adelanto", ""}});
  const double z9 = normal_q(.9);
  for (int h = 1; h <= H; h++) {
    const int k = (n - 1 + h) % 12, a = M0.a0 + (n - 1 + h) / 12;
    const double f = espera(b, z, n - 1, h, p);
    double s = 0;
    for (double e : E[b][h - 1]) s += e * e;
    s = std::sqrt(s / E[b][h - 1].size());
    const double x = q.x(f, k), pr = q.x(0, k);
    P.filas.push_back({(double)k + 1, x, q.x(f - z9 * s, k), q.x(f + z9 * s, k), pr, 100 * (x / pr - 1), (double)h});
    P.rotulos.push_back(std::string(MES3[k]) + " " + std::to_string(a));
  }
  r.da("x1", "Próximo mes, lo más probable", "", P.filas[0][1]);
  r.da("x1_min", "Próximo mes, 10 %", "", P.filas[0][2]);
  r.da("x1_max", "Próximo mes, 90 %", "", P.filas[0][3]);
  r.da("crps", "CRPS del método usado", "", cm[b]);
  r.da("mejora", "Mejora sobre el promedio del mes", "%", 100 * (1 - cm[b] / cm[0]));
  // La ecuación sale de los coeficientes, con su signo
  const Vec co = regresion_h(z, n - 1, 1, p);
  std::string ec = "z(t+1) =";
  auto& Q = r.tabla("coeficientes", "Regresión a un mes", {{"j", "Rezago", "meses"}, {"b", "Coeficiente", ""}});
  for (size_t j = 0; j < co.size(); j++) {
    ec += std::string(co[j] < 0 ? " − " : j ? " + " : " ") + cifra(std::fabs(co[j]), 4) + "·z(t" + (j ? "−" + std::to_string(j) : "") + ")";
    Q.filas.push_back({(double)j, co[j]});
  }
  r.avisa("nota", std::string("Método: ") + METODOS_P[b] + ".");
  if (cm[b] > .97 * cm[0]) r.avisa("aviso", "En la prueba ningún método mejora de forma clara al promedio de cada mes. Use el promedio y su variación.", "metodo");
  r.paso("Anomalía", lg ? "z = (ln x − media del mes)/desviación del mes" : "z = (x − media del mes)/desviación del mes");
  if (!co.empty()) r.paso("Regresión a un mes", ec);
  r.paso("Prueba", "Cada mes de los últimos años se pronostica solo con lo anterior; el CRPS mide a la vez el error y la amplitud del intervalo. Cuanto más bajo, mejor");
  r.graficos.push_back({"Pronóstico", "pronostico", "i", "lineal", {{"a", "banda_inf"}, {"b", "banda_sup"}, {"x", "linea"}, {"c", "linea"}}});
  return r;
}
// ---------- Series sintéticas: Thomas y Fiering con marginal log-normal
Resultado sinteticas(const Datos& d, Contexto& ctx) {
  Resultado r;
  const Meses M0 = seguida(d, "meses", 8);
  const Vec& v = M0.v;
  const int n = v.size();
  Vec mu(12), cv(12), sy(12), my(12), rx(12), ry(12);
  for (int k = 0; k < 12; k++) {
    Vec w, a, b;
    for (int i = k; i < n; i += 12) {
      if (!std::isnan(v[i])) {
        if (v[i] <= 0) throw Error("dato", "Este modelo pide caudales mayores que cero.", "meses");
        w.push_back(v[i]);
        if (i && !std::isnan(v[i - 1])) a.push_back(v[i - 1]), b.push_back(v[i]);
      }
    }
    if (a.size() < 6) throw Error("pocos_datos", std::string("El mes de ") + MES3[k] + " tiene pocos años seguidos.", "meses");
    mu[k] = media(w), cv[k] = desviacion(w) / mu[k], sy[k] = std::sqrt(std::log1p(cv[k] * cv[k])), my[k] = std::log(mu[k]) - sy[k] * sy[k] / 2, rx[k] = correlacion(a, b);
  }
  for (int k = 0; k < 12; k++) {  // Matalas: la correlación de los logaritmos que deja la medida en los caudales
    const int j = (k + 11) % 12;
    const double q = 1 + rx[k] * cv[j] * cv[k];
    ry[k] = std::clamp(q > 0 ? std::log(q) / (sy[j] * sy[k]) : -.99, -.99, .99);
  }
  const int N = d.ent("series"), L = d.ent("anios");
  const double dem = d.num("demanda") / 100 * media(mu);
  Azar g(d.ent("semilla"));
  std::vector<Vec> S;
  Vec cap, dmin;
  static const double DM[] = {31, 28.25, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  auto embalse = [&](const Vec& q) {  // picos sucesivos, dando dos vueltas a la serie
    double k = 0, mx = 0;
    for (int w = 0; w < 2; w++)
      for (size_t i = 0; i < q.size(); i++)
        if (!std::isnan(q[i])) k = std::max(0.0, k + (dem - q[i]) * DM[i % 12] * .0864), mx = std::max(mx, k);
    return mx;
  };
  for (int s = 0; s < N; s++) {
    if (s % 20 == 0) ctx.informa((double)s / N);
    double z = g.n();
    Vec q;
    for (int i = -60; i < 12 * L; i++) {
      const int k = ((i % 12) + 12) % 12;
      z = ry[k] * z + std::sqrt(1 - ry[k] * ry[k]) * g.n();
      if (i >= 0) q.push_back(std::exp(my[k] + sy[k] * z));
    }
    S.push_back(q);
    cap.push_back(embalse(q));
    double m = INF;
    for (int a = 0; a < L; a++) m = std::min(m, media(Vec(q.begin() + 12 * a, q.begin() + 12 * a + 12)));
    dmin.push_back(m);
  }
  auto& T = r.tabla("meses", "Serie medida y series generadas", {{"m", "Mes", ""}, {"mu", "Media medida", "m³/s"}, {"ms", "Media generada", "m³/s"}, {"s", "Desviación medida", "m³/s"}, {"ss", "Desviación generada", "m³/s"}, {"r", "Correlación con el mes anterior", ""}, {"rs", "Correlación generada", ""}, {"ry", "Correlación de los logaritmos", ""}});
  for (int k = 0; k < 12; k++) {
    Vec w, a, b;
    for (auto& q : S)
      for (int i = k; i < 12 * L; i += 12) {
        w.push_back(q[i]);
        if (i) a.push_back(q[i - 1]), b.push_back(q[i]);
      }
    T.filas.push_back({k + 1., mu[k], media(w), mu[k] * cv[k], desviacion(w), rx[k], correlacion(a, b), ry[k]}), T.rotulos.push_back(MES3[k]);
  }
  const double m0 = embalse(v);
  r.da("embalse", "Embalse que basta en la mitad de las series", "hm³", cuantil(cap, .5));
  r.da("embalse_90", "Embalse que basta en 9 de cada 10 series", "hm³", cuantil(cap, .9));
  r.da("embalse_medido", "Embalse con la serie medida", "hm³", m0);
  r.da("demanda", "Demanda", "m³/s", dem);
  r.da("seco", "Año más seco esperado en " + std::to_string(L) + " años", "m³/s", cuantil(dmin, .5));
  auto& U = r.tabla("serie", "Primera serie generada", {{"t", "Mes", ""}, {"q", "Caudal", "m³/s"}});
  for (size_t i = 0; i < S[0].size(); i++) U.filas.push_back({i + 1., S[0][i]});
  auto& E = r.tabla("capacidad", "Volumen de embalse según la seguridad", {{"p", "Parte de las series en que basta", "%"}, {"v", "Volumen", "hm³"}});
  for (double p : {5., 10., 25., 50., 75., 80., 90., 95., 99.}) E.filas.push_back({p, cuantil(cap, p / 100)});
  if (n / 12 < 20) r.avisa("aviso", "Con " + std::to_string(n / 12) + " años, las series repiten lo que se midió: no inventan sequías más largas de las que el modelo puede aprender.", "meses");
  r.avisa("nota", "El modelo guarda memoria de un mes. Las sequías de varios años salen más cortas que las reales.");
  r.paso("Logaritmos", "σy² = ln(1 + Cv²);  μy = ln μ − σy²/2");
  r.paso("Correlación de los logaritmos", "ρy = ln(1 + ρx·Cv₁·Cv₂)/(σy₁σy₂)");
  r.paso("Generación", "z(t) = ρy·z(t−1) + √(1 − ρy²)·ε;  Q = e^(μy + σy·z)");
  r.paso("Embalse", "K(t) = máx[0, K(t−1) + (D − Q)·Δt];  volumen = mayor K");
  r.graficos.push_back({"Media medida y generada", "meses", "m", "lineal", {{"mu", "puntos"}, {"ms", "linea"}}, {}, {}, "Caudal"});
  r.graficos.push_back({"Primera serie generada", "serie", "t", "lineal", {{"q", "linea"}}, {}, {}, "Caudal"});
  r.graficos.push_back({"Embalse según la seguridad", "capacidad", "p", "lineal", {{"v", "linea"}}, {}, {}, "Volumen"});
  return r;
}
std::vector<Vec> ejemplo_meses(int anios) {  // caudales mensuales inventados, con su estación y su memoria
  static const double Q[] = {6.1, 10.4, 12.8, 6.9, 3.1, 2.1, 1.7, 1.5, 1.4, 1.6, 1.9, 3.0};
  std::vector<Vec> t;
  double z = 0;
  unsigned s = 12345;
  for (int a = 0; a < anios; a++) {
    Vec f{1990. + a};
    for (int k = 0; k < 12; k++) {
      s = s * 1103515245u + 12345u;
      const double u = ((s >> 16) & 0x7fff) / 32768. * 2 - 1;
      z = .6 * z + .55 * u;
      f.push_back(std::round(100 * Q[k] * std::exp(.55 * z)) / 100);
    }
    t.push_back(f);
  }
  return t;
}
}  // namespace
void inscribe_datos(Registro& R) {
  const Vec SE{24.1, 18.3, 30.2, 22.5, 27.8, 19.9, 33.1, 25.6, 21.4, 28.7, 26.2, 35.4, 23.3, 29.1, 31.6, 20.7, 24.9, 22.2, 27.1, 25.0, 32.5, 23.9};
  R.inscribe({"est.histograma", "Histograma y ojiva", M, "Series", "Agrupa una serie en clases y cuenta cuántos datos caen en cada una.", "k = 1 + 3.322·log₁₀ n",
              {lista("serie", "Serie", "", SE), opcion("clases", "Número de clases", {{"sturges", "Regla de Sturges"}, {"dado", "Lo escribo"}}).usual(), entero("numero", "Clases", "", 6, 2, 100).si("clases=dado")}, {"Los datos son independientes."}, {"La forma cambia con el número de clases."}, {F_CHOW, F_VILLON}}, histograma);
  R.inscribe({"est.intervalos", "Intervalos de la media y la variancia", M, "Series", "Entre qué valores están la media y la variancia verdaderas.", "x̄ ± t·s/√n;  (n − 1)s²/χ²",
              {lista("serie", "Serie", "", SE), numero("confianza", "Confianza", "%", 95, 50, 99.99).usual(), numero("error", "Error que acepta en la media", "%", 5, .1, 100).usual()}, {"Los datos son independientes.", "Para la variancia, la serie es normal."}, {"Los caudales diarios no son independientes: no los use aquí."}, {F_CHOW, F_VILLON}}, intervalos);
  R.inscribe({"est.multiple", "Regresión múltiple", M, "Series", "Explica una variable con hasta seis variables más.", "y = b₀ + b₁x₁ + … + b₆x₆; y = a₀·x₁^b₁·…·x₆^b₆",
              {opcion("forma", "Forma", {{"lineal", "Suma: y = b₀ + b₁x₁ + …"}, {"potencial", "Producto: y = a₀·x₁^b₁·…"}}), tabla("datos", "Datos", {{"y", "y", ""}, {"x1", "x1", ""}, {"x2", "x2", ""}, {"x3", "x3", ""}, {"x4", "x4", ""}, {"x5", "x5", ""}, {"x6", "x6", ""}},
                     {{512, 3820, 8.5, NaN, NaN, NaN, NaN}, {433, 3350, 10.2, NaN, NaN, NaN, NaN}, {298, 2410, 15.1, NaN, NaN, NaN, NaN}, {610, 4210, 6.1, NaN, NaN, NaN, NaN}, {196, 1650, 17.8, NaN, NaN, NaN, NaN}, {388, 2980, 12.6, NaN, NaN, NaN, NaN}, {571, 4050, 7.9, NaN, NaN, NaN, NaN}, {120, 980, 19.0, NaN, NaN, NaN, NaN}, {455, 3600, 9.9, NaN, NaN, NaN, NaN}, {341, 2700, 13.2, NaN, NaN, NaN, NaN}})
                   .nota("Deje vacías las columnas que no use.")},
              {"Los residuos son independientes y de variancia pareja."}, {"Con variables x muy parecidas entre sí, los coeficientes no son fiables."}, {F_CHOW, {"Helsel, D. R. et al. (2020). Statistical Methods in Water Resources. USGS Techniques and Methods 4-A3.", "10.3133/tm4A3"}}}, multiple);
  R.inscribe({"est.posicion", "Posición de graficación", M, "Frecuencia", "Periodo de retorno de cada dato por su orden en la serie.", "P = (m − a)/(n + 1 − 2a)",
              {lista("serie", "Máximos anuales", "", SE), opcion("formula", "Fórmula", {{"weibull", "Weibull"}, {"gringorten", "Gringorten"}, {"cunnane", "Cunnane"}, {"hazen", "Hazen"}, {"blom", "Blom"}, {"chegodayev", "Chegodayev"}, {"california", "California"}})}, {"Los máximos son independientes."}, {"Solo llega hasta el periodo que permiten los datos."}, {F_CHOW, {"Cunnane, C. (1978). Unbiased plotting positions. A review. J. Hydrol., 37, 205-222.", "10.1016/0022-1694(78)90017-3"}}}, posicion);
  std::vector<Opcion> DI;
  std::string tres;
  for (auto& x : distribuciones()) {
    DI.push_back({x.id, x.nombre});
    if (x.parametros.size() > 2) tres += (tres.empty() ? "distribucion=" : "|") + x.id;
  }
  R.inscribe({"est.conocidos", "Distribución con parámetros dados", M, "Frecuencia", "Valor de cada periodo cuando los parámetros ya se conocen, por ejemplo de un estudio regional.", "x = F⁻¹(1 − 1/T)",
              {opcion("distribucion", "Distribución", DI, "gumbel").nota("Gamma: forma y escala. Weibull: escala y forma. Log-normal: media y desviación de ln x. Pearson III: media, desviación y asimetría."), numero("p1", "Primer parámetro", "", 24.1, -1e9, 1e9), numero("p2", "Segundo parámetro", "", 3.9, -1e9, 1e9), numero("p3", "Tercer parámetro", "", .1, -50, 50).si(tres),
               lista("periodos", "Periodos de retorno", "años", {2, 5, 10, 25, 50, 100, 200, 500}, 1.0001, 1e6).usual(), numero("valor", "Valor cuyo periodo se busca", "", 35, -1e9, 1e9)},
              {"Los parámetros valen para su lugar."}, {"No dice nada de la incertidumbre de los parámetros."}, {F_CHOW, {"Hosking, J. R. M. y Wallis, J. R. (1997). Regional Frequency Analysis. Cambridge University Press.", "10.1017/CBO9780511529443"}}}, conocidos);
  R.inscribe({"est.persistencia", "Persistencia mensual", "Hidrología", "Régimen", "Caudal que cada mes se iguala o supera el 50, 75 o 95 % de los años. Es la disponibilidad que pide la ANA.", "P = m/(n + 1)",
              {tabla("meses", "Caudal medio mensual", doce(), ejemplo_meses(22)), lista("persistencias", "Persistencias", "%", {50, 75, 90, 95}, 1, 99.9).usual()}, {"Los años son independientes."}, {"Si hay tomas aguas arriba, describe lo que queda, no el río natural."}, {{"ANA (2014). Reglamento de procedimientos administrativos para el otorgamiento de derechos de uso de agua. R. J. 007-2015-ANA.", ""}, F_CHOW}}, persistencia);
  R.inscribe({"est.copula", "Dos variables a la vez", M, "Frecuencia", "Cada cuánto se juntan dos extremos, como una punta y un volumen altos, o una sequía larga y severa.", "T = μ/(1 − Fx − Fy + C(Fx, Fy))",
              {tabla("pares", "Pares de cada año", {{"x", "x", ""}, {"y", "y", ""}}, {{112, 21.4}, {85, 15.2}, {163, 33.9}, {74, 14.8}, {140, 24.1}, {98, 20.3}, {201, 38.7}, {66, 11.9}, {121, 27.5}, {93, 16.6}, {155, 28.8}, {107, 18.1}, {180, 41.2}, {79, 17.0}, {134, 26.4}, {88, 13.5}, {146, 31.0}, {102, 22.7}, {227, 44.9}, {71, 12.6}, {118, 23.3}, {169, 30.2}, {95, 19.4}, {128, 25.0}}),
               numero("x0", "Valor de x que se estudia", "", 200, -1e9, 1e9).puede_faltar().nota("Si se deja vacío, el de 50 años."), numero("y0", "Valor de y que se estudia", "", 40, -1e9, 1e9).puede_faltar(), opcion("copula", "Cópula", {{"mejor", "La de menor AIC"}, {"gumbel", "Gumbel"}, {"clayton", "Clayton"}, {"frank", "Frank"}, {"joe", "Joe"}, {"gaussiana", "Gaussiana"}}).usual(), numero("intervalo", "Años entre pares", "años", 1, .01, 100).usual()},
              {"Los pares de distintos años son independientes."}, {"Con menos de 30 pares, el parámetro de la cópula es muy incierto."}, {{"Salvadori, G. y De Michele, C. (2004). Frequency analysis via copulas: theoretical aspects and applications to hydrological events. Water Resour. Res., 40, W12511.", "10.1029/2004WR003133"}, {"Genest, C. y Favre, A.-C. (2007). Everything you always wanted to know about copula modeling. J. Hydrol. Eng., 12, 347-368.", "10.1061/(ASCE)1084-0699(2007)12:4(347)"}}}, copula);
  R.inscribe({"est.pronostico", "Pronóstico mensual", M, "Modelos", "Qué se espera los próximos meses y cuánto se puede creer, con cinco métodos puestos a prueba.", "z = (x − x̄ₘ)/sₘ;  z(t+h) = Σ bⱼ·z(t−j)",
              {tabla("meses", "Serie mensual", doce(), ejemplo_meses(22)), entero("adelanto", "Meses por pronosticar", "", 6, 1, 12), opcion("escala", "Trabajar con", {{"log", "Logaritmos, para caudales"}, {"directa", "Los valores, para temperatura"}}), opcion("metodo", "Método", {{"mejor", "El que mejor sale en la prueba"}, {"promedio", "Promedio del mes"}, {"persistencia", "Persistencia"}, {"regresion", "Regresión con rezagos"}, {"parecidos", "Años parecidos"}, {"suavizado", "Suavizado"}}).usual(),
               entero("rezagos", "Meses anteriores que se miran", "", 3, 1, 12).usual(), entero("anios_prueba", "Años de prueba", "", 6, 2, 40).usual()},
              {"La relación entre meses no cambia con los años."}, {"Más allá de dos o tres meses casi siempre gana el promedio del mes."}, {{"Hersbach, H. (2000). Decomposition of the continuous ranked probability score for ensemble prediction systems. Weather Forecast., 15, 559-570.", "10.1175/1520-0434(2000)015<0559:DOTCRP>2.0.CO;2"}, {"Hyndman, R. J. y Athanasopoulos, G. (2021). Forecasting: Principles and Practice, 3.ª ed. OTexts.", ""}}}, pronostico);
  R.inscribe({"est.sinteticas", "Series sintéticas y volumen de embalse", M, "Modelos", "Genera muchas historias posibles del río y dice cuánto embalse hace falta con cada una.", "z(t) = ρ·z(t−1) + √(1 − ρ²)·ε;  Q = e^(μ + σz)",
              {tabla("meses", "Caudal medio mensual", doce(), ejemplo_meses(22)), entero("series", "Series", "", 300, 10, 5000).usual(), entero("anios", "Años de cada una", "", 50, 5, 200).usual(), numero("demanda", "Demanda constante, parte del caudal medio", "%", 60, 1, 100), entero("semilla", "Semilla", "", 7, 1, 2000000000).usual()},
              {"Los caudales de cada mes son log-normales.", "Cada mes depende solo del anterior."}, {"Subestima las sequías de varios años."}, {{"Thomas, H. A. y Fiering, M. B. (1962). Mathematical synthesis of streamflow sequences. En Design of Water Resource Systems. Harvard University Press.", ""}, {"Matalas, N. C. (1967). Mathematical assessment of synthetic hydrology. Water Resour. Res., 3, 937-945.", "10.1029/WR003i004p00937"}}}, sinteticas);
}
}  // namespace ys
