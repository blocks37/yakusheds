// YakuSheds · Extremos: series sobre umbral, análisis regional y análisis que cambia con el tiempo.
#include "../core/registro.h"
#include "../data/fechas.h"
#include "distribuciones.h"
namespace ys {
static const std::string M = "Estadística", G = "Frecuencia";
static const Fuente HW{"Hosking, J. R. M. y Wallis, J. R. (1997). Regional Frequency Analysis: An Approach Based on L-Moments. Cambridge University Press.", "10.1017/CBO9780511529443"},
    COLES{"Coles, S. (2001). An Introduction to Statistical Modeling of Extreme Values. Springer.", "10.1007/978-1-4471-3675-0"};

// ---------- Series sobre umbral
// Una crecida termina cuando pasan `sep` días sin superar el umbral. Dos seguidas son una sola si entre sus picos
// el valor no baja de `caida` veces el pico menor. Se compara siempre con el pico, no con el primer día sobre el umbral.
static std::vector<std::pair<int, double>> picos(const Vec& x, double u, int sep, double caida) {
  std::vector<std::pair<int, double>> P;
  int ultimo = -1;
  for (int i = 0; i < (int)x.size(); i++) {
    if (std::isnan(x[i]) || x[i] <= u) continue;
    if (P.empty() || i - ultimo > sep)
      P.push_back({i, x[i]});
    else if (x[i] > P.back().second)
      P.back() = {i, x[i]};
    ultimo = i;
  }
  for (size_t k = 0; k + 1 < P.size();) {
    double m = INF;
    for (int i = P[k].first; i <= P[k + 1].first; i++)
      if (!std::isnan(x[i])) m = std::min(m, x[i]);
    if (m < caida * std::min(P[k].second, P[k + 1].second)) {
      k++;
      continue;
    }
    if (P[k + 1].second > P[k].second) P[k] = P[k + 1];
    P.erase(P.begin() + k + 1);
    if (k) k--;  // el pico cambió: se mira otra vez contra el anterior
  }
  return P;
}
// Pareto con la posición fija en el umbral; e: excesos
static Vec gpa2(const Vec& e, bool mv) {
  Vec l = momentos_L(e);
  double k = l[0] / l[1] - 2, a = (1 + k) * l[0];
  if (!mv) return {0, a, k};
  auto nl = [&](const Vec& q) {
    Vec p{0, std::exp(q[0]), q[1]};
    if (std::fabs(q[1]) > .95) return 1e10;
    double s = 0;
    for (double v : e) s -= gpa_lp(v, p);
    return std::isfinite(s) ? s : 1e10;
  };
  Vec b;
  double fb = INF;
  for (double k0 : {k, 0.0, -.1}) {
    Vec q = simplex(nl, {std::log(std::max(a, 1e-9)), std::clamp(k0, -.9, .9)}, {.1, .05}, 4000, 1e-14);
    q = simplex(nl, q, {.02, .01}, 4000, 1e-15);
    if (double f = nl(q); f < fb) fb = f, b = q;
  }
  if (fb >= 1e9) throw Error("ajuste", "La máxima verosimilitud no converge. Pruebe con momentos L.");
  return {0, std::exp(b[0]), b[1]};
}
static Resultado pot(const Datos& d, Contexto& ctx) {
  Resultado r;
  Vec x = d.lista("serie"), T = d.lista("periodos");
  const int ini = d.ent("inicio"), sep = d.ent("separacion");
  const double caida = d.num("caida") / 100;
  if (!fecha_valida(ini)) throw Error("dato", "La fecha de inicio va como AAAAMMDD, por ejemplo 20100101.", "inicio");
  size_t n = 0;
  Vec v;
  for (double q : x)
    if (!std::isnan(q)) n++, v.push_back(q);
  const double A = n / 365.25;
  if (A < 5) throw Error("pocos_datos", "Hacen falta al menos 5 años de datos diarios.", "serie");
  double u;
  if (d.tiene("umbral"))
    u = d.num("umbral");
  else {  // el umbral que deja unos tres picos por año
    double a = cuantil(v, .5), b = *std::max_element(v.begin(), v.end());
    for (int i = 0; i < 60; i++) {
      double m = (a + b) / 2;
      (picos(x, m, sep, caida).size() > 3 * A ? a : b) = m;
    }
    u = b;
  }
  auto P = picos(x, u, sep, caida);
  if (P.size() < 15) throw Error("pocos_datos", "Con ese umbral quedan " + std::to_string(P.size()) + " picos y hacen falta al menos 15. Bájelo.", "umbral");
  Vec e;
  for (auto& p : P) e.push_back(p.second - u);
  const bool mv = d.op("ajuste") == "verosimilitud";
  Vec p = gpa2(e, mv);
  const double lam = P.size() / A;
  auto nivel = [&](const Vec& q, double l, double t) { return u + gpa_cu(1 - 1 / (l * t), q); };
  r.da("umbral", "Umbral", "", u);
  r.da("picos", "Picos independientes", "", P.size());
  r.da("tasa", "Picos por año", "", lam);
  r.da("alfa", "Escala α", "", p[1]);
  r.da("k", "Forma k", "", p[2]);
  const int B = d.ent("remuestreos");
  Azar g(ctx.semilla);
  std::vector<Vec> Q(T.size());
  for (int b = 0; b < B; b++) {
    if (b % 20 == 0) ctx.informa((double)b / B);
    int m = 0;  // número de picos: Poisson
    double L = P.size(), s = 0;
    while ((s -= std::log(g.u())) < L) m++;
    if (m < 8) continue;
    Vec y(m);
    for (double& w : y) w = gpa_cu(g.u(), p);
    try {
      Vec q = gpa2(y, mv);
      for (size_t i = 0; i < T.size(); i++) Q[i].push_back(nivel(q, m / A, T[i]));
    } catch (const Error&) {
    }
  }
  auto& t = r.tabla("cuantiles", "Valores por periodo de retorno", {{"T", "Periodo", "años"}, {"x", "Valor", ""}, {"inf", "Límite inferior, 90 %", ""}, {"sup", "Límite superior, 90 %", ""}});
  for (size_t i = 0; i < T.size(); i++) {
    double w = lam * T[i] > 1 ? nivel(p, lam, T[i]) : NaN;
    t.filas.push_back({T[i], w, Q[i].size() > 20 ? cuantil(Q[i], .05) : NaN, Q[i].size() > 20 ? cuantil(Q[i], .95) : NaN});
    r.da("T" + cifra(T[i]), "Valor para " + cifra(T[i]) + " años", "", w);
  }
  auto& c = r.tabla("curva", "Curva y picos", {{"T", "Periodo", "años"}, {"curva", "Curva ajustada", ""}, {"dato", "Picos", ""}, {"inf", "Límite inferior", ""}, {"sup", "Límite superior", ""}});
  const double tm = std::max(*std::max_element(T.begin(), T.end()), A + 1);
  for (int i = 0; i <= 60; i++) {
    double q = std::exp(std::log(1.05 / lam) + (std::log(tm) - std::log(1.05 / lam)) * i / 60);
    c.filas.push_back({q, nivel(p, lam, q), NaN, NaN, NaN});
  }
  Vec z = e;
  std::sort(z.begin(), z.end());
  for (size_t i = 0; i < z.size(); i++) c.filas.push_back({(z.size() + .12) / (z.size() - i - .44) / lam, NaN, z[i] + u, NaN, NaN});
  for (auto& f : t.filas) c.filas.push_back({f[0], NaN, NaN, f[2], f[3]});
  std::sort(c.filas.begin(), c.filas.end(), [](auto& a, auto& b) { return a[0] < b[0]; });
  r.graficos.push_back({"Pareto generalizada, " + std::to_string(P.size()) + " picos", "curva", "T", "log", {{"curva", "linea"}, {"inf", "banda_inf"}, {"sup", "banda_sup"}, {"dato", "puntos"}}});
  // ¿El umbral es estable?
  auto& W = r.tabla("umbrales", "Qué pasa con otros umbrales", {{"u", "Umbral", ""}, {"n", "Picos", ""}, {"exceso", "Exceso medio", ""}, {"k", "Forma k", ""}, {"escala", "Escala modificada", ""}});
  const double u0 = cuantil(v, .5), u1 = cuantil(e, .75) + u;
  for (int i = 0; i <= 24; i++) {
    double w = std::max(u0, u - (u1 - u)) + (u1 - std::max(u0, u - (u1 - u))) * i / 24;
    auto R = picos(x, w, sep, caida);
    if (R.size() < 12) break;
    Vec y;
    for (auto& q : R) y.push_back(q.second - w);
    Vec q = gpa2(y, false);
    W.filas.push_back({w, (double)R.size(), media(y), q[2], q[1] + q[2] * w});
  }
  r.graficos.push_back({"Exceso medio según el umbral", "umbrales", "u", "lineal", {{"exceso", "linea"}, {"k", "linea2"}}});
  auto& S = r.tabla("picos", "Picos usados", {{"f", "Fecha", ""}, {"x", "Valor", ""}});
  const long z0 = dia_corrido(ini / 10000, ini / 100 % 100, ini % 100);
  for (auto& q : P) {
    Fecha f = fecha(z0 + q.first);
    S.filas.push_back({f.a * 1e4 + f.m * 100 + f.d, q.second});
  }
  if (lam < 1) r.avisa("aviso", "Queda menos de un pico por año: con máximos anuales se aprovecha más la serie.", "umbral");
  if (lam > 5) r.avisa("aviso", "Hay más de 5 picos por año: es difícil que sean independientes. Suba el umbral o la separación.", "umbral");
  if (p[2] < -.33) r.avisa("aviso", "La cola es muy pesada (k menor que −0.33): los periodos largos son muy inciertos.");
  if (tm > 2 * A) r.avisa("aviso", "El periodo mayor pasa del doble de la longitud de la serie: es una extrapolación.", "periodos");
  r.principal = "T" + cifra(*std::max_element(T.begin(), T.end()));
  r.paso("Crecidas independientes", "Al menos " + std::to_string(sep) + " días seguidos bajo el umbral, y entre los dos picos baja a menos del " + cifra(100 * caida) + " % del menor; de cada crecida queda el pico");
  r.paso("Nivel de retorno", "x(T) = u + (α/k)[1 − (λT)^(−k)]", "u = " + cifra(u) + ", α = " + cifra(p[1]) + ", k = " + cifra(p[2]) + ", λ = " + cifra(lam));
  return r;
}

// ---------- Regional: Hosking y Wallis
// Kappa de cuatro parámetros con λ1 = 1: {ξ, α, k, h}
static bool razones_kappa(double k, double h, double& l2, double& t3, double& t4, double& g1) {
  double g[5];
  for (int r = 1; r <= 4; r++) {
    if (h > 1e-6)
      g[r] = std::exp(std::log(r) + std::lgamma(1 + k) + std::lgamma(r / h) - (1 + k) * std::log(h) - std::lgamma(1 + k + r / h));
    else if (h < -1e-6) {
      if (-k - r / h <= 0) return false;
      g[r] = std::exp(std::log(r) + std::lgamma(1 + k) + std::lgamma(-k - r / h) - (1 + k) * std::log(-h) - std::lgamma(1 - r / h));
    } else
      g[r] = std::tgamma(1 + k) * std::pow(r, -k);
  }
  double d = g[1] - g[2];
  l2 = d / k;
  t3 = (-g[1] + 3 * g[2] - 2 * g[3]) / d;
  t4 = (g[1] - 6 * g[2] + 10 * g[3] - 5 * g[4]) / d;
  g1 = g[1];
  return std::isfinite(t3 + t4 + l2);
}
static double kappa_cu(double f, const Vec& p) {
  double y = std::fabs(p[3]) < 1e-6 ? -std::log(f) : (1 - std::pow(f, p[3])) / p[3];
  return p[0] + p[1] / p[2] * (1 - std::pow(y, p[2]));
}
static Vec kappa_L(double l1, double l2, double t3, double t4) {
  auto f = [&](const Vec& q) {
    double a, b, c, g, k = std::fabs(q[0]) < 1e-5 ? 1e-5 : q[0];
    if (k <= -1 || q[1] < -1 || (q[1] < 0 && k * q[1] >= 1)) return 1e6;
    if (!razones_kappa(k, q[1], a, b, c, g)) return 1e6;
    return 1e4 * ((b - t3) * (b - t3) + (c - t4) * (c - t4));
  };
  Vec b;
  double fb = INF;
  for (double k0 : {.1, -.1, .4})
    for (double h0 : {.2, -.2, .7}) {
      Vec q = simplex(f, {k0, h0}, {.1, .1}, 3000, 1e-16);
      if (double v = f(q); v < fb) fb = v, b = q;
      if (fb < 1e-10) break;
    }
  if (fb > 1e-3) return {};
  double a, c, e, g, k = std::fabs(b[0]) < 1e-5 ? 1e-5 : b[0];
  razones_kappa(k, b[1], a, c, e, g);
  double al = l2 / a;
  return {l1 - al * (1 - g) / k, al, k, b[1]};
}
static Resultado regional(const Datos& d, Contexto& ctx) {
  Resultado r;
  std::map<int, Vec> S;
  for (auto& f : d.tabla("datos"))
    if (!std::isnan(f[0]) && !std::isnan(f[1])) S[(int)f[0]].push_back(f[1]);
  Vec T = d.lista("periodos");
  const int N = S.size();
  if (N < 3) throw Error("pocos_datos", "Hacen falta al menos 3 estaciones.", "datos");
  struct E {
    int id;
    double n, m, t, t3, t4;
  };
  std::vector<E> e;
  double nt = 0, tR = 0, t3R = 0, t4R = 0;
  for (auto& [id, v] : S) {
    if (v.size() < 8) throw Error("pocos_datos", "La estación " + std::to_string(id) + " tiene menos de 8 años.", "datos");
    Vec l = momentos_L(v);
    if (l[0] <= 0) throw Error("dato", "La media de la estación " + std::to_string(id) + " no es positiva.", "datos");
    e.push_back({id, (double)v.size(), l[0], l[1] / l[0], l[2] / l[1], l[3] / l[1]});
    nt += v.size();
    tR += v.size() * l[1] / l[0], t3R += v.size() * l[2] / l[1], t4R += v.size() * l[3] / l[1];
  }
  tR /= nt, t3R /= nt, t4R /= nt;
  // Discordancia
  Vec D(N, NaN);
  if (N >= 5) {
    Vec u(3, 0);
    for (auto& q : e) u[0] += q.t / N, u[1] += q.t3 / N, u[2] += q.t4 / N;
    double A[3][3] = {};
    for (auto& q : e) {
      double w[3] = {q.t - u[0], q.t3 - u[1], q.t4 - u[2]};
      for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) A[i][j] += w[i] * w[j];
    }
    double de = A[0][0] * (A[1][1] * A[2][2] - A[1][2] * A[2][1]) - A[0][1] * (A[1][0] * A[2][2] - A[1][2] * A[2][0]) + A[0][2] * (A[1][0] * A[2][1] - A[1][1] * A[2][0]);
    double I[3][3];
    for (int i = 0; i < 3; i++)
      for (int j = 0; j < 3; j++) {
        int a = (j + 1) % 3, b = (j + 2) % 3, c = (i + 1) % 3, q = (i + 2) % 3;
        I[i][j] = (A[a][c] * A[b][q] - A[a][q] * A[b][c]) / de;
      }
    for (int k = 0; k < N; k++) {
      double w[3] = {e[k].t - u[0], e[k].t3 - u[1], e[k].t4 - u[2]}, s = 0;
      for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) s += w[i] * I[i][j] * w[j];
      D[k] = N * s / 3;
    }
  } else
    r.avisa("nota", "Con menos de 5 estaciones no se puede calcular la discordancia.");
  auto disp = [&](const std::vector<E>& q) {
    double a = 0, b = 0, c = 0, n = 0;
    for (auto& w : q) n += w.n, a += w.n * w.t, b += w.n * w.t3, c += w.n * w.t4;
    a /= n, b /= n, c /= n;
    double v1 = 0, v2 = 0, v3 = 0;
    for (auto& w : q) {
      v1 += w.n * std::pow(w.t - a, 2);
      v2 += w.n * std::hypot(w.t - a, w.t3 - b);
      v3 += w.n * std::hypot(w.t3 - b, w.t4 - c);
    }
    return Vec{std::sqrt(v1 / n), v2 / n, v3 / n, c};
  };
  Vec V = disp(e), K = kappa_L(1, tR, t3R, t4R);
  const bool logistica = K.empty();
  Vec gl = glo_L(1, tR, t3R);
  const int NS = d.ent("simulaciones");
  Azar g(ctx.semilla);
  std::vector<Vec> H(3);
  Vec B4;
  for (int s = 0; s < NS; s++) {
    if (s % 10 == 0) ctx.informa((double)s / NS);
    std::vector<E> q;
    double c4 = 0;
    for (auto& w : e) {
      Vec y((size_t)w.n);
      for (double& v : y) v = logistica ? glo_cu(g.u(), gl) : kappa_cu(g.u(), K);
      Vec l = momentos_L(y);
      q.push_back({0, w.n, l[0], l[1] / l[0], l[2] / l[1], l[3] / l[1]});
      c4 += w.n * l[3] / l[1] / nt;
    }
    Vec v = disp(q);
    for (int i = 0; i < 3; i++) H[i].push_back(v[i]);
    B4.push_back(c4 - t4R);
  }
  Vec h(3);
  for (int i = 0; i < 3; i++) h[i] = (V[i] - media(H[i])) / desviacion(H[i]);
  // Bondad: ¿qué distribución pasa por la curtosis regional?
  const double b4 = media(B4), s4 = desviacion(B4), t = t3R;
  struct C {
    const char* n;
    double t4;
    Vec p;
    int tipo;
  };
  std::vector<C> c{{"Logística generalizada", (1 + 5 * t * t) / 6, glo_L(1, tR, t3R), 0},
                   {"General de valores extremos (GEV)", .10701 + .11090 * t + .84838 * t * t - .06669 * std::pow(t, 3) + .00567 * std::pow(t, 4) - .04208 * std::pow(t, 5) + .03763 * std::pow(t, 6), gev_de_L(1, tR, t3R), 1},
                   {"Pareto generalizada", t * (1 + 5 * t) / (5 + t), gpa_L(1, tR, t3R), 2}};
  int mejor = 0;
  auto& Z = r.tabla("bondad", "Qué distribución sirve para la región", {{"t4", "τ₄ teórico", ""}, {"z", "Z", ""}, {"pasa", "Pasa (1 sí, 0 no)", ""}});
  Vec z;
  for (size_t i = 0; i < c.size(); i++) {
    z.push_back((c[i].t4 - t4R + b4) / s4);
    Z.filas.push_back({c[i].t4, z[i], std::fabs(z[i]) <= 1.64 ? 1.0 : 0.0});
    Z.rotulos.push_back(c[i].n);
    if (std::fabs(z[i]) < std::fabs(z[mejor])) mejor = i;
  }
  if (d.op("distribucion") != "mejor") mejor = d.op("distribucion") == "glo" ? 0 : d.op("distribucion") == "gev" ? 1 : 2;
  auto cu = [&](double f) { return c[mejor].tipo == 0 ? glo_cu(f, c[mejor].p) : c[mejor].tipo == 1 ? gev_cuantil(f, c[mejor].p) : gpa_cu(f, c[mejor].p); };
  r.da("H1", "Heterogeneidad H1", "", h[0]);
  r.da("H2", "Heterogeneidad H2", "", h[1]);
  r.da("H3", "Heterogeneidad H3", "", h[2]);
  r.da("t", "L-CV regional", "", tR);
  r.da("t3", "L-asimetría regional", "", t3R);
  r.da("t4", "L-curtosis regional", "", t4R);
  r.da("z", "Z de la distribución usada", "", z[mejor]);
  r.da("k", "Forma k regional", "", c[mejor].p[2]);
  auto& W = r.tabla("crecimiento", "Curva de crecimiento regional", {{"T", "Periodo", "años"}, {"q", "Valor entre la media", ""}});
  for (double x : T) {
    W.filas.push_back({x, cu(1 - 1 / x)});
    r.da("q" + cifra(x), "Factor para " + cifra(x) + " años", "", cu(1 - 1 / x));
  }
  r.graficos.push_back({"Curva de crecimiento, " + std::string(c[mejor].n), "crecimiento", "T", "gumbel", {{"q", "linea"}, {"q", "puntos"}}});
  std::vector<Columna> co{{"id", "Estación", ""}, {"n", "Años", ""}, {"media", "Media", ""}, {"t", "L-CV", ""}, {"t3", "L-asimetría", ""}, {"t4", "L-curtosis", ""}, {"d", "Discordancia", ""}};
  for (double x : T) co.push_back({"T" + cifra(x), cifra(x) + " años", ""});
  auto& Q = r.tabla("estaciones", "Valores en cada estación", co);
  static const double DC[] = {0, 0, 0, 0, 0, 1.333, 1.648, 1.917, 2.140, 2.329, 2.491, 2.632, 2.757, 2.869, 2.971};
  const double lim = N < 15 ? DC[N] : 3;
  for (int i = 0; i < N; i++) {
    Vec f{(double)e[i].id, e[i].n, e[i].m, e[i].t, e[i].t3, e[i].t4, D[i]};
    for (double x : T) f.push_back(e[i].m * cu(1 - 1 / x));
    Q.filas.push_back(f);
    if (D[i] > lim) r.avisa("aviso", "La estación " + std::to_string(e[i].id) + " es discordante (" + cifra(D[i], 3) + " sobre " + cifra(lim, 4) + "): revise sus datos o si pertenece a la región.", "datos");
  }
  if (h[0] >= 2)
    r.avisa("grave", "La región es heterogénea (H1 = " + cifra(h[0], 3) + ", 2 o más). Divídala antes de usar estos valores.");
  else if (h[0] >= 1)
    r.avisa("aviso", "La región puede ser heterogénea (H1 entre 1 y 2).");
  if (std::fabs(z[mejor]) > 1.64) r.avisa("aviso", "Ninguna de las tres distribuciones pasa la prueba Z. La curva es solo orientativa.");
  if (logistica) r.avisa("nota", "La curtosis regional es muy alta para la distribución kappa: se simuló con la logística generalizada.");
  r.principal = "H1";
  r.paso("Índice de crecida", "x_i(T) = media_i · q(T)");
  r.paso("Homogeneidad", "H = (V − μ_V)/σ_V con regiones simuladas de una kappa", std::to_string(NS) + " simulaciones, semilla " + std::to_string(ctx.semilla));
  return r;
}

// ---------- Cuando los máximos cambian con el tiempo
static Resultado no_estacionario(const Datos& d, Contexto& ctx) {
  Resultado r;
  Vec t, x;
  for (auto& f : d.tabla("serie"))
    if (!std::isnan(f[0]) && !std::isnan(f[1])) t.push_back(f[0]), x.push_back(f[1]);
  const int n = x.size();
  if (n < 20) throw Error("pocos_datos", "Hacen falta al menos 20 años para distinguir un cambio.", "serie");
  const double t0 = media(t), et = std::max(1.0, (*std::max_element(t.begin(), t.end()) - *std::min_element(t.begin(), t.end())) / 2);
  auto u = [&](double a) { return (a - t0) / et; };
  const bool gev = d.op("distribucion") == "gev";
  Vec p0 = distribucion("gumbel").ajusta("momentos_l", x), pg = gev ? distribucion("gev").ajusta("momentos_l", x) : Vec{p0[0], p0[1], 0};
  // q = {μ0, ln σ0, [k], [μ1], [σ1]}
  struct Mo {
    const char *id, *nombre;
    bool m, s;
    Vec q;
    double L = -INF, aic = INF;
    int k = 0;
  };
  std::vector<Mo> mo{{"fijo", "No cambia", false, false, {}}, {"media", "Cambia la posición", true, false, {}}, {"ambas", "Cambian la posición y la escala", true, true, {}}};
  auto par = [&](const Mo& w, const Vec& q, double a) {
    size_t i = 2;
    double k = gev ? q[i++] : 0, m1 = w.m ? q[i++] : 0, s1 = w.s ? q[i++] : 0, z = u(a);
    return Vec{q[0] + m1 * z, std::exp(q[1] + s1 * z), k};
  };
  Recta rc = recta(t, x);
  for (auto& w : mo) {
    auto nl = [&](const Vec& q) {
      double s = 0;
      for (int i = 0; i < n; i++) {
        Vec p = par(w, q, t[i]);
        if (std::fabs(p[2]) > .9) return 1e10;
        double l = gev_log(x[i], p);
        if (!std::isfinite(l)) return 1e10;
        s -= l;
      }
      return s;
    };
    double fb = INF;
    for (double k0 : gev ? Vec{pg[2], 0, -.1} : Vec{0}) {
      Vec q{pg[0], std::log(pg[1])}, st{.2 * pg[1], .1};
      if (gev) q.push_back(std::clamp(k0, -.5, .5)), st.push_back(.05);
      if (w.m) q.push_back(rc.b * et), st.push_back(.2 * pg[1]);
      if (w.s) q.push_back(0), st.push_back(.1);
      for (int v = 0; v < 4; v++) {
        q = simplex(nl, q, st, 12000, 1e-15);
        for (double& a : st) a *= .4;
      }
      if (double f = nl(q); f < fb) fb = f, w.q = q;
    }
    if (fb >= 1e9) throw Error("ajuste", "La máxima verosimilitud no converge con esta serie.");
    w.k = w.q.size();
    w.L = -fb;
    w.aic = 2 * w.k + 2 * fb + 2.0 * w.k * (w.k + 1) / (n - w.k - 1);
    ctx.informa((&w - &mo[0] + 1) / 3.0);
  }
  int b = 0;
  auto& C = r.tabla("modelos", "Comparación de modelos", {{"k", "Parámetros", ""}, {"l", "Log-verosimilitud", ""}, {"aic", "AICc", ""}, {"p", "Probabilidad frente al fijo", ""}});
  for (int i = 0; i < 3; i++) {
    double pr = i ? chi2_sf(std::max(0.0, 2 * (mo[i].L - mo[0].L)), mo[i].k - mo[0].k) : NaN;
    C.filas.push_back({(double)mo[i].k, mo[i].L, mo[i].aic, pr});
    C.rotulos.push_back(mo[i].nombre);
    r.da("L_" + std::string(mo[i].id), "Log-verosimilitud: " + std::string(mo[i].nombre), "", mo[i].L);
    if (mo[i].aic < mo[b].aic) b = i;
  }
  if (d.op("modelo") != "mejor")
    for (int i = 0; i < 3; i++)
      if (d.op("modelo") == mo[i].id) b = i;
  const Mo& w = mo[b];
  const double a0 = d.num("anio");
  r.da("p", "Probabilidad de que no cambie", "", C.filas[1][3]);
  r.da("cambio", "Cambio de la posición", "por año", w.m ? w.q[gev ? 3 : 2] / et : 0);
  Vec T = d.lista("periodos");
  auto cu = [&](const Mo& q, double a, double T1) { return gev_cuantil(1 - 1 / T1, par(q, q.q, a)); };
  auto& Q = r.tabla("cuantiles", "Valores por periodo de retorno", {{"T", "Periodo", "años"}, {"x", "Si cambia, en el año " + cifra(a0, 4), ""}, {"f", "Si no cambia", ""}});
  for (double q : T) {
    Q.filas.push_back({q, cu(w, a0, q), cu(mo[0], a0, q)});
    r.da("T" + cifra(q), "Valor para " + cifra(q) + " años, en " + cifra(a0, 4), "", cu(w, a0, q));
  }
  const double tm = *std::max_element(T.begin(), T.end());
  auto& S = r.tabla("tiempo", "Cómo cambia", {{"a", "Año", ""}, {"dato", "Datos", ""}, {"t2", "Periodo de 2 años", ""}, {"tm", "Periodo de " + cifra(tm) + " años", ""}});
  double fin = std::max(a0, t.back());
  for (double a = t.front(); a <= fin; a++) {
    auto i = std::find(t.begin(), t.end(), a);
    S.filas.push_back({a, i == t.end() ? NaN : x[i - t.begin()], cu(w, a, 2), cu(w, a, tm)});
  }
  r.graficos.push_back({"Máximos y valores de diseño en el tiempo", "tiempo", "a", "lineal", {{"dato", "puntos"}, {"t2", "linea"}, {"tm", "linea"}}});
  r.avisa("nota", std::string("Modelo usado: ") + w.nombre + " (AICc = " + cifra(w.aic, 5) + ").");
  if (C.filas[1][3] >= .05 && b) r.avisa("grave", "El cambio no es claro (probabilidad de " + cifra(C.filas[1][3], 2) + "). Use el modelo que no cambia salvo que tenga otra razón.");
  if (a0 > t.back() + 10) r.avisa("aviso", "El año de diseño está a más de 10 años del último dato: supone que la tendencia sigue igual.", "anio");
  r.avisa("aviso", "Una tendencia en los datos no dice su causa. Busque un motivo físico antes de llevarla al futuro.");
  r.principal = "T" + cifra(tm);
  r.paso("Modelo", "μ(t) = μ₀ + μ₁·t;  ln σ(t) = σ₀ + σ₁·t", "Máxima verosimilitud; se elige por AICc");
  return r;
}

void inscribe_extremos(Registro& R) {
  Azar g(5);
  Vec S;
  for (int i = 0; i < 7305; i++) {
    double m = std::max(0.0, std::cos(2 * PI * (i - 45) / 365.25));
    S.push_back(g.u() < .05 + .5 * m ? std::round(-10 * (2 + 7 * m) * std::log(g.u())) / 10 : 0);
  }
  R.inscribe({"est.pot", "Series sobre umbral: Pareto generalizada", M, G,
              "Usa todos los eventos grandes de una serie diaria, no solo el mayor de cada año. Sirve con series cortas.",
              "x(T) = u + (α/k)[1 − (λT)^(−k)]",
              {entero("inicio", "Primer día", "AAAAMMDD", 20000101, 15000101, 23001231), lista("serie", "Serie diaria", "", S, 0, 1e7),
               numero("umbral", "Umbral", "", 20, 0, 1e7).puede_faltar().nota("Vacío: el que deja unos tres picos por año."),
               entero("separacion", "Días bajo el umbral entre dos crecidas", "días", 7, 1, 90).usual(),
               numero("caida", "Entre dos picos baja a menos de", "% del pico menor", 75, 1, 100).usual().nota("En un río que pasa semanas sobre el umbral evita contar dos veces la misma crecida."),
               opcion("ajuste", "Método de ajuste", {{"momentos_l", "Momentos L"}, {"verosimilitud", "Máxima verosimilitud"}}),
               lista("periodos", "Periodos de retorno", "años", {2, 5, 10, 25, 50, 100}, 1.01, 100000).usual(),
               entero("remuestreos", "Remuestreos", "", 500, 0, 100000).usual()},
              {"Los picos son independientes y llegan como un proceso de Poisson.", "Los excesos siguen una Pareto generalizada."},
              {"El umbral manda: mire la tabla de otros umbrales y elija donde la forma k deja de moverse."},
              {COLES, {"Lang, M., Ouarda, T. B. M. J. y Bobée, B. (1999). Towards operational guidelines for over-threshold modeling. J. Hydrol., 225, 103-117.", "10.1016/S0022-1694(99)00167-5"}, HW}},
             pot);
  std::vector<Vec> D;
  for (int e = 1; e <= 7; e++)
    for (int i = 0; i < 22 + 3 * e; i++) D.push_back({(double)e, std::round(10 * (20 + 4 * e) * (1 + .3 * (-std::log(-std::log(g.u())) - .577))) / 10});
  R.inscribe({"est.regional", "Análisis regional de frecuencia (momentos L)", M, G,
              "Junta varias estaciones parecidas para estimar valores de periodo largo con más datos que los de una sola.",
              "x_i(T) = media_i·q(T);  H = (V − μ_V)/σ_V;  Z = (τ₄ − t₄ + β₄)/σ₄",
              {tabla("datos", "Máximos anuales de cada estación", {{"id", "Estación (número)", ""}, {"x", "Valor", ""}}, D),
               opcion("distribucion", "Distribución", {{"mejor", "La que mejor pase la prueba Z"}, {"glo", "Logística generalizada"}, {"gev", "GEV"}, {"gpa", "Pareto generalizada"}}),
               lista("periodos", "Periodos de retorno", "años", {2, 5, 10, 25, 50, 100}, 1.01, 100000).usual(), entero("simulaciones", "Simulaciones", "", 500, 100, 10000).usual()},
              {"Las estaciones difieren solo en su media.", "Los datos de estaciones distintas son independientes."},
              {"No agrupe estaciones de vertientes o climas distintos solo por estar cerca.", "Si las estaciones están muy relacionadas, H sale más baja de lo que debe."}, {HW}},
             regional);
  std::vector<Vec> A;
  for (int i = 0; i < 45; i++) A.push_back({1975.0 + i, std::round(10 * (32 + .35 * i - 8 * std::log(-std::log(g.u())))) / 10});
  R.inscribe({"est.no_estacionario", "Frecuencia cuando los máximos cambian con los años", M, G,
              "Compara un modelo que no cambia con otros en que la posición o la escala cambian año a año, y da el valor de diseño para un año.",
              "μ(t) = μ₀ + μ₁·t;  AICc = 2k − 2 ln L + 2k(k + 1)/(n − k − 1)",
              {tabla("serie", "Máximos anuales", {{"a", "Año", ""}, {"x", "Valor", ""}}, A), opcion("distribucion", "Distribución", {{"gumbel", "Gumbel"}, {"gev", "GEV"}}),
               opcion("modelo", "Modelo", {{"mejor", "El de menor AICc"}, {"fijo", "No cambia"}, {"media", "Cambia la posición"}, {"ambas", "Cambian posición y escala"}}),
               numero("anio", "Año de diseño", "", 2025, 1800, 2200), lista("periodos", "Periodos de retorno", "años", {2, 10, 50, 100}, 1.01, 100000).usual()},
              {"El cambio es lineal en el tiempo.", "Los máximos de cada año son independientes."},
              {"Con series cortas es fácil ver una tendencia donde no la hay.", "El «periodo de retorno» de un año deja de valer para los otros años."}, {COLES,
               {"Milly, P. C. D. y otros (2008). Stationarity is dead: whither water management? Science, 319, 573-574.", "10.1126/science.1151915"}}},
             no_estacionario);
}
}  // namespace ys
