// YakuSheds · Estadística: métodos inscritos.
#include "../core/registro.h"
#include "distribuciones.h"
#include <set>
namespace ys {
static const Fuente HOSKING90{
    "Hosking, J. R. M. (1990). L-moments: analysis and estimation of distributions using linear combinations of order "
    "statistics. J. R. Stat. Soc. B, 52, 105-124.",
    "10.1111/j.2517-6161.1990.tb01775.x"};
static const Fuente CHOW{"Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.", ""};
static const Fuente COLES{"Coles, S. (2001). An Introduction to Statistical Modeling of Extreme Values. Springer.",
                          "10.1007/978-1-4471-3675-0"};

// Quita los huecos y dice cuántos había.
static Vec sin_huecos(const Vec& x, Resultado& r, size_t minimo, const std::string& campo) {
  Vec y;
  for (double v : x)
    if (!std::isnan(v)) y.push_back(v);
  if (y.size() < x.size())
    r.avisa("nota", "La serie tiene " + std::to_string(x.size() - y.size()) + " huecos. No entran en el cálculo.",
            campo);
  if (y.size() < minimo)
    throw Error("pocos_datos",
                "Hacen falta al menos " + std::to_string(minimo) + " datos y hay " + std::to_string(y.size()) + ".",
                campo);
  return y;
}
// Serie de años y valores: ordena, quita huecos y rechaza años repetidos.
struct Anual {
  Vec t, x;
};
static Anual anual(const Datos& d, const std::string& k, Resultado& r, size_t minimo) {
  std::map<double, double> m;
  int h = 0;
  for (auto& f : d.tabla(k)) {
    if (std::isnan(f[0])) throw Error("dato", "Hay una fila sin año.", k);
    if (std::isnan(f[1])) {
      h++;
      continue;
    }
    if (!m.emplace(f[0], f[1]).second)
      throw Error("anio_repetido", "El año " + cifra(f[0]) + " aparece dos veces. Deje un solo valor por año.", k);
  }
  Anual a;
  for (auto& [t, x] : m) {
    a.t.push_back(t);
    a.x.push_back(x);
  }
  if (h) r.avisa("nota", "La serie tiene " + std::to_string(h) + " años sin dato. No entran en el cálculo.", k);
  if (a.x.size() < minimo)
    throw Error(
        "pocos_datos",
        "Hacen falta al menos " + std::to_string(minimo) + " años con dato y hay " + std::to_string(a.x.size()) + ".",
        k);
  return a;
}

static Resultado descriptiva(const Datos& d, Contexto&) {
  Resultado r;
  Vec x = sin_huecos(d.lista("serie"), r, 4, "serie");
  const double n = x.size(), m = media(x), s = desviacion(x);
  double m4 = 0;
  for (double v : x) m4 += std::pow(v - m, 4) / n;
  Vec l = momentos_L(x);
  r.da("n", "Datos", "", n);
  r.da("media", "Media", "", m);
  r.da("desviacion", "Desviación estándar", "", s);
  r.da("cv", "Coeficiente de variación", "", s / m);
  r.da("asimetria", "Asimetría", "", asimetria(x));
  r.da("curtosis", "Curtosis", "", n * n * n * m4 / ((n - 1) * (n - 2) * (n - 3) * std::pow(s, 4)));
  r.da("minimo", "Mínimo", "", *std::min_element(x.begin(), x.end()));
  r.da("q1", "Primer cuartil", "", cuantil(x, .25));
  r.da("mediana", "Mediana", "", cuantil(x, .5));
  r.da("q3", "Tercer cuartil", "", cuantil(x, .75));
  r.da("maximo", "Máximo", "", *std::max_element(x.begin(), x.end()));
  r.da("l1", "Momento L λ₁", "", l[0]);
  r.da("l2", "Momento L λ₂", "", l[1]);
  r.da("t3", "Asimetría L τ₃", "", l[2] / l[1]);
  r.da("t4", "Curtosis L τ₄", "", l[3] / l[1]);
  r.paso("Media", "x_m = Σx/n", "x_m = " + cifra(m * n, 5) + "/" + cifra(n) + " = " + cifra(m));
  r.paso("Desviación estándar", "s = √(Σ(x − x_m)^2/(n − 1))", "s = " + cifra(s));
  r.paso("Coeficiente de variación", "Cv = s/x_m", "Cv = " + cifra(s) + "/" + cifra(m) + " = " + cifra(s / m, 4));
  r.paso("Momentos L", "λ_2 = 2·b_1 − b_0;  τ_3 = λ_3/λ_2", "λ_2 = " + cifra(l[1], 4) + ";  τ_3 = " + cifra(l[2] / l[1], 4));
  return r;
}

// Cuánto crece la varianza de S cuando cada año se parece al anterior (Hamed, 2009). t: años de cada dato, con sus huecos.
double factor_ar1(const Vec& t, double rho) {
  const int n = t.size();
  if (rho <= 0 || n < 3) return 1;
  rho = std::min(rho, .99);
  std::vector<Vec> R(n, Vec(n));
  for (int i = 0; i < n; i++)
    for (int j = 0; j < n; j++) R[i][j] = std::pow(rho, std::fabs(t[i] - t[j]));
  double s = 0, s0 = 0;
  for (int i = 0; i < n; i++)
    for (int j = i + 1; j < n; j++) {
      const double a = std::sqrt(2 - 2 * R[i][j]);
      const auto &ri = R[i], &rj = R[j];
      for (int k = 0; k < n; k++)
        for (int l = k + 1; l < n; l++) {
          const double q = rj[l] - ri[l] - rj[k] + ri[k];
          if (std::fabs(q) > 1e-12) s += std::asin(std::clamp(q / (a * std::sqrt(2 - 2 * R[k][l])), -1.0, 1.0));
          const int z = (j == l) - (i == l) - (j == k) + (i == k);  // lo mismo sin autocorrelación
          if (z) s0 += std::asin(z / 2.0);
        }
    }
  return s / s0;
}
static Resultado tendencia(const Datos& d, Contexto&) {
  Resultado r;
  Anual a = anual(d, "serie", r, 8);
  const int n = a.x.size();
  double S = 0;
  Vec p;
  for (int i = 0; i < n; i++)
    for (int j = i + 1; j < n; j++) {
      double z = a.x[j] - a.x[i];
      S += (z > 0) - (z < 0);
      p.push_back(z / (a.t[j] - a.t[i]));
    }
  std::map<double, int> c;
  for (double v : a.x) c[v]++;
  double V = n * (n - 1.0) * (2.0 * n + 5);
  for (auto& [v, t] : c) V -= t * (t - 1.0) * (2.0 * t + 5);
  V /= 18;
  if (V <= 0) throw Error("dato", "Todos los valores son iguales: no hay tendencia que probar.", "serie");
  double Z = S == 0 ? 0 : (S - (S > 0 ? 1 : -1)) / std::sqrt(V), pv = 2 * (1 - normal_cdf(std::fabs(Z))),
         al = d.num("significancia") / 100;
  std::sort(p.begin(), p.end());
  double sen = cuantil(p, .5), C = normal_q(1 - al / 2) * std::sqrt(V), N = p.size();
  auto q = [&](double k) {
    k = std::clamp(k, 1.0, N);
    size_t i = (size_t)k;
    double f = k - i;
    return i >= p.size() ? p.back() : p[i - 1] + f * (p[i] - p[i - 1]);
  };
  Recta lr = recta(a.t, a.x);
  double t = lr.b / lr.se_b;
  double m = media(a.x), num = 0, den = 0;
  int pares = 0;
  for (int i = 0; i < n; i++) {
    den += (a.x[i] - m) * (a.x[i] - m);
    if (i && a.t[i] - a.t[i - 1] == 1) {
      num += (a.x[i] - m) * (a.x[i - 1] - m);
      pares++;
    }
  }
  double r1 = pares ? num / pares / (den / n) : NaN;
  r.principal = "sen";
  r.da("s", "S de Mann-Kendall", "", S);
  r.da("z", "Z de Mann-Kendall", "", Z);
  r.da("p", "Probabilidad", "", pv);
  r.da("sen", "Pendiente de Sen", "por año", sen);
  r.da("sen_inf", "Pendiente de Sen, límite inferior", "por año", q((N - C) / 2));
  r.da("sen_sup", "Pendiente de Sen, límite superior", "por año", q((N + C) / 2 + 1));
  r.da("pendiente", "Pendiente de la recta", "por año", lr.b);
  r.da("t", "t de la recta", "", t);
  r.da("p_t", "Probabilidad de t", "", 2 * (1 - t_cdf(std::fabs(t), n - 2)));
  r.da("r1", "Autocorrelación de un año", "", r1);
  // La misma, después de quitar la recta de Sen: si no, la tendencia se confunde con autocorrelación
  double r1d = NaN;
  {
    Vec e(n);
    for (int i = 0; i < n; i++) e[i] = a.x[i] - sen * (a.t[i] - a.t[0]);
    const double me = media(e);
    double nu = 0, de = 0;
    for (int i = 0; i < n; i++) {
      de += (e[i] - me) * (e[i] - me);
      if (i && a.t[i] - a.t[i - 1] == 1) nu += (e[i] - me) * (e[i - 1] - me);
    }
    if (pares && de > 0) r1d = nu / pares / (de / n);
  }
  r.da("r1d", "Autocorrelación de un año, sin la tendencia", "", r1d);
  // Sin el sesgo de las series cortas. Solo cuenta si es positiva
  const double rho = std::isnan(r1d) || n > 300 ? 0 : std::clamp((r1d + 2.0 / n) / (1 - 4.0 / n), 0.0, .99), f = factor_ar1(a.t, rho), Zc = Z / std::sqrt(f), pc = 2 * (1 - normal_cdf(std::fabs(Zc)));
  r.da("rho", "Autocorrelación sin el sesgo de la muestra", "", rho);
  r.da("factor", "Varianza de S, multiplicada por", "", f);
  r.da("z_ar1", "Z con la autocorrelación", "", Zc);
  r.da("p_ar1", "Probabilidad con la autocorrelación", "", pc);
  r.avisa("nota", pc < al ? "Hay tendencia " + std::string(S > 0 ? "creciente" : "decreciente") +
                                " con significancia del " + cifra(100 * al) + " %."
                          : "No se detecta tendencia con significancia del " + cifra(100 * al) + " %.");
  if (std::fabs(r1d) > normal_q(1 - al / 2) / std::sqrt(n))
    r.avisa("aviso", "La serie tiene autocorrelación (r₁ = " + cifra(r1d, 3) +
                         "). Use la probabilidad que la tiene en cuenta: " + cifra(pc, 3) + (pc >= al && pv < al ? ". Sin corregir parecía haber tendencia." : "."));
  if (n < 10) r.avisa("aviso", "Con menos de 10 años la aproximación normal de la prueba es pobre.");
  auto& T = r.tabla("serie", "Serie y tendencia", {{"t", "Año", ""}, {"x", "Valor", ""}, {"sen", "Recta de Sen", ""}});
  double med = cuantil(a.x, .5), mt = cuantil(a.t, .5);
  for (int i = 0; i < n; i++) T.filas.push_back({a.t[i], a.x[i], med + sen * (a.t[i] - mt)});
  r.graficos.push_back({"Serie y pendiente de Sen", "serie", "t", "lineal", {{"x", "puntos"}, {"sen", "linea"}}});
  r.paso("Varianza de S con empates", "V = [n(n−1)(2n+5) − Σ t(t−1)(2t+5)] / 18", "V = " + cifra(V));
  r.paso("Estadístico Z", "Z = (S ∓ 1) / √V", "Z = " + cifra(Z));
  r.paso("Autocorrelación sin sesgo", "ρ = (r₁ + 2/n)/(1 − 4/n), con r₁ sin la tendencia y si es positiva", "ρ = " + cifra(rho, 4) + (n > a.t.back() - a.t.front() ? "" : ", con los años que faltan en su lugar"));
  r.paso("Varianza con autocorrelación", "f = V(S|ρ)/V(S|0);  Zc = Z/√f", "f = " + cifra(f, 4) + ", Zc = " + cifra(Zc, 4));
  return r;
}

static Resultado cambio(const Datos& d, Contexto&) {
  Resultado r;
  Anual a = anual(d, "serie", r, 10);
  const int n = a.x.size();
  double K = 0;
  int k = 0;
  auto sg = [](double v) { return (v > 0) - (v < 0); };
  for (int t = 1; t < n; t++) {
    double U = 0;
    for (int i = 0; i < t; i++)
      for (int j = t; j < n; j++) U += sg(a.x[i] - a.x[j]);
    if (std::fabs(U) > K) {
      K = std::fabs(U);
      k = t;
    }
  }
  double pp = std::min(1.0, 2 * std::exp(-6 * K * K / (std::pow(n, 3) + n * n)));
  if (d.op("corte") == "dado") {
    double y = d.num("anio");
    k = 0;
    while (k < n && a.t[k] < y) k++;
  }
  if (k < 3 || n - k < 3) throw Error("pocos_datos", "Cada tramo necesita al menos 3 años.", "anio");
  Vec A(a.x.begin(), a.x.begin() + k), B(a.x.begin() + k, a.x.end());
  double na = A.size(), nb = B.size(), ma = media(A), mb = media(B), va = std::pow(desviacion(A), 2),
         vb = std::pow(desviacion(B), 2);
  double sp = ((na - 1) * va + (nb - 1) * vb) / (na + nb - 2), t = (ma - mb) / std::sqrt(sp * (1 / na + 1 / nb)),
         ea = va / na, eb = vb / nb, w = (ma - mb) / std::sqrt(ea + eb),
         gw = (ea + eb) * (ea + eb) / (ea * ea / (na - 1) + eb * eb / (nb - 1));
  r.da("anio", "Primer año del segundo tramo", "", a.t[k]);
  r.da("pettitt_k", "K de Pettitt", "", K);
  r.da("pettitt_p", "Probabilidad de Pettitt", "", pp);
  r.da("media_1", "Media antes", "", ma);
  r.da("media_2", "Media después", "", mb);
  r.da("t", "t de Student", "", t);
  r.da("p_t", "Probabilidad de t", "", 2 * (1 - t_cdf(std::fabs(t), na + nb - 2)));
  r.da("welch", "t de Welch", "", w);
  r.da("p_welch", "Probabilidad de Welch", "", 2 * (1 - t_cdf(std::fabs(w), gw)));
  r.da("f", "F de varianzas", "", va / vb);
  r.da("f_inf", "F, límite inferior", "", f_q(.025, na - 1, nb - 1));
  r.da("f_sup", "F, límite superior", "", f_q(.975, na - 1, nb - 1));
  if (d.op("corte") == "pettitt")
    r.avisa("nota",
            "El corte lo eligió la prueba de Pettitt con estos mismos datos: las probabilidades de t y de Welch salen "
            "más bajas de lo real.");
  return r;
}

static Vec maximos(const Datos& d, Resultado& r) {
  Anual a = anual(d, "serie", r, 8);
  if (a.x.size() < 20)
    r.avisa("aviso", "La serie tiene " + std::to_string(a.x.size()) +
                         " años. Con menos de 20 los valores de periodo largo son muy inciertos.");
  return a.x;
}
static Vec periodos(const Datos& d) {
  Vec T;
  for (double t : d.lista("periodos"))
    if (!std::isnan(t)) T.push_back(t);
  return T;
}

static Resultado frecuencia(const Datos& d, Contexto&) {
  Resultado r;
  Vec x = maximos(d, r), T = periodos(d);
  std::string met = d.op("ajuste"), cri = d.op("criterio");
  const double n = x.size();
  struct F {
    const Distribucion* D;
    Vec p;
    double ks, ad, aic, bic;
  };
  std::vector<F> fs;
  std::string no;
  for (auto& D : distribuciones()) {
    try {
      if (std::find(D.metodos.begin(), D.metodos.end(), met) == D.metodos.end()) {
        no += (no.empty() ? "" : ", ") + D.nombre;
        continue;
      }
      F f{&D, D.ajusta(met, x), 0, 0, 0, 0};
      double L = log_verosimilitud(D, f.p, x), k = f.p.size();
      if (!std::isfinite(L)) throw Error("ajuste", "Hay datos fuera del intervalo de la distribución.");
      f.ks = ks_estadistico(D, f.p, x);
      f.ad = ad_estadistico(D, f.p, x);
      f.aic = 2 * k - 2 * L;
      f.bic = k * std::log(n) - 2 * L;
      fs.push_back(f);
    } catch (const Error& e) {
      no += (no.empty() ? "" : ", ") + D.nombre;
    }
  }
  if (fs.empty()) throw Error("ajuste", "Ninguna distribución se pudo ajustar a la serie.", "serie");
  auto v = [&](const F& f) { return cri == "ad" ? f.ad : cri == "ks" ? f.ks : cri == "aic" ? f.aic : f.bic; };
  std::stable_sort(fs.begin(), fs.end(), [&](auto& a, auto& b) { return v(a) < v(b); });
  std::vector<Columna> c{{"lugar", "Lugar", ""},
                         {"ks", "Kolmogórov-Smirnov D", ""},
                         {"ad", "Anderson-Darling A²", ""},
                         {"aic", "AIC", ""},
                         {"bic", "BIC", ""}};
  for (double t : T) c.push_back({"T" + cifra(t), "T = " + cifra(t) + " años", ""});
  auto& tb = r.tabla("comparacion", "Distribuciones, de mejor a peor", c);
  for (size_t i = 0; i < fs.size(); i++) {
    Vec q{(double)i + 1, fs[i].ks, fs[i].ad, fs[i].aic, fs[i].bic};
    for (double t : T) q.push_back(fs[i].D->cuantil(1 - 1 / t, fs[i].p));
    tb.filas.push_back(q);
    tb.rotulos.push_back(fs[i].D->nombre);
  }
  for (size_t i = 0; i < T.size(); i++)
    r.da("T" + cifra(T[i]), "Valor para " + cifra(T[i]) + " años", "", tb.filas[0][5 + i]);
  double lo = INF, hi = -INF;
  size_t im = std::max_element(T.begin(), T.end()) - T.begin();
  for (auto& f : tb.filas) {
    lo = std::min(lo, f[5 + im]);
    hi = std::max(hi, f[5 + im]);
  }
  r.da("dispersion", "Diferencia entre distribuciones, periodo mayor", "%", 100 * (hi - lo) / tb.filas[0][5 + im]);
  static const std::map<std::string, std::string> N{
      {"ad", "Anderson-Darling"}, {"ks", "Kolmogórov-Smirnov"}, {"aic", "AIC"}, {"bic", "BIC"}};
  r.avisa("nota",
          "Primera por " + N.at(cri) + ": " + fs[0].D->nombre + ". Todas las comparaciones usan ese único criterio.");
  if (!no.empty()) r.avisa("nota", "Sin ajuste con este método: " + no + ".");
  if (met != "verosimilitud" && (cri == "aic" || cri == "bic"))
    r.avisa("aviso", "AIC y BIC solo son estrictos con máxima verosimilitud.", "criterio");
  double tm = T[im];
  if (tm > 2 * n)
    r.avisa("aviso",
            "El periodo de " + cifra(tm) + " años pasa del doble de la longitud de la serie (" + cifra(n) +
                " años): es una extrapolación.",
            "periodos");
  auto& G = r.tabla("grafico", "Valor del periodo mayor", {{"i", "Distribución", ""}, {"x", "Valor para " + cifra(tm) + " años", ""}});
  for (size_t i = 0; i < tb.filas.size(); i++) {
    G.filas.push_back({(double)i, tb.filas[i][5 + im]});
    G.rotulos.push_back(tb.rotulos[i]);
  }
  r.graficos.push_back({"Valor de " + cifra(tm) + " años con cada distribución", "grafico", "i", "clases", {{"x", "barras"}}});
  r.principal = "T" + cifra(T[im]);
  r.paso("Criterio", N.at(cri), fs[0].D->nombre + ": " + cifra(v(fs[0])));
  return r;
}

static Resultado ajuste(const Datos& d, Contexto& ctx) {
  Resultado r;
  Vec x = maximos(d, r), T = periodos(d);
  const std::string cual = d.op("distribucion");
  const Distribucion& D = distribucion(cual);
  std::string met = d.op("ajuste");
  const int n = x.size(), B = d.ent("remuestreos");
  Vec p = D.ajusta(met, x);
  double ks = ks_estadistico(D, p, x), ad = ad_estadistico(D, p, x), nc = d.num("confianza") / 100;
  Azar g(ctx.semilla);
  std::vector<Vec> Q(T.size());
  int mk = 0, ma = 0, ok = 0, mal = 0;
  for (int b = 0; b < B; b++) {
    if (b % 20 == 0) ctx.informa((double)b / B);
    Vec y(n);
    for (double& v : y) v = D.cuantil(g.u(), p);
    try {
      Vec q = D.ajusta(met, y);
      double k = ks_estadistico(D, q, y), a = ad_estadistico(D, q, y);
      for (size_t i = 0; i < T.size(); i++) Q[i].push_back(D.cuantil(1 - 1 / T[i], q));
      mk += k >= ks;
      ma += a >= ad;
      ok++;
    } catch (const std::exception&) {
      mal++;
    }
  }
  if (mal > B / 20)
    r.avisa("aviso", std::to_string(mal) + " de " + std::to_string(B) + " remuestreos no se pudieron ajustar.");
  for (size_t i = 0; i < p.size(); i++) r.da("par" + std::to_string(i + 1), D.parametros[i], "", p[i]);
  r.da("ks", "Kolmogórov-Smirnov D", "", ks);
  r.da("ad", "Anderson-Darling A²", "", ad);
  if (Vec c = chi_estadistico(D, p, x); std::isnan(c[0]))
    r.avisa("nota", "La serie es corta para la prueba de chi cuadrado.");
  else {
    r.da("chi", "Chi cuadrado", "", c[0]);
    r.da("p_chi", "Probabilidad de chi cuadrado", "", chi2_sf(c[0], c[1]));
    r.paso("Chi cuadrado", "Clases de igual probabilidad", cifra(c[2]) + " clases, " + cifra(c[1]) + " grados de libertad");
  }
  double L = log_verosimilitud(D, p, x);
  if (!std::isfinite(L)) r.avisa("aviso", "Hay datos fuera del intervalo de la distribución ajustada: no la use con esta serie.");
  r.da("aic", "AIC", "", 2.0 * p.size() - 2 * L);
  r.da("bic", "BIC", "", p.size() * std::log(n) - 2 * L);
  if (ok) {
    double pk = (mk + 1.0) / (ok + 1), pa = (ma + 1.0) / (ok + 1);
    r.da("p_ks", "Probabilidad de K-S (remuestreo)", "", pk);
    r.da("p_ad", "Probabilidad de A-D (remuestreo)", "", pa);
    if (std::min(pk, pa) < .05)
      r.avisa("grave",
              "La serie no se parece a esta distribución (probabilidad menor que 0.05). Compare con otras antes de "
              "adoptar un valor.");
  }
  auto& t = r.tabla(
      "cuantiles", "Valores por periodo de retorno",
      {{"T", "Periodo", "años"}, {"x", "Valor", ""}, {"inf", "Límite inferior", ""}, {"sup", "Límite superior", ""}});
  for (size_t i = 0; i < T.size(); i++) {
    double v = D.cuantil(1 - 1 / T[i], p);
    t.filas.push_back({T[i], v, ok ? cuantil(Q[i], (1 - nc) / 2) : NaN, ok ? cuantil(Q[i], (1 + nc) / 2) : NaN});
    r.da("T" + cifra(T[i]), "Valor para " + cifra(T[i]) + " años", "", v);
  }
  auto& c = r.tabla("curva", "Curva y datos",
                    {{"T", "Periodo", "años"},
                     {"curva", "Curva ajustada", ""},
                     {"dato", "Datos", ""},
                     {"inf", "Límite inferior", ""},
                     {"sup", "Límite superior", ""}});
  double tm = std::max(*std::max_element(T.begin(), T.end()), n + 1.0);
  for (int i = 0; i <= 60; i++) {
    double y0 = -std::log(std::log(1.01 / .01)), y1 = -std::log(-std::log(1 - 1 / tm)), y = y0 + (y1 - y0) * i / 60,
           q = std::exp(-std::exp(-y));
    c.filas.push_back({1 / (1 - q), D.cuantil(q, p), NaN, NaN, NaN});
  }
  Vec z = x;
  std::sort(z.begin(), z.end());
  for (int i = 0; i < n; i++) c.filas.push_back({(n + 0.2) / (n - i - 0.4), NaN, z[i], NaN, NaN});
  for (auto& f : t.filas) c.filas.push_back({f[0], NaN, NaN, f[2], f[3]});
  std::sort(c.filas.begin(), c.filas.end(), [](auto& a, auto& b) { return a[0] < b[0]; });
  r.graficos.push_back({D.nombre + ", " + std::to_string(n) + " años",
                        "curva",
                        "T",
                        "gumbel",
                        {{"curva", "linea"}, {"inf", "banda_inf"}, {"sup", "banda_sup"}, {"dato", "puntos"}}});
  if (tm > 2 * n && tm > n + 1)
    r.avisa("aviso",
            "El periodo de " + cifra(tm) + " años pasa del doble de la longitud de la serie (" + std::to_string(n) +
                " años): es una extrapolación.",
            "periodos");
  r.principal = "T" + cifra(*std::max_element(T.begin(), T.end()));
  r.paso("Posición de los datos en el gráfico", "T = (n + 0.2) / (m − 0.4), Cunnane");
  r.paso("Banda de confianza",
         "Remuestreo paramétrico: se generan series de la distribución ajustada y se vuelven a ajustar",
         std::to_string(B) + " series, semilla " + std::to_string(ctx.semilla));
  return r;
}

static Resultado desempeno(const Datos& d, Contexto&) {
  Resultado r;
  Vec o, s;
  int h = 0;
  for (auto& f : d.tabla("series")) {
    if (std::isnan(f[0]) || std::isnan(f[1])) {
      h++;
      continue;
    }
    o.push_back(f[0]);
    s.push_back(f[1]);
  }
  if (o.size() < 5) throw Error("pocos_datos", "Hacen falta al menos 5 pares completos.", "series");
  if (h) r.avisa("nota", std::to_string(h) + " filas sin observado o sin simulado. No entran en el cálculo.", "series");
  const double n = o.size(), mo = media(o), ms = media(s), so = desviacion(o, 0), ss = desviacion(s, 0);
  if (so == 0) throw Error("dato", "La serie observada no cambia.", "series");
  double e2 = 0, ea = 0, cv = 0;
  for (size_t i = 0; i < o.size(); i++) {
    e2 += std::pow(o[i] - s[i], 2);
    ea += std::fabs(o[i] - s[i]);
    cv += (o[i] - mo) * (s[i] - ms) / n;
  }
  double rr = ss > 0 ? cv / so / ss : NaN, a = ss / so, b = ms / mo, g = (ss / ms) / (so / mo), rm = std::sqrt(e2 / n),
         pb = 100 * (suma(o) - suma(s)) / suma(o);
  r.da("nse", "Nash-Sutcliffe (NSE)", "", 1 - e2 / (n * so * so));
  r.da("kge", "Kling-Gupta 2009 (KGE)", "",
       1 - std::sqrt(std::pow(rr - 1, 2) + std::pow(a - 1, 2) + std::pow(b - 1, 2)));
  r.da("kge2012", "Kling-Gupta 2012 (KGE')", "",
       1 - std::sqrt(std::pow(rr - 1, 2) + std::pow(g - 1, 2) + std::pow(b - 1, 2)));
  r.da("r2", "Coeficiente de determinación R²", "", rr * rr);
  r.da("rmse", "RMSE", "", rm);
  r.da("mae", "MAE", "", ea / n);
  r.da("pbias", "PBIAS", "%", pb);
  r.da("rsr", "RSR", "", rm / so);
  r.paso("Nash y Sutcliffe", "NSE = 1 − Σ(O − S)^2/Σ(O − O_m)^2", "NSE = 1 − " + cifra(e2, 4) + "/" + cifra(n * so * so, 4) + " = " + cifra(1 - e2 / (n * so * so), 4));
  r.paso("Partes del KGE", "r = correlación;  α = σ_S/σ_O;  β = S_m/O_m", "r = " + cifra(rr, 4) + ";  α = " + cifra(a, 4) + ";  β = " + cifra(b, 4));
  r.paso("Kling y Gupta", "KGE = 1 − √((r − 1)^2 + (α − 1)^2 + (β − 1)^2)", "KGE = " + cifra(1 - std::sqrt(std::pow(rr - 1, 2) + std::pow(a - 1, 2) + std::pow(b - 1, 2)), 4));
  r.paso("Sesgo", "PBIAS = 100·Σ(O − S)/ΣO", "PBIAS = " + cifra(pb, 4) + " %");
  r.avisa("nota", pb > 0   ? "PBIAS positivo: el modelo da menos agua que la observada."
                  : pb < 0 ? "PBIAS negativo: el modelo da más agua que la observada."
                           : "PBIAS cero: el volumen coincide.");
  return r;
}

static Resultado riesgo(const Datos& d, Contexto&) {
  Resultado r;
  double n = d.num("vida");
  if (d.op("buscar") == "riesgo") {
    double T = d.num("T");
    r.da("riesgo", "Riesgo de falla", "%", 100 * (1 - std::pow(1 - 1 / T, n)));
    r.paso("Riesgo", "R = 1 − (1 − 1/T)^n", "R = 1 − (1 − 1/" + cifra(T) + ")^" + cifra(n) + " = " + cifra(100 * (1 - std::pow(1 - 1 / T, n)), 4) + " %");
  } else {
    double R = d.num("riesgo") / 100;
    r.da("T", "Periodo de retorno", "años", 1 / (1 - std::pow(1 - R, 1 / n)));
    r.paso("Periodo", "T = 1/(1 − (1 − R)^(1/n))", "T = 1/(1 − (1 − " + cifra(R) + ")^(1/" + cifra(n) + ")) = " + cifra(1 / (1 - std::pow(1 - R, 1 / n)), 4) + " años");
  }
  return r;
}

static Resultado regresion(const Datos& d, Contexto&) {
  Resultado r;
  Vec x, y;
  for (auto& f : d.tabla("datos"))
    if (!std::isnan(f[0]) && !std::isnan(f[1])) {
      x.push_back(f[0]);
      y.push_back(f[1]);
    }
  if (x.size() < 3) throw Error("pocos_datos", "Hacen falta al menos 3 pares.", "datos");
  std::string f = d.op("forma");
  Vec X = x, Y = y;
  auto ln = [](Vec& v) {
    for (double& q : v) {
      if (q <= 0) throw Error("dato", "Esta forma pide valores mayores que cero.", "datos");
      q = std::log(q);
    }
  };
  if (f == "potencial") {
    ln(X);
    ln(Y);
  } else if (f == "exponencial")
    ln(Y);
  else if (f == "logaritmica")
    ln(X);
  if (f == "reciproca" || f == "hiperbolica" || f == "saturacion")
    for (size_t i = 0; i < x.size(); i++) {
      if ((f != "hiperbolica" && x[i] == 0) || (f != "reciproca" && y[i] == 0)) throw Error("dato", "Esta forma no admite ceros.", "datos");
      X[i] = f == "hiperbolica" ? x[i] : 1 / x[i], Y[i] = f == "reciproca" ? y[i] : 1 / y[i];
    }
  // El polinomio se ajusta con x centrada y a escala, y después se pasa a potencias de x
  const int gr = f == "polinomio" ? d.ent("grado") : 0;
  Vec co(gr + 1, 0);
  if (gr) {
    if ((int)x.size() < gr + 2) throw Error("pocos_datos", "Un polinomio de grado " + std::to_string(gr) + " pide al menos " + std::to_string(gr + 2) + " pares.", "datos");
    const double m = media(x), s = desviacion(x);
    std::vector<Vec> Z;
    for (double v : x) {
      Vec q{1};
      for (int k = 1; k <= gr; k++) q.push_back(q.back() * (v - m) / s);
      Z.push_back(q);
    }
    const Vec b = minimos_cuadrados(Z, y);
    Vec p{1};  // ((x − m)/s)^k como polinomio en x
    for (int k = 0; k <= gr; k++) {
      for (size_t j = 0; j < p.size(); j++) co[j] += b[k] * p[j];
      Vec q(p.size() + 1, 0);
      for (size_t j = 0; j < p.size(); j++) q[j] -= p[j] * m / s, q[j + 1] += p[j] / s;
      p = q;
    }
  }
  Recta l = recta(X, Y);
  double a = f == "potencial" || f == "exponencial" ? std::exp(l.a) : l.a;
  if (f == "saturacion") std::swap(a, l.b);  // 1/y = a·(1/x) + b
  auto E = [&](double q) {
    if (gr) {
      double s = 0;
      for (int k = gr; k >= 0; k--) s = s * q + co[k];
      return s;
    }
    if (f == "reciproca") return a + l.b / q;
    if (f == "hiperbolica") return 1 / (a + l.b * q);
    if (f == "saturacion") return q / (a + l.b * q);
    return f == "lineal"        ? a + l.b * q
           : f == "potencial"   ? a * std::pow(q, l.b)
           : f == "exponencial" ? a * std::exp(l.b * q)
                                : a + l.b * std::log(q);
  };
  double e = 0, v = 0, my = media(y);
  for (size_t i = 0; i < x.size(); i++) {
    e += std::pow(y[i] - E(x[i]), 2);
    v += std::pow(y[i] - my, 2);
  }
  if (gr)
    for (int k = 0; k <= gr; k++) r.da("c" + std::to_string(k), "Coeficiente de x" + std::string(k == 0 ? "⁰" : k == 1 ? "" : k == 2 ? "²" : k == 3 ? "³" : k == 4 ? "⁴" : "⁵"), "", co[k]);
  else {
    r.da("a", "Coeficiente a", "", a);
    r.da("b", "Coeficiente b", "", l.b);
    r.da("r2_ajuste", "R² del ajuste lineal", "", l.r2);
  }
  if (gr > 3) r.avisa("aviso", "Un polinomio de grado alto oscila entre los datos y se dispara fuera de ellos.", "grado");
  r.da("r2", "R² en las unidades de los datos", "", 1 - e / v);
  if (f == "potencial" || f == "exponencial")
    r.avisa("nota",
            "Se ajusta en logaritmos: la curva pasa por la media de los logaritmos y tiende a dar valores algo bajos.");
  auto& t = r.tabla("ajuste", "Datos y ajuste", {{"x", "x", ""}, {"y", "Dato", ""}, {"e", "Ajuste", ""}});
  std::vector<size_t> o(x.size());
  std::iota(o.begin(), o.end(), 0);
  std::sort(o.begin(), o.end(), [&](size_t p, size_t q) { return x[p] < x[q]; });
  for (size_t i : o) t.filas.push_back({x[i], y[i], E(x[i])});
  r.graficos.push_back({"Datos y ajuste", "ajuste", "x", "lineal", {{"y", "puntos"}, {"e", "linea"}}});
  return r;
}

void inscribe_statistics(Registro& R) {
  const std::vector<Vec> MAX{{1987, 24.1}, {1988, 18.3}, {1989, 30.2}, {1990, 22.5}, {1991, 27.8}, {1992, 19.9},
                             {1993, 33.1}, {1994, 25.6}, {1995, 21.4}, {1996, 28.7}, {1997, 26.2}, {1998, 35.4},
                             {1999, 23.3}, {2000, 29.1}, {2001, 31.6}, {2002, 20.7}, {2003, 24.9}, {2004, 22.2},
                             {2005, 27.1}, {2006, 25.0}, {2007, 32.5}, {2008, 23.9}};
  const std::vector<Columna> AV{{"anio", "Año", ""}, {"valor", "Valor", ""}};
  const std::vector<Opcion> AJ{
      {"momentos_l", "Momentos L"}, {"momentos", "Momentos"}, {"verosimilitud", "Máxima verosimilitud"}};
  std::vector<Opcion> DI;
  for (auto& x : distribuciones()) DI.push_back({x.id, x.nombre});
  Vec SM;
  for (auto& f : MAX) SM.push_back(f[1]);
  R.inscribe({"est.descriptiva",
              "Estadística descriptiva",
              "Estadística",
              "Series",
              "Resume una serie: centro, dispersión, forma y momentos L.",
              "s² = Σ(x − x̄)² / (n − 1);  λ₂ = 2b₁ − b₀",
              {lista("serie", "Serie", "", SM)},
              {"Los datos pertenecen a una misma población."},
              {"La curtosis y τ₄ son inestables con menos de 30 datos."},
              {HOSKING90, CHOW}},
             descriptiva);
  R.inscribe(
      {"est.tendencia",
       "Tendencia: Mann-Kendall y Sen",
       "Estadística",
       "Series",
       "Prueba si una serie anual sube o baja y mide cuánto cambia por año.",
       "Z = (S ∓ 1)/√V;  pendiente de Sen = mediana[(xⱼ − xᵢ)/(tⱼ − tᵢ)]",
       {tabla("serie", "Serie anual", AV, MAX),
        numero("significancia", "Nivel de significancia", "%", 5, 0.1, 30).usual()},
       {"Cada año se parece al anterior como en un proceso AR(1), o no se parece."},
       {"Sin corregir la autocorrelación, la prueba ve tendencia más veces de las debidas. Se dan las dos probabilidades.",
        "La aproximación normal pide 10 años o más."},
       {{"Mann, H. B. (1945). Nonparametric tests against trend. Econometrica, 13, 245-259.", ""},
        {"Hamed, K. H. (2009). Exact distribution of the Mann-Kendall trend test statistic for persistent data. J. Hydrol., 365, 86-94.", "10.1016/j.jhydrol.2008.11.024"},
        {"Sen, P. K. (1968). Estimates of the regression coefficient based on Kendall's tau. J. Am. Stat. Assoc., 63, "
         "1379-1389.",
         ""}}},
      tendencia);
  R.inscribe(
      {"est.cambio",
       "Cambio brusco: Pettitt, t, Welch y F",
       "Estadística",
       "Series",
       "Busca el año en que cambia la media y compara los dos tramos.",
       "K = máx|Σᵢ≤ₜ Σⱼ>ₜ sgn(xᵢ − xⱼ)|;  p ≈ 2·exp[−6K²/(n³ + n²)]",
       {tabla("serie", "Serie anual", AV, MAX),
        opcion("corte", "Año de corte", {{"pettitt", "Lo busca Pettitt"}, {"dado", "Lo indico yo"}}),
        entero("anio", "Primer año del segundo tramo", "", 1998, 1500, 2300).si("corte=dado")},
       {"Los años son independientes entre sí."},
       {"Cada tramo necesita al menos 3 años.", "La probabilidad de Pettitt es aproximada; vale para p menor que 0.5."},
       {{"Pettitt, A. N. (1979). A non-parametric approach to the change-point problem. Applied Statistics, 28, "
         "126-135.",
         "10.2307/2346729"},
        CHOW}},
      cambio);
  R.inscribe({"est.frecuencia",
              "Análisis de frecuencia: comparar distribuciones",
              "Estadística",
              "Frecuencia",
              "Ajusta doce distribuciones a los máximos anuales y las ordena con un solo criterio.",
              "A² = −n − (1/n) Σ(2i − 1)[ln Fᵢ + ln(1 − Fₙ₊₁₋ᵢ)];  AIC = 2k − 2 ln L",
              {tabla("serie", "Máximos anuales", AV, MAX), opcion("ajuste", "Método de ajuste", AJ),
               opcion("criterio", "Criterio para ordenar",
                      {{"ad", "Anderson-Darling"}, {"ks", "Kolmogórov-Smirnov"}, {"aic", "AIC"}, {"bic", "BIC"}}),
               lista("periodos", "Periodos de retorno", "años", {2, 5, 10, 25, 50, 100}, 1.01, 100000).usual()},
              {"Los máximos son independientes y de la misma población.",
               "No hay tendencia ni cambio brusco: pruébelo antes."},
              {"El primer lugar no prueba que la distribución sea la verdadera.",
               "Más allá del doble de la longitud de la serie el valor es una extrapolación.",
               "Pearson III, Log-Pearson III, Pareto y la logística generalizada no se ajustan por verosimilitud."},
              {HOSKING90, COLES, CHOW}},
             frecuencia);
  R.inscribe({"est.ajuste",
              "Análisis de frecuencia: una distribución con banda",
              "Estadística",
              "Frecuencia",
              "Ajusta la distribución elegida, da el valor por periodo de retorno con su banda y prueba si la serie se "
              "le parece.",
              "x(T) = F⁻¹(1 − 1/T)",
              {tabla("serie", "Máximos anuales", AV, MAX), opcion("distribucion", "Distribución", DI, "gumbel"),
               opcion("ajuste", "Método de ajuste", AJ),
               lista("periodos", "Periodos de retorno", "años", {2, 5, 10, 25, 50, 100}, 1.01, 100000).usual(),
               numero("confianza", "Confianza de la banda", "%", 90, 50, 99.9).usual(),
               entero("remuestreos", "Remuestreos", "", 1000, 0, 100000).usual()},
              {"Los máximos son independientes y de la misma población."},
              {"La banda solo recoge el error de muestreo, no el de elegir mal la distribución.",
               "Pearson III, Log-Pearson III, Pareto y la logística generalizada no se ajustan por verosimilitud."},
              {HOSKING90,
               COLES,
               {"Efron, B. y Tibshirani, R. J. (1993). An Introduction to the Bootstrap. Chapman & Hall.", ""}}},
             ajuste);
  R.inscribe({"est.desempeno",
              "Bondad de un modelo: NSE, KGE, PBIAS y otros",
              "Estadística",
              "Modelos",
              "Compara una serie simulada con la observada.",
              "NSE = 1 − Σ(O − S)²/Σ(O − Ō)²;  PBIAS = 100·Σ(O − S)/ΣO",
              {tabla("series", "Observado y simulado", {{"o", "Observado", ""}, {"s", "Simulado", ""}},
                     {{12, 11}, {15, 15.5}, {22, 19}, {35, 31}, {28, 30}, {18, 19}, {14, 13}, {11, 11.5}})},
              {"Las dos series están alineadas en el tiempo."},
              {"NSE y RMSE pesan sobre todo los caudales altos.",
               "PBIAS positivo significa que el modelo da menos agua (signo de Moriasi y otros, 2007)."},
              {{"Nash, J. E. y Sutcliffe, J. V. (1970). River flow forecasting through conceptual models, part I. J. "
                "Hydrol., 10, 282-290.",
                "10.1016/0022-1694(70)90255-6"},
               {"Moriasi, D. N. y otros (2007). Model evaluation guidelines for systematic quantification of accuracy "
                "in watershed simulations. Trans. ASABE, 50, 885-900.",
                "10.13031/2013.23153"},
               {"Gupta, H. V. y otros (2009). Decomposition of the mean squared error and NSE performance criteria. J. "
                "Hydrol., 377, 80-91.",
                "10.1016/j.jhydrol.2009.08.003"},
               {"Kling, H., Fuchs, M. y Paulin, M. (2012). Runoff conditions in the upper Danube basin under an "
                "ensemble of climate change scenarios. J. Hydrol., 424-425, 264-277.",
                "10.1016/j.jhydrol.2012.01.011"}}},
             desempeno);
  R.inscribe({"est.riesgo",
              "Riesgo de falla y periodo de retorno",
              "Estadística",
              "Frecuencia",
              "Relaciona el periodo de retorno, la vida útil y el riesgo de que el valor se supere al menos una vez.",
              "R = 1 − (1 − 1/T)ⁿ",
              {opcion("buscar", "Qué se busca", {{"riesgo", "El riesgo"}, {"periodo", "El periodo de retorno"}}),
               numero("vida", "Vida útil", "años", 50, 1, 10000),
               numero("T", "Periodo de retorno", "años", 100, 1.001, 1e6).si("buscar=riesgo"),
               numero("riesgo", "Riesgo admitido", "%", 25, 0.001, 99.999).si("buscar=periodo")},
              {"Cada año es independiente y con la misma probabilidad."},
              {"No sirve si el clima o la cuenca cambian durante la vida útil."},
              {CHOW}},
             riesgo);
  R.inscribe({"est.regresion",
              "Regresión simple",
              "Estadística",
              "Series",
              "Ajusta una recta, seis curvas o un polinomio por mínimos cuadrados.",
              "y = a + b·x;  a·xᵇ;  a·eᵇˣ;  a + b·ln x;  a + b/x;  1/(a + b·x);  x/(a + b·x);  Σ cₖxᵏ",
              {tabla("datos", "Datos", {{"x", "x", ""}, {"y", "y", ""}},
                     {{0.4, 1.2}, {0.7, 3.9}, {1.1, 10.4}, {1.5, 20.3}, {2.0, 38.1}, {2.6, 66.9}}),
               opcion("forma", "Forma",
                      {{"lineal", "Recta"},
                       {"potencial", "Potencial"},
                       {"exponencial", "Exponencial"},
                       {"logaritmica", "Logarítmica"},
                       {"reciproca", "Recíproca"},
                       {"hiperbolica", "Hiperbólica"},
                       {"saturacion", "Saturación"},
                       {"polinomio", "Polinomio"}},
                      "potencial"),
               entero("grado", "Grado del polinomio", "", 2, 2, 5).si("forma=polinomio")},
              {"El error está en y, no en x."},
              {"No extrapole fuera del intervalo de los datos."},
              {CHOW}},
             regresion);
}
}  // namespace ys
