// YakuSheds · Ecuaciones del usuario, control de lluvia y caudal, y caudales desde cuencas vecinas.
#include "../core/apoyo.h"
#include "../core/expresion.h"
#include "../data/fechas.h"
#include "busca.h"
namespace ys {
static std::string con_punto(const std::string& t) {  // el asterisco, como se escribe a mano
  std::string o;
  for (char c : t) o += c == '*' ? std::string("·") : std::string(1, c);
  return o;
}
namespace {
const std::string M = "Modelación";
std::vector<std::string> renglones(const std::string& t) {  // sin comentarios ni vacíos; el punto y coma también separa
  std::vector<std::string> o;
  std::string l;
  for (char c : t + "\n")
    if (c == '\n' || c == ';') {
      if (const size_t k = l.find('#'); k != std::string::npos) l.resize(k);
      const size_t a = l.find_first_not_of(" \t\r"), b = l.find_last_not_of(" \t\r");
      if (a != std::string::npos) o.push_back(l.substr(a, b - a + 1));
      l.clear();
    } else
      l += c;
  return o;
}
std::string recorta(const std::string& s) {
  const size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
  return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
std::string lado_derecho(const std::string& t) {  // acepta «y = a*x1^b» o solo «a*x1^b»
  const auto r = renglones(t);
  if (r.size() != 1) throw Error("ecuacion", "Escriba una sola ecuación.", "ecuacion");
  for (size_t i = 0; i < r[0].size(); i++)
    if (r[0][i] == '=' && (i + 1 >= r[0].size() || r[0][i + 1] != '=') && (!i || std::string("<>!=").find(r[0][i - 1]) == std::string::npos)) return recorta(r[0].substr(i + 1));
  return r[0];
}
// ---------- Ajustar mi ecuación
struct LM {
  Vec p;
  double e = INF;
  std::vector<Vec> JJ;
};
LM marquardt(const std::function<Vec(const Vec&)>& res, Vec p, int vueltas = 300) {
  auto sc = [](const Vec& r) {
    double s = 0;
    for (double v : r) s += v * v;
    return std::isfinite(s) ? s : INF;
  };
  LM o;
  Vec r = res(p);
  double e = sc(r), la = 1e-3;
  const int n = r.size(), k = p.size();
  std::vector<Vec> A(k, Vec(k));
  for (int it = 0; it < vueltas && std::isfinite(e); it++) {
    std::vector<Vec> J(k);
    for (int j = 0; j < k; j++) {
      const double h = 1e-6 * std::max(std::fabs(p[j]), 1e-4);
      Vec a = p, b = p;
      a[j] += h, b[j] -= h;
      const Vec ra = res(a), rb = res(b);
      J[j].resize(n);
      for (int i = 0; i < n; i++) J[j][i] = (ra[i] - rb[i]) / (2 * h);
    }
    Vec g(k, 0);
    for (int a = 0; a < k; a++)
      for (int b = 0; b < k; b++) {
        A[a][b] = 0;
        for (int i = 0; i < n; i++) A[a][b] += J[a][i] * J[b][i];
      }
    for (int a = 0; a < k; a++)
      for (int i = 0; i < n; i++) g[a] -= J[a][i] * r[i];
    bool baja = false;
    for (int z = 0; z < 40 && !baja; z++) {
      // (JᵀJ + λ·diag)·δ = −Jᵀr, por eliminación de Gauss
      auto B = A;
      Vec d = g;
      bool sing = false;
      for (int a = 0; a < k; a++) B[a][a] += la * std::max(A[a][a], 1e-30);
      for (int c = 0; c < k && !sing; c++) {
        int m = c;
        for (int i = c + 1; i < k; i++)
          if (std::fabs(B[i][c]) > std::fabs(B[m][c])) m = i;
        std::swap(B[c], B[m]), std::swap(d[c], d[m]);
        if (!(std::fabs(B[c][c]) > 0) || !std::isfinite(B[c][c])) sing = true;
        for (int i = c + 1; i < k && !sing; i++) {
          const double f = B[i][c] / B[c][c];
          for (int j = c; j < k; j++) B[i][j] -= f * B[c][j];
          d[i] -= f * d[c];
        }
      }
      if (sing) {
        la = std::max(la * 10, 1e-6);
        continue;
      }
      for (int c = k - 1; c >= 0; c--) {
        for (int j = c + 1; j < k; j++) d[c] -= B[c][j] * d[j];
        d[c] /= B[c][c];
      }
      Vec q = p;
      for (int a = 0; a < k; a++) q[a] += d[a];
      const Vec rq = res(q);
      if (const double eq = sc(rq); eq < e) {
        const double m = e - eq;
        p = q, r = rq, e = eq, la = std::max(la / 10, 1e-12), baja = true;
        if (m < 1e-15 * (e + 1e-300)) it = vueltas;
      } else if ((la *= 10) > 1e16)
        break;
    }
    if (!baja) break;
  }
  o.p = p, o.e = e, o.JJ = A;
  return o;
}
Resultado ecuacion(const Datos& d, Contexto& ctx) {
  Resultado r;
  Expresion f(lado_derecho(d.op("ecuacion")));
  std::vector<Vec> X;
  Vec y;
  const std::vector<std::string> XN{"x1", "x2", "x3", "x4", "x5"};
  std::vector<std::string> pn, nom = XN;
  std::vector<bool> usa(5, false);
  for (auto v : f.variables()) {
    const auto q = std::find(XN.begin(), XN.end(), v);
    if (q != XN.end()) usa[q - XN.begin()] = true;
    else if (v == "x") throw Error("ecuacion", "Llame x1 a la variable, no x.", "ecuacion");
    else if (v == "y") throw Error("ecuacion", "La y solo puede ir a la izquierda del igual.", "ecuacion");
    else pn.push_back(v);
  }
  if (pn.empty()) throw Error("ecuacion", "La ecuación no tiene coeficientes que hallar. Póngales una letra: a, b, c…", "ecuacion");
  if (std::find(usa.begin(), usa.end(), true) == usa.end()) throw Error("ecuacion", "La ecuación no usa x1, x2…", "ecuacion");
  for (auto& p : pn) nom.push_back(p);
  f.ordena(nom);
  int h = 0;
  for (auto& q : d.tabla("datos")) {
    bool ok = !std::isnan(q[5]);
    for (int j = 0; j < 5; j++) ok &= !usa[j] || !std::isnan(q[j]);
    if (!ok) {
      h++;
      continue;
    }
    X.push_back(Vec(q.begin(), q.begin() + 5)), y.push_back(q[5]);
  }
  const int n = y.size(), k = pn.size();
  if (n < k + 2) throw Error("pocos_datos", "Hacen falta al menos " + std::to_string(k + 2) + " filas completas para " + std::to_string(k) + " coeficientes.", "datos");
  if (h) r.avisa("nota", "No entran " + std::to_string(h) + " filas con huecos.", "datos");
  auto E = [&](const Vec& p, const Vec& x) {
    Vec v = x;
    v.insert(v.end(), p.begin(), p.end());
    return f(v);
  };
  auto ajusta = [&](const std::vector<int>& I, const Vec& p0, int v) {
    return marquardt([&](const Vec& p) {
      Vec q;
      for (int i : I) q.push_back(E(p, X[i]) - y[i]);
      return q;
    }, p0, v);
  };
  std::vector<int> todo(n);
  std::iota(todo.begin(), todo.end(), 0);
  // Puntos de partida: los que escriba el usuario, unos y muchos al azar en varias escalas
  std::vector<Vec> ini;
  Azar g(ctx.semilla);
  if (d.tiene("partida")) {
    Vec p(k, 1);
    for (auto& l : renglones([&] { std::string s = d.op("partida"); std::replace(s.begin(), s.end(), ',', ';'); return s; }())) {
      const size_t e = l.find('=');
      if (e == std::string::npos) throw Error("ecuacion", "Escriba la partida así: a = 1, b = 0.5.", "partida");
      const auto q = std::find(pn.begin(), pn.end(), recorta(l.substr(0, e)));
      if (q == pn.end()) throw Error("ecuacion", "«" + recorta(l.substr(0, e)) + "» no es un coeficiente de la ecuación.", "partida");
      Expresion v(l.substr(e + 1));
      if (!v.variables().empty()) throw Error("ecuacion", "La partida de cada coeficiente debe ser un número.", "partida");
      p[q - pn.begin()] = v({});
    }
    ini.push_back(p);
  }
  ini.push_back(Vec(k, 1)), ini.push_back(Vec(k, .1)), ini.push_back(Vec(k, -.1));
  for (int i = 0; i < 120; i++) {
    Vec p(k);
    for (double& v : p) v = (g.u() < .75 ? 1 : -1) * std::pow(10, -3 + 5 * g.u());
    ini.push_back(p);
  }
  LM b;
  int c = 0, iguales = 0;
  std::vector<double> fin;
  for (auto& p : ini) {
    ctx.informa(.5 * c++ / ini.size());
    const LM q = ajusta(todo, p, 200);
    if (std::isfinite(q.e)) fin.push_back(q.e);
    if (q.e < b.e) b = q;
  }
  if (!std::isfinite(b.e)) throw Error("sin_solucion", "La ecuación no da un número con estos datos. Revise divisiones por cero, raíces o logaritmos de negativos, o escriba una partida.", "ecuacion");
  for (double e : fin) iguales += e <= b.e * (1 + 1e-6) + 1e-12;
  double v = 0;
  const double my = media(y);
  for (double q : y) v += (q - my) * (q - my);
  const int gl = n - k;
  const double s2 = b.e / gl;
  // Error típico con (JᵀJ)⁻¹
  auto& T = r.tabla("coeficientes", "Coeficientes", {{"v", "Valor", ""}, {"s", "Error típico", ""}, {"a", "95 %, desde", ""}, {"b", "95 %, hasta", ""}, {"ra", "Remuestreo, desde", ""}, {"rb", "Remuestreo, hasta", ""}});
  const double t = t_q(.975, gl);
  // Remuestreo de filas
  const int NB = d.ent("remuestreos");
  std::vector<Vec> B(k);
  for (int i = 0; i < NB; i++) {
    if (i % 20 == 0) ctx.informa(.5 + .4 * i / NB);
    std::vector<int> I(n);
    for (int& q : I) q = g.entero(n);
    const LM q = ajusta(I, b.p, 60);
    if (std::isfinite(q.e))
      for (int j = 0; j < k; j++) B[j].push_back(q.p[j]);
  }
  for (int j = 0; j < k; j++) {
    // La columna j de la inversa: JᵀJ·x = eⱼ
    std::vector<Vec> A = b.JJ;
    Vec u(k, 0), es(k);
    u[j] = 1;
    for (int a = 0; a < k; a++) es[a] = std::sqrt(std::max(A[a][a], 1e-300));
    for (int a = 0; a < k; a++)
      for (int q = 0; q < k; q++) A[a][q] /= es[a] * es[q];
    double se = NaN;
    try {
      const Vec w = minimos_cuadrados(A, u);
      se = std::sqrt(s2 * w[j]) / es[j];
    } catch (const Error&) {
    }
    r.da("c_" + pn[j], "Coeficiente " + pn[j], "", b.p[j]);
    T.filas.push_back({b.p[j], se, b.p[j] - t * se, b.p[j] + t * se, B[j].size() > 20 ? cuantil(B[j], .025) : NaN, B[j].size() > 20 ? cuantil(B[j], .975) : NaN});
    T.rotulos.push_back(pn[j]);
    if (b.p[j] - t * se < 0 && b.p[j] + t * se > 0) r.avisa("nota", "El coeficiente " + pn[j] + " podría ser cero: su intervalo lo incluye.", "ecuacion");
  }
  // Validación cruzada: cada fila se calcula con la ecuación ajustada sin ella (o por grupos, si hay muchas)
  const int G = std::min(n, n <= 60 ? n : 20);
  double ec = 0;
  Vec cv(n, NaN);
  for (int a = 0; a < G; a++) {
    ctx.informa(.9 + .1 * a / G);
    std::vector<int> I;
    for (int i = 0; i < n; i++)
      if (i % G != a) I.push_back(i);
    const LM q = ajusta(I, b.p, 100);
    for (int i = a; i < n; i += G) cv[i] = E(q.p, X[i]), ec += std::pow(cv[i] - y[i], 2);
  }
  r.da("r2", "R²", "", 1 - b.e / v);
  r.da("r2_cruzada", "R² con filas que no se usaron", "", 1 - ec / v);
  r.da("error", "Error típico", "", std::sqrt(s2));
  r.da("n", "Filas", "", n);
  if (iguales < 3) r.avisa("aviso", "Solo una de las " + std::to_string(ini.size()) + " partidas llega a este ajuste. Puede haber otro mejor: escriba una partida cercana.", "partida");
  if (1 - ec / v < 1 - b.e / v - .15) r.avisa("aviso", "La ecuación pierde mucho con filas nuevas: tiene demasiados coeficientes para estos datos.", "ecuacion");
  auto& A = r.tabla("ajuste", "Dato y ajuste", {{"i", "Fila", ""}, {"y", "Dato", ""}, {"c", "Ajuste", ""}, {"v", "Sin usar esa fila", ""}, {"e", "Residuo", ""}});
  for (int i = 0; i < n; i++) {
    const double q = E(b.p, X[i]);
    A.filas.push_back({i + 1., y[i], q, cv[i], y[i] - q});
  }
  std::string su;
  for (int j = 0; j < k; j++) su += (j ? ", " : "") + pn[j] + " = " + cifra(b.p[j], 5);
  r.paso("Su ecuación", "y = " + con_punto(f.texto()), su);
  r.paso("Ajuste", "Mínimos cuadrados no lineales de Levenberg y Marquardt desde " + std::to_string(ini.size()) + " partidas");
  r.graficos.push_back({"Dato y ajuste", "ajuste", "i", "lineal", {{"y", "puntos"}, {"c", "linea"}}});
  return r;
}
// ---------- Incertidumbre de una fórmula propia
struct Dato {
  std::string n;
  int d;
  double a, b, c;
  double en(double u) const {
    u = std::clamp(u, 1e-9, 1 - 1e-9);
    if (d == 0) return a + b * normal_q(u);
    if (d == 1) {
      const double s2 = std::log(1 + b * b / (a * a));
      return std::exp(std::log(a) - s2 / 2 + std::sqrt(s2) * normal_q(u));
    }
    if (d == 2) return a + (b - a) * u;
    if (d == 3) {
      const double f = (b - a) / (c - a);
      return u < f ? a + std::sqrt(u * (c - a) * (b - a)) : c - std::sqrt((1 - u) * (c - a) * (c - b));
    }
    return a;
  }
};
Resultado formula(const Datos& d, Contexto& ctx) {
  Resultado r;
  Expresion f(lado_derecho(d.op("ecuacion")));
  std::vector<Dato> D, K;
  static const std::map<std::string, std::pair<int, int>> N{{"normal", {0, 2}}, {"lognormal", {1, 2}}, {"uniforme", {2, 2}}, {"triangular", {3, 3}}};
  for (auto& l : renglones(d.op("variables"))) {
    const size_t e = l.find('=');
    if (e == std::string::npos) throw Error("ecuacion", "El renglón «" + l + "» no tiene igual. Escriba, por ejemplo, C = normal(0.45, 0.05).", "variables");
    Dato q{recorta(l.substr(0, e)), 4, 0, 0, 0};
    const std::string v = recorta(l.substr(e + 1));
    const size_t p = v.find('(');
    const auto z = p == std::string::npos ? N.end() : N.find(recorta(v.substr(0, p)));
    if (z != N.end()) {
      if (v.back() != ')') throw Error("ecuacion", "Falta cerrar el paréntesis en «" + l + "».", "variables");
      Vec w;
      std::string t;
      for (char c : v.substr(p + 1, v.size() - p - 2) + ",")
        if (c == ',') {
          Expresion x(t);
          if (!x.variables().empty()) throw Error("ecuacion", "En «" + l + "» solo van números.", "variables");
          w.push_back(x({})), t.clear();
        } else
          t += c;
      if ((int)w.size() != z->second.second) throw Error("ecuacion", "«" + z->first + "» pide " + std::to_string(z->second.second) + " números en «" + l + "».", "variables");
      q.d = z->second.first, q.a = w[0], q.b = w[1], q.c = w.size() > 2 ? w[2] : 0;
      const bool mal = q.d <= 1 ? q.b <= 0 || (q.d == 1 && q.a <= 0) : q.d == 2 ? q.b <= q.a : !(q.a <= q.b && q.b <= q.c && q.a < q.c);
      if (mal) throw Error("dato", "Los números de «" + l + "» no forman una distribución válida.", "variables");
    } else {
      Expresion x(v);
      if (!x.variables().empty()) throw Error("ecuacion", "No se entiende «" + l + "». Use normal(media, desviación), lognormal(media, desviación), uniforme(menor, mayor), triangular(menor, probable, mayor) o un número.", "variables");
      q.a = x({});
    }
    for (auto& w : D)
      if (w.n == q.n) throw Error("dato", "«" + q.n + "» está dos veces.", "variables");
    D.push_back(q);
  }
  std::vector<std::string> nom;
  for (auto& q : D) {
    if (std::find(f.variables().begin(), f.variables().end(), q.n) == f.variables().end()) r.avisa("nota", "«" + q.n + "» no aparece en la ecuación.", "variables");
    nom.push_back(q.n);
  }
  f.ordena(nom);
  std::vector<int> I;
  for (size_t i = 0; i < D.size(); i++)
    if (D[i].d < 4) I.push_back(i);
  if (I.empty()) throw Error("dato", "Ninguna variable cambia. Ponga al menos una con su distribución.", "variables");
  const int k = I.size(), n = d.ent("muestras");
  Vec base;
  for (auto& q : D) base.push_back(q.en(.5));
  auto F = [&](const Vec& u) {
    Vec x = base;
    for (int j = 0; j < k; j++) x[I[j]] = D[I[j]].en(u[j]);
    return f(x);
  };
  Azar g(ctx.semilla);
  const auto U = hipercubo(n, k, g);
  Vec y;
  int malos = 0;
  for (auto& u : U) {
    const double v = F(u);
    if (std::isfinite(v)) y.push_back(v);
    else malos++;
  }
  if (y.size() < .5 * n) throw Error("sin_solucion", "En más de la mitad de las muestras la fórmula no da un número. Revise las distribuciones.", "variables");
  if (malos) r.avisa("aviso", "En " + std::to_string(malos) + " muestras la fórmula no dio un número y se quitaron.", "variables");
  ctx.informa(.3);
  std::sort(y.begin(), y.end());
  const double m = media(y), s = desviacion(y);
  r.da("media", "Media", "", m);
  r.da("desviacion", "Desviación", "", s);
  r.da("cv", "Variación", "%", 100 * s / std::fabs(m));
  r.da("p05", "5 %", "", cuantil(y, .05));
  r.da("p50", "Mediana", "", cuantil(y, .5));
  r.da("p95", "95 %", "", cuantil(y, .95));
  r.da("central", "Con los valores centrales", "", f(base));
  if (d.tiene("limite")) {
    const double L = d.num("limite");
    r.da("pasa", "Probabilidad de pasar el límite", "%", 100. * (y.end() - std::upper_bound(y.begin(), y.end(), L)) / y.size());
  }
  auto& T = r.tabla("causas", "Qué dato causa la variación", {{"s1", "Por sí solo", "%"}, {"st", "Con sus combinaciones", "%"}, {"e", "Error del muestreo", "%"}});
  if (!malos) {
    Contexto c2 = ctx;
    c2.avance = nullptr;
    const Sobol S = sobol(F, k, std::min(n, 20000), c2);
    std::vector<int> o(k);
    std::iota(o.begin(), o.end(), 0);
    std::sort(o.begin(), o.end(), [&](int a, int b) { return S.st[a] > S.st[b]; });
    for (int j : o) T.filas.push_back({100 * S.s1[j], 100 * S.st[j], 100 * S.st_err[j]}), T.rotulos.push_back(D[I[j]].n);
    for (int j = 0; j < k; j++) r.da("st_" + D[I[j]].n, "Variación que causa " + D[I[j]].n, "%", 100 * S.st[j]);
  }
  const int nc = 30;
  const double a = cuantil(y, .002), b = cuantil(y, .998), w = (b - a) / nc;
  auto& H = r.tabla("histograma", "Distribución del resultado", {{"m", "Valor", ""}, {"f", "Parte", "%"}});
  if (w > 0)
    for (int i = 0; i < nc; i++) {
      const auto p = std::lower_bound(y.begin(), y.end(), a + i * w), q = std::lower_bound(y.begin(), y.end(), a + (i + 1) * w);
      H.filas.push_back({a + (i + .5) * w, 100. * (q - p) / y.size()});
    }
  r.paso("Su fórmula", con_punto(f.texto()));
  r.paso("Muestreo", std::to_string(n) + " muestras por hipercubo latino; índices de Sobol para repartir la variación");
  r.avisa("nota", "Las variables se sortean por separado. Si dos van juntas en la realidad, la variación verdadera es otra.");
  if (w > 0) r.graficos.push_back({"Distribución del resultado", "histograma", "m", "lineal", {{"f", "barras"}}, {}, {}, "Parte"});
  return r;
}

// ---------- Control de lluvia y caudal
Resultado control(const Datos& d, Contexto&) {
  Resultado r;
  const double A = d.num("area"), k = 86.4 / A;  // m³/s → mm/día
  const int ini = d.ent("inicio"), m0 = d.ent("mes_inicial");
  if (!fecha_valida(ini)) throw Error("dato", "La fecha de inicio no existe. Escríbala como AAAAMMDD.", "inicio");
  const long z0 = dia_corrido(ini / 10000, ini / 100 % 100, ini % 100);
  Vec P, E, Q;
  for (auto& f : d.tabla("series")) P.push_back(f[0]), E.push_back(f[1]), Q.push_back(f[2] * k);
  const int n = P.size();
  if (sin_nan(Q).size() < 200 || sin_nan(P).size() < 200) throw Error("pocos_datos", "Hacen falta al menos 200 días con lluvia y con caudal.", "series");
  int neg = 0, planos = 0, sube = 0, seg = 1;
  for (int i = 0; i < n; i++) {
    neg += P[i] < 0 || Q[i] < 0;
    if (i && Q[i] > 0 && Q[i] == Q[i - 1]) {
      if (++seg == 10) planos += 10;
      else if (seg > 10) planos++;
    } else
      seg = 1;
    // Sube más de la mitad sin lluvia en los cinco días anteriores
    if (i >= 5 && Q[i] > 1.5 * Q[i - 1] && Q[i] - Q[i - 1] > .05) {
      double s = 0;
      for (int j = 0; j <= 5; j++) s += std::isnan(P[i - j]) ? 99 : P[i - j];
      sube += s < 1;
    }
  }
  if (neg) r.avisa("grave", "Hay " + std::to_string(neg) + " días con valores negativos.", "series");
  // Desfase: correlación entre la lluvia y la subida del caudal de 0 a 10 días después
  auto& L = r.tabla("desfase", "Lluvia contra subida del caudal", {{"l", "Días después", "días"}, {"r", "Correlación", ""}});
  double mx = -2;
  int lb = 0;
  for (int l = 0; l <= 10; l++) {
    Vec u, v;
    for (int i = 1; i + l < n; i++)
      if (i + l >= 1 && !std::isnan(P[i]) && !std::isnan(Q[i + l]) && !std::isnan(Q[i + l - 1])) u.push_back(P[i]), v.push_back(std::max(0.0, Q[i + l] - Q[i + l - 1]));
    const double c = u.size() > 30 && desviacion(u) > 0 && desviacion(v) > 0 ? correlacion(u, v) : NaN;
    L.filas.push_back({(double)l, c});
    if (c > mx) mx = c, lb = l;
  }
  // Balance de cada año hidrológico
  struct An { double p = 0, e = 0, q = 0; int np = 0, ne = 0, nq = 0, n = 0; };
  std::map<int, An> G;
  for (int i = 0; i < n; i++) {
    const Fecha f = fecha(z0 + i);
    An& a = G[f.a + (m0 > 1 && f.m >= m0)];
    a.n++;
    if (!std::isnan(P[i])) a.p += P[i], a.np++;
    if (!std::isnan(E[i])) a.e += E[i], a.ne++;
    if (!std::isnan(Q[i])) a.q += Q[i], a.nq++;
  }
  auto& T = r.tabla("anios", "Balance de cada año", {{"a", "Año", ""}, {"p", "Lluvia", "mm"}, {"q", "Escorrentía", "mm"}, {"c", "Coeficiente", ""}, {"e", "ETP", "mm"}, {"d", "Lluvia menos escorrentía", "mm"}, {"m", "Duda (1: sí)", ""}});
  Vec ps, qs, es, cs;
  json serie = json::array();
  int imp = 0;
  for (auto& [a, x] : G) {
    if (x.np < 350 || x.nq < 350) continue;
    const double p = x.p * 365.25 / x.np, q = x.q * 365.25 / x.nq, e = x.ne >= 350 ? x.e * 365.25 / x.ne : NaN, c = q / p;
    const bool mal = q > p || (!std::isnan(e) && p - q > 1.1 * e);
    imp += mal;
    T.filas.push_back({(double)a, p, q, c, e, p - q, (double)mal});
    ps.push_back(p), qs.push_back(q), cs.push_back(c);
    if (!std::isnan(e)) es.push_back(e);
    serie.push_back({a, c});
  }
  if (ps.empty()) throw Error("pocos_datos", "Ningún año tiene al menos 350 días con lluvia y caudal.", "series");
  const double mp = media(ps), mq = media(qs), C = mq / mp;
  r.da("coeficiente", "Coeficiente de escorrentía", "", C);
  r.da("lluvia", "Lluvia media anual", "mm", mp);
  r.da("escorrentia", "Escorrentía media anual", "mm", mq);
  r.da("anios", "Años completos", "", ps.size());
  r.da("desfase", "El río responde a los", "días", lb);
  r.da("correlacion", "Correlación de la respuesta", "", mx);
  r.da("dudosos", "Años que no cuadran", "", imp);
  r.da("planos", "Días con el caudal repetido diez o más veces", "", planos);
  r.da("subidas", "Subidas del río sin lluvia", "", sube);
  if (es.size() == ps.size()) {  // curva de Fu: E/P = 1 + φ − (1 + φ^ω)^(1/ω)
    const double fi = media(es) / mp, ev = 1 - C;
    auto F = [&](double w) { return 1 + fi - std::pow(1 + std::pow(fi, w), 1 / w) - ev; };
    r.da("aridez", "Aridez ETP/P", "", fi);
    if (ev >= std::min(1.0, fi)) r.avisa("grave", C <= 0 ? "No escurre nada." : "Falta agua: la lluvia menos la escorrentía pasa de lo que puede evaporarse. Revise el área, la ETP o tomas aguas arriba.", "series");
    else if (ev <= 0) r.avisa("grave", "Escurre más agua de la que llueve. La lluvia está subestimada, el área está mal o entra agua de otra cuenca.", "area");
    else if (F(1.0001) < 0 && F(60) > 0) {
      const double w = raiz(F, 1.0001, 60);
      r.da("omega", "ω de Fu", "", w);
      if (w < 1.5 || w > 5) r.avisa("aviso", "La cuenca queda lejos de la curva de Budyko y Fu (ω = " + cifra(w, 3) + "; lo común es de 1.5 a 5). Revise los datos antes de calibrar.", "series");
    }
  }
  if (serie.size() >= 10) {
    const json z = Registro::uno().ejecuta("est.cambio", {{"serie", serie}, {"corte", "pettitt"}});
    double an = NaN, pp = NaN;
    for (auto& v : z["valores"]) {
      if (v["id"] == "anio" && v["v"].is_number()) an = v["v"];
      if (v["id"] == "pettitt_p" && v["v"].is_number()) pp = v["v"];
    }
    r.da("salto", "Año de cambio del coeficiente, Pettitt", "", an);
    r.da("salto_p", "Valor p del cambio", "", pp);
    if (pp < .05) r.avisa("aviso", "El coeficiente de escorrentía cambia hacia " + cifra(an) + ". Un modelo calibrado antes no vale después: revise la estación o si hay obras nuevas.", "series");
  }
  if (mx < .15) r.avisa("aviso", "El caudal casi no responde a la lluvia. Un modelo diario no tiene de dónde aprender.", "series");
  if (planos > .02 * n) r.avisa("aviso", "El caudal se repite igual muchos días: parece relleno o un nivel trabado.", "series");
  if (sube > 5) r.avisa("aviso", "El río sube " + std::to_string(sube) + " veces sin lluvia: puede haber descargas de embalse o lluvia que la estación no ve.", "series");
  const bool sirve = C > 0 && C < 1 && mx >= .15 && imp <= .2 * ps.size();
  r.avisa(sirve ? "nota" : "aviso", sirve ? "Los datos sirven para calibrar un modelo." : "Con estas dudas, primero corrija los datos y después calibre.");
  r.paso("Coeficiente", "C = ΣQ/ΣP", "C = " + cifra(C, 3));
  r.paso("Curva de Fu", "E/P = 1 + φ − (1 + φ^ω)^(1/ω), con φ = ETP/P");
  r.graficos.push_back({"Coeficiente de escorrentía de cada año", "anios", "a", "lineal", {{"c", "barras"}}, {}, {}, "Coeficiente"});
  r.graficos.push_back({"Respuesta del río a la lluvia", "desfase", "l", "lineal", {{"r", "barras"}}, {}, {}, "Correlación"});
  return r;
}
// ---------- Caudales desde cuencas vecinas
Resultado vecinas(const Datos& d, Contexto&) {
  Resultado r;
  const auto t = filas(d, "estaciones", 2, {0, 1, 2, 3, 4});
  const int n = t.size();
  for (auto& f : t)
    if (!(f[2] > 0 && f[3] > 0 && f[4] >= 0)) throw Error("dato", "Cada estación necesita área y lluvia mayores que cero, y su caudal medio.", "estaciones");
  const double x0 = d.num("este"), y0 = d.num("norte"), A0 = d.num("area"), P0 = d.num("lluvia"), e = d.num("exponente"), pd = d.num("potencia");
  // Traslada la columna c a un punto con las estaciones de I. met 0: la más cercana por área; 1: áreas; 2: áreas y lluvia
  auto lleva = [&](double x, double y, double A, double P, const std::vector<int>& I, int c, int met) {
    double s = 0, w = 0, dm = INF, v = 0;
    for (int i : I) {
      if (std::isnan(t[i][c])) continue;
      const double di = std::max(1e-6, std::hypot(t[i][0] - x, t[i][1] - y)), q = t[i][c] * std::pow(A / t[i][2], e) * (met == 2 ? P / t[i][3] : 1);
      if (met == 0) {
        if (di < dm) dm = di, v = q;
      } else {
        const double k = std::pow(di, -pd);
        s += k * q, w += k;
      }
    }
    return met == 0 ? (dm < INF ? v : NaN) : w > 0 ? s / w : NaN;
  };
  static const char* const N[] = {"La más cercana, por área", "Todas, por área", "Todas, por área y lluvia"};
  std::vector<int> todas(n);
  std::iota(todas.begin(), todas.end(), 0);
  auto& T = r.tabla("metodos", "Cuánto yerra cada método al quitar una estación", {{"q", "Caudal medio en el punto", "m³/s"}, {"e", "Error absoluto medio", "%"}, {"s", "Sesgo", "%"}, {"x", "Peor error", "%"}});
  int mejor = 2;
  double em = INF;
  auto& V = r.tabla("cruzada", "Cada estación calculada con las demás", {{"i", "Estación", ""}, {"q", "Medido", "m³/s"}, {"a", N[0], "m³/s"}, {"b", N[1], "m³/s"}, {"c", N[2], "m³/s"}});
  std::vector<Vec> C(n);
  for (int i = 0; i < n; i++) C[i] = {i + 1., t[i][4]};
  for (int m = 0; m < 3; m++) {
    double a = 0, s = 0, x = 0;
    int k = 0;
    for (int i = 0; i < n; i++) {
      std::vector<int> I;
      for (int j : todas)
        if (j != i) I.push_back(j);
      const double q = lleva(t[i][0], t[i][1], t[i][2], t[i][3], I, 4, m);
      C[i].push_back(q);
      if (t[i][4] > 0) {
        const double z = 100 * (q / t[i][4] - 1);
        a += std::fabs(z), s += z, x = std::max(x, std::fabs(z)), k++;
      }
    }
    if (k) a /= k, s /= k;
    T.filas.push_back({lleva(x0, y0, A0, P0, todas, 4, m), a, s, x}), T.rotulos.push_back(N[m]);
    if (a < em - 1e-9) em = a, mejor = m;
  }
  V.filas = C;
  const double q = T.filas[mejor][0];
  r.da("q", "Caudal medio en el punto", "m³/s", q);
  r.da("error", "Error que tuvo ese método en las estaciones", "%", em);
  r.da("especifico", "Caudal por km²", "L/s/km²", 1000 * q / A0);
  r.da("lamina", "Escorrentía anual", "mm", q * 31557.6 / A0);
  r.da("coeficiente", "Coeficiente de escorrentía", "", q * 31557.6 / A0 / P0);
  auto& D = r.tabla("duracion", "Caudal según el tiempo que se supera", {{"p", "Tiempo", "%"}, {"q", "Caudal en el punto", "m³/s"}});
  const double pr[] = {10, 50, 75, 90, 95};
  for (int k = 0; k < 5; k++)
    if (const double v = lleva(x0, y0, A0, P0, todas, 5 + k, mejor); !std::isnan(v)) D.filas.push_back({pr[k], v}), r.da("q" + cifra(pr[k]), "Caudal que se supera el " + cifra(pr[k]) + " % del tiempo", "m³/s", v);
  if (D.filas.size() > 1) r.graficos.push_back({"Curva de duración regional", "duracion", "p", "semilog", {{"q", "linea"}}, {}, {}, "Caudal"});
  r.avisa("nota", std::string("Se usó: ") + N[mejor] + ".");
  if (n < 4) r.avisa("aviso", "Con menos de 4 estaciones el error hallado dice poco.", "estaciones");
  if (em > 40) r.avisa("aviso", "El método yerra un " + cifra(em, 3) + " % en las propias estaciones. Tómelo como orden de magnitud.", "estaciones");
  if (q * 31557.6 / A0 > P0) r.avisa("grave", "En el punto escurriría más agua de la que llueve. Revise las lluvias y las áreas.", "lluvia");
  r.paso("Traslado", "Qi′ = Qi·(A/Ai)ⁿ·(P/Pi)");
  r.paso("Peso por distancia", "Q = Σ(Qi′/dᵖ)/Σ(1/dᵖ)");
  r.paso("Prueba", "Cada estación se calcula con las demás y se compara con lo medido");
  return r;
}
}  // namespace
void inscribe_propios(Registro& R) {
  std::vector<Vec> ej;
  {
    Azar g(5);
    for (int i = 0; i < 24; i++) {
      const double a = std::round(10 * (20 + 1480 * g.u() * g.u())) / 10, p = std::round(200 + 900 * g.u());
      ej.push_back({a, p, NaN, NaN, NaN, std::round(1000 * .0021 * std::pow(a, .84) * std::pow(p / 100, 1.35) * std::exp(.1 * g.n())) / 1000});
    }
  }
  R.inscribe({"mod.ecuacion", "Ajustar mi ecuación", M, "Propio", "Halla los coeficientes de una ecuación que usted escribe y dice cuánto se puede confiar en ellos.", "mín Σ[y − f(x; a, b, …)]²",
              {texto("ecuacion", "Ecuación", "y = a*x1^b*(x2/100)^c").nota("Las variables se llaman x1 a x5. Toda otra letra es un coeficiente. Se puede usar + − * / ^, raiz, exp, ln, log10, min, max y si(condición, a, b)."),
               tabla("datos", "Datos", {{"x1", "x1", ""}, {"x2", "x2", ""}, {"x3", "x3", ""}, {"x4", "x4", ""}, {"x5", "x5", ""}, {"y", "y", ""}}, ej).nota("Deje vacías las columnas que no use."), texto("partida", "Valores de partida", "a = 1, b = 1, c = 1").puede_faltar(), entero("remuestreos", "Remuestreos", "", 200, 0, 5000).usual()},
              {"El error está en y, no en las x."}, {"Con muchos coeficientes y pocos datos, cualquier ecuación parece buena: mire el R² con filas que no se usaron."}, {{"Marquardt, D. W. (1963). An algorithm for least-squares estimation of nonlinear parameters. J. SIAM, 11, 431-441.", "10.1137/0111030"}, {"Efron, B. y Tibshirani, R. (1993). An Introduction to the Bootstrap. Chapman & Hall.", ""}}}, ecuacion);
  R.inscribe({"mod.formula", "Incertidumbre de mi fórmula", M, "Propio", "Cuánto puede variar el resultado de una fórmula suya y qué dato lo causa.", "Y = f(X₁, X₂, …), con cada X al azar",
              {texto("ecuacion", "Fórmula", "Q = C*I*A/3.6"), texto("variables", "Variables, una por renglón", "C = triangular(0.25, 0.35, 0.5)\nI = lognormal(32, 6)\nA = 8.4").nota("normal(media, desviación), lognormal(media, desviación), uniforme(menor, mayor), triangular(menor, probable, mayor) o un número."),
               entero("muestras", "Muestras", "", 4096, 200, 200000).usual(), numero("limite", "Límite que no debe pasar", "", 35, -1e12, 1e12).puede_faltar()},
              {"Las variables no dependen unas de otras."}, {"El resultado vale lo que valgan las distribuciones que ponga."}, {{"Saltelli, A. et al. (2010). Variance based sensitivity analysis of model output. Comput. Phys. Commun., 181, 259-270.", "10.1016/j.cpc.2009.09.018"}}}, formula);
  std::vector<Vec> S;
  {
    Azar g(11);
    double a = 40;
    for (int i = 0; i < 1461; i++) {
      const double es = .5 + .5 * std::cos(2 * PI * (i - 45) / 365.25), p = g.u() < .1 + .55 * es ? std::round(-100 * std::log(g.u()) * (1.5 + 6 * es)) / 10 / 10 : 0, e = std::round(100 * (3.4 + .6 * std::cos(2 * PI * (i - 320) / 365.25))) / 100;
      a += p;
      const double et = std::min(a, e * a / (a + 60)), q0 = .11 * p * es;
      a -= et + q0;
      const double q = .013 * a;
      a -= q;
      S.push_back({p, e, std::round(1000 * (q + q0) * 375.354 / 86.4) / 1000});
    }
  }
  R.inscribe({"mod.control", "Control de lluvia y caudal", M, "Calibración", "Dice si la lluvia y el caudal cuadran entre sí antes de calibrar un modelo.", "C = ΣQ/ΣP;  E/P = 1 + φ − (1 + φ^ω)^(1/ω)",
              {tabla("series", "Series diarias", {{"p", "Lluvia", "mm"}, {"e", "ETP", "mm"}, {"q", "Observado", "m³/s"}}, S), numero("area", "Área de la cuenca", "km²", 375.354, .01, 200000), entero("inicio", "Primer día, AAAAMMDD", "", 20100101, 15000101, 23001231), entero("mes_inicial", "Mes en que empieza el año hidrológico", "", 9, 1, 12).usual()},
              {"En un año entero, el agua guardada cambia poco frente a la que llueve."}, {"Un balance que cuadra no prueba que los datos sean buenos."}, {{"Fu, B. P. (1981). On the calculation of the evaporation from land surface. Sci. Atmos. Sin., 5, 23-31.", ""}, {"Zhang, L. et al. (2004). A rational function approach for estimating mean annual evapotranspiration. Water Resour. Res., 40, W02502.", "10.1029/2003WR002710"}}}, control);
  R.inscribe({"hid.vecinas", "Caudal desde cuencas vecinas", "Hidrología", "Régimen", "Estima el caudal medio y la curva de duración de un punto sin aforo con varias estaciones cercanas, y mide cuánto yerra.", "Q = Σ[Qi·(A/Ai)ⁿ·(P/Pi)/dᵖ]/Σ(1/dᵖ)",
              {tabla("estaciones", "Estaciones", {{"x", "Este", "m"}, {"y", "Norte", "m"}, {"a", "Área", "km²"}, {"p", "Lluvia anual", "mm"}, {"q", "Caudal medio", "m³/s"}, {"q10", "Q10", "m³/s"}, {"q50", "Q50", "m³/s"}, {"q75", "Q75", "m³/s"}, {"q90", "Q90", "m³/s"}, {"q95", "Q95", "m³/s"}},
                     {{318200, 8664100, 980, 455, 4.6, 11.8, 2.9, 1.9, 1.35, 1.15}, {301500, 8691300, 1265, 520, 7.9, 19.4, 5.2, 3.6, 2.6, 2.2}, {342800, 8625400, 1840, 395, 6.1, 15.9, 3.7, 2.2, 1.5, 1.2}, {355100, 8597700, 2310, 410, 9.4, 24.6, 5.8, 3.4, 2.3, 1.9}, {289900, 8712600, 1130, 560, 8.1, 20.3, 5.5, 3.9, 2.9, 2.5}}),
               numero("este", "Este del punto", "m", 325000, -1e7, 1e7), numero("norte", "Norte del punto", "m", 8651000, -1e7, 1e8), numero("area", "Área en el punto", "km²", 1300, .01, 1e6), numero("lluvia", "Lluvia media anual en el punto", "mm", 430, .1, 20000), numero("exponente", "Exponente del área", "", 1, .3, 1.2).usual(), numero("potencia", "Potencia de la distancia", "", 2, 0, 6).usual()},
              {"Las cuencas se parecen en relieve, suelo y uso."}, {"Las tomas y los embalses de las estaciones se trasladan con ellas."}, {{"Blöschl, G. et al. (eds.) (2013). Runoff Prediction in Ungauged Basins. Cambridge University Press.", "10.1017/CBO9781139235761"}}}, vecinas);
}
}  // namespace ys
