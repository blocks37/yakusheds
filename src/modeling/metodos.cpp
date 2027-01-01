// YakuSheds · Modelación: simular, calibrar, varios objetivos, incertidumbre, sensibilidad y cuenca partida.
#include "../core/expresion.h"
#include "../core/hilos.h"
#include "../hydrology/nieve.h"
#include "busca.h"
#include "modelos.h"
namespace ys {
namespace {
const std::string M_ = "Modelación";
struct Bondad {
  double nse, kge, pbias, rmse;
  int n;
};
Bondad bondad(const Vec& o, const Vec& s, size_t a, size_t b, const std::function<double(double)>& t = nullptr) {
  double so = 0, ss = 0, vo = 0, vs = 0, c = 0, e = 0;
  int n = 0;
  auto x = [&](double v) { return t ? t(v) : v; };
  for (size_t i = a; i < b; i++)
    if (!std::isnan(o[i])) so += x(o[i]), ss += x(s[i]), n++;
  if (n < 10) return {NaN, NaN, NaN, NaN, n};
  const double mo = so / n, ms = ss / n;
  for (size_t i = a; i < b; i++)
    if (!std::isnan(o[i])) {
      const double p = x(o[i]), q = x(s[i]);
      vo += (p - mo) * (p - mo), vs += (q - ms) * (q - ms), c += (p - mo) * (q - ms), e += (p - q) * (p - q);
    }
  const double r = vs > 0 && vo > 0 ? c / std::sqrt(vo * vs) : 0;
  return {1 - e / vo, 1 - std::sqrt(std::pow(r - 1, 2) + std::pow(std::sqrt(vs / vo) - 1, 2) + std::pow(ms / mo - 1, 2)), 100 * (so - ss) / so, std::sqrt(e / n), n};
}
struct Series {
  Vec P, E, Qo, T;
  double k = 1, eps = 1e-3;  // k: m³/s por mm/día; eps: para los logaritmos
  bool hay = false;
  // Nieve
  std::string nieve = "no";
  double z = 0;
  std::vector<Franja> f;
  ParNieve pn;
  Topo topo;
};
Series series(const Datos& d) {
  Series s;
  s.k = d.num("area") / 86.4;
  auto t = d.tabla("series");
  double so = 0;
  int n = 0;
  for (size_t i = 0; i < t.size(); i++) {
    if (std::isnan(t[i][0]) || std::isnan(t[i][1])) throw Error("falta_dato", "El día " + std::to_string(i + 1) + " no tiene lluvia o ETP. El modelo no admite huecos en las entradas.", "series");
    if (t[i][0] < 0 || t[i][1] < 0) throw Error("dato", "El día " + std::to_string(i + 1) + " tiene lluvia o ETP negativa.", "series");
    s.P.push_back(t[i][0]), s.E.push_back(t[i][1]), s.Qo.push_back(t[i][2] / s.k);
    if (!std::isnan(t[i][2])) s.hay = true, so += t[i][2] / s.k, n++;
  }
  if (n) s.eps = std::max(1e-6, .01 * so / n);
  if (d.tiene("nieve") && d.op("nieve") != "no") {
    s.nieve = d.op("nieve");
    s.T = d.lista("temperatura");
    if (s.T.size() != s.P.size()) throw Error("dato", "La temperatura debe tener un valor por cada día de la serie.", "temperatura");
    for (size_t i = 0; i < s.T.size(); i++)
      if (std::isnan(s.T[i])) throw Error("falta_dato", "Falta la temperatura del día " + std::to_string(i + 1) + ".", "temperatura");
    s.z = d.num("z");
    for (auto& f : d.tabla("franjas")) {
      if (!(f[1] > 0) || std::isnan(f[0])) throw Error("dato", "Cada franja necesita altitud y un área mayor que cero.", "franjas");
      s.f.push_back({f[0], f[1]});
    }
    s.pn.cemaneige = s.nieve == "cemaneige";
    s.pn.grad_t = d.num("grad_t"), s.pn.grad_p = d.num("grad_p");
  }
  if (d.tiene("topografia")) {
    double a = 0;
    for (auto& f : d.tabla("topografia")) {
      if (std::isnan(f[0]) || !(f[1] > 0)) continue;
      s.topo.idx.push_back(f[0]), s.topo.area.push_back(f[1]), a += f[1];
    }
    if (s.topo.idx.size() < 3) throw Error("pocos_datos", "El índice topográfico necesita al menos 3 clases con área.", "topografia");
    for (double& x : s.topo.area) x /= a;
  }
  return s;
}
// Parámetros del modelo más los de la nieve
std::vector<Par> parametros(const Modelo& m, const std::string& nieve) {
  std::vector<Par> p = m.par;
  if (nieve == "grados") p.push_back({"factor", "Factor grados-día", "mm/°C/día", 4, .5, 15}), p.push_back({"t_nieve", "Nieva por debajo de", "°C", 1, -2, 4});
  if (nieve == "cemaneige") p.push_back({"ctg", "Inercia del calor de la nieve, CTG", "", .3, 0, 1}), p.push_back({"kf", "Factor de fusión, Kf", "mm/°C/día", 4, .5, 15});
  return p;
}
Vec corre(const Modelo& m, const Series& s, const Vec& x) {
  if (s.nieve == "no") return m.f(s.P, s.E, x, s.topo);
  ParNieve p = s.pn;
  const size_t n = m.par.size();
  if (p.cemaneige) p.inercia = x[n], p.k = x[n + 1];
  else p.factor = x[n], p.t_nieve = x[n + 1], p.t_fusion = 0;
  return m.f(nieve(s.P, s.T, s.z, s.f, p).agua, s.E, x, s.topo);
}
double real(const Par& p, double u) { return p.log ? std::exp(std::log(p.lo) + u * (std::log(p.hi) - std::log(p.lo))) : p.lo + u * (p.hi - p.lo); }
Vec reales(const std::vector<Par>& p, const Vec& u) {
  Vec x;
  for (size_t k = 0; k < p.size(); k++) x.push_back(real(p[k], u[k]));
  return x;
}
double objetivo(const std::string& o, const Series& s, const Vec& q, size_t a, size_t b) {
  auto lg = [&](double v) { return std::log(std::max(0.0, v) + s.eps); };
  auto rz = [](double v) { return std::sqrt(std::max(0.0, v)); };
  if (o == "nse") return bondad(s.Qo, q, a, b).nse;
  if (o == "nse_log") return bondad(s.Qo, q, a, b, lg).nse;
  if (o == "kge_raiz") return bondad(s.Qo, q, a, b, rz).kge;
  return bondad(s.Qo, q, a, b).kge;
}
void salida(Resultado& r, const Series& s, const Vec& q, size_t w) {
  auto& T = r.tabla("caudal", "Caudal", {{"t", "Día", ""}, {"p", "Lluvia", "mm"}, {"o", "Observado", "m³/s"}, {"s", "Simulado", "m³/s"}});
  double m = 0;
  for (size_t i = 0; i < q.size(); i++) {
    T.filas.push_back({(double)i + 1, s.P[i], s.Qo[i] * s.k, q[i] * s.k});
    if (i >= w) m += q[i] * s.k / (q.size() - w);
  }
  r.da("medio", "Caudal medio simulado", "m³/s", m);
  if (s.hay) r.graficos.push_back({"Caudal observado y simulado", "caudal", "t", "lineal", {{"p", "barras", true}, {"o", "linea"}, {"s", "linea"}}});
  else r.graficos.push_back({"Caudal simulado", "caudal", "t", "lineal", {{"p", "barras", true}, {"s", "linea"}}});
}
void nota_nieve(Resultado& r, const Series& s, const Vec& x, const Modelo& m) {
  if (s.nieve == "no") return;
  ParNieve p = s.pn;
  const size_t n = m.par.size();
  if (p.cemaneige) p.inercia = x[n], p.k = x[n + 1];
  else p.factor = x[n], p.t_nieve = x[n + 1], p.t_fusion = 0;
  auto a = nieve(s.P, s.T, s.z, s.f, p);
  r.da("parte_nieve", "Nieve en la precipitación", "%", a.lluvia > 0 ? 100 * a.nevada / a.lluvia : 0);
  auto& T = r.tabla("nieve", "Nieve en la cuenca", {{"t", "Día", ""}, {"manto", "Agua en la nieve", "mm"}, {"agua", "Lluvia y deshielo", "mm"}});
  for (size_t i = 0; i < a.manto.size(); i++) T.filas.push_back({i + 1.0, a.manto[i], a.agua[i]});
  r.graficos.push_back({"Nieve en la cuenca", "nieve", "t", "lineal", {{"manto", "area"}}});
}

Resultado simular(const Modelo& m, const Datos& d, Vec x = {}) {
  Resultado r;
  Series s = series(d);
  const size_t w = d.ent("calentamiento");
  if (w >= s.P.size()) throw Error("dato", "El calentamiento es más largo que la serie.", "calentamiento");
  const size_t dados = x.size();
  const auto PP = parametros(m, s.nieve);
  for (size_t i = dados; i < PP.size(); i++) x.push_back(d.num(PP[i].id));
  Vec q = corre(m, s, x);
  if (s.hay) {
    Bondad b = bondad(s.Qo, q, w, q.size());
    if (b.n >= 10) {
      r.da("nse", "NSE", "", b.nse);
      r.da("kge", "KGE", "", b.kge);
      r.da("pbias", "PBIAS", "%", b.pbias);
      r.da("rmse", "RMSE", "mm/día", b.rmse);
    }
  }
  salida(r, s, q, w);
  nota_nieve(r, s, x, m);
  if (w < 365) r.avisa("aviso", "Con menos de un año de calentamiento los almacenes iniciales influyen en el resultado.", "calentamiento");
  return r;
}
struct Tramo {
  size_t w = 0, c = 0, N = 0;
  size_t a = 0;  // primer día con que se calibra; lo medido antes y después comprueba
};
Tramo tramo(const Datos& d, const Series& s) {
  Tramo t{(size_t)d.ent("calentamiento"), 0, s.P.size()};
  if (t.w + 60 > t.N) throw Error("pocos_datos", "La serie es muy corta para calibrar.", "series");
  t.a = t.w, t.c = t.w + (size_t)((t.N - t.w) * d.num("parte") / 100);
  if (d.tiene("cal_fin") && d.ent("cal_fin") > 0) {  // un periodo elegido manda sobre el porcentaje
    t.a = std::max<long>(t.w, d.ent("cal_ini") - 1), t.c = std::min<size_t>(t.N, d.ent("cal_fin"));
    if (t.a >= t.c) throw Error("dato", "El periodo para calibrar termina antes de empezar, o cae en el calentamiento.", "cal_fin");
  }
  if (bondad(s.Qo, s.Qo, t.a, t.c).n < 30) throw Error("pocos_datos", "Hacen falta al menos 30 caudales observados en el tramo de calibración.", "series");
  return t;
}
void juzga(Resultado& r, const Series& s, const Vec& q, const Tramo& t) {
  Vec fuera = s.Qo;  // lo que no se usó para calibrar
  for (size_t i = t.a; i < t.c; i++) fuera[i] = NaN;
  const Bondad c1 = bondad(s.Qo, q, t.a, t.c), c2 = bondad(fuera, q, t.w, t.N);
  r.da("nse_c", "NSE en calibración", "", c1.nse);
  r.da("kge_c", "KGE en calibración", "", c1.kge);
  r.da("pbias_c", "PBIAS en calibración", "%", c1.pbias);
  if (c2.n >= 10) {
    r.da("nse_v", "NSE en comprobación", "", c2.nse);
    r.da("kge_v", "KGE en comprobación", "", c2.kge);
    r.da("pbias_v", "PBIAS en comprobación", "%", c2.pbias);
    if (const Bondad a = bondad(s.Qo, q, t.w, t.a), b = bondad(s.Qo, q, t.c, t.N); a.n >= 10 && b.n >= 10)
      r.da("kge_antes", "KGE antes del periodo de calibración", "", a.kge), r.da("kge_despues", "KGE después del periodo de calibración", "", b.kge);
    if (c2.kge < c1.kge - .2) r.avisa("aviso", "El modelo pierde mucho fuera del tramo con que se calibró. No lo use para predecir sin revisarlo.");
  } else
    r.avisa("aviso", "Sin tramo de comprobación no se sabe si el modelo predice.", "parte");
  if (c1.kge < .5 || (c2.n >= 10 && c2.kge < .5)) r.avisa("grave", "KGE menor que 0.5: el modelo no reproduce bien esta cuenca.");
  r.principal = c2.n >= 10 ? "kge_v" : "kge_c";
}
std::string nombre_busca(const std::string& a) { return a == "sce" ? "SCE-UA" : a == "ga" ? "Algoritmo genético" : a == "pso" ? "Enjambre de partículas" : "Evolución diferencial"; }

Resultado calibrar(const Modelo& m, const Datos& d, Contexto& ctx) {
  Resultado r;
  const Series s = series(d);
  const Tramo t = tramo(d, s);
  const std::string ob = d.op("objetivo"), al = d.op("algoritmo");
  const auto P = parametros(m, s.nieve);
  const Vec lo(P.size(), 0), hi(P.size(), 1);
  Series sc = s;  // para buscar no hace falta simular lo que viene después
  for (Vec* v : {&sc.P, &sc.E, &sc.Qo, &sc.T})
    if (v->size() > t.c) v->resize(t.c);
  auto B = busca(al, [&](const Vec& u) { return objetivo(ob, sc, corre(m, sc, reales(P, u)), t.a, t.c); }, lo, hi, d.ent("evaluaciones"), ctx);
  const Vec x = reales(P, B.x), q = corre(m, s, x);
  auto& T = r.tabla("parametros", "Parámetros", {{"n", "Número", ""}, {"v", "Valor", ""}, {"lo", "Mínimo buscado", ""}, {"hi", "Máximo buscado", ""}});
  for (size_t k = 0; k < P.size(); k++) {
    r.da(P[k].id, P[k].nombre, P[k].unidad, x[k]);
    T.filas.push_back({k + 1.0, x[k], P[k].lo, P[k].hi});
    T.rotulos.push_back(P[k].nombre);
    if (B.x[k] < 1e-3 || B.x[k] > 1 - 1e-3) r.avisa("aviso", P[k].id + " quedó en el borde de su intervalo: el modelo no encaja bien o falta información.");
  }
  juzga(r, s, q, t);
  salida(r, s, q, t.w);
  nota_nieve(r, s, x, m);
  auto& A = r.tabla("avance", "Avance de la búsqueda", {{"n", "Simulaciones", ""}, {"v", "Mejor valor", ""}});
  for (auto& [n, v] : B.avance) A.filas.push_back({(double)n, std::max(-1.0, v)});
  r.graficos.push_back({"Avance de la búsqueda", "avance", "n", "lineal", {{"v", "escalon"}}});
  if (t.a > t.w) r.da("primero_cal", "Calibración: primer día de la serie", "", t.a + 1.);
  r.da("ultimo_cal", "Calibración: último día de la serie", "", t.c);
  r.paso("Búsqueda", nombre_busca(al), std::to_string(B.n) + " simulaciones, semilla " + std::to_string(ctx.semilla));
  return r;
}

// ---------- El modelo del usuario, escrito con sus ecuaciones
struct Propio {
  Modelo m;
  Vec x;  // valores escritos
  std::vector<std::string> nom;
  struct Orden { int slot; Expresion e; };
  std::vector<Orden> ini, paso;
  int q = -1, et = -1;
  std::vector<int> est;
  // Corre la serie; si se pide, guarda todas las variables de cada día
  Vec corre(const Vec& P, const Vec& E, const Vec& par, std::vector<Vec>* todo = nullptr) const {
    Vec v(nom.size(), 0), Q(P.size());
    for (size_t i = 0; i < m.par.size(); i++) v[3 + i] = par[i];
    for (auto& o : ini) v[o.slot] = o.e(v);
    for (size_t t = 0; t < P.size(); t++) {
      v[0] = P[t], v[1] = E[t], v[2] = t + 1.;
      for (auto& o : paso) v[o.slot] = o.e(v);
      Q[t] = v[q];
      if (todo) todo->push_back(v);
    }
    return Q;
  }
};
Propio lee_modelo(const std::string& texto) {
  Propio M;
  M.nom = {"P", "E", "dia"};
  std::vector<std::string> sabe = M.nom;
  auto limpio = [](const std::string& s) {
    const size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
  };
  auto falla = [](const std::string& l, const std::string& q) { return Error("ecuacion", "En «" + l + "»: " + q, "modelo"); };
  auto solo = [&](const std::string& e, const std::string& l) {
    Expresion x(e);
    if (!x.variables().empty()) throw falla(l, "aquí va un número.");
    return x({});
  };
  std::vector<std::string> L;
  std::string l;
  for (char c : texto + "\n")
    if (c == '\n') {
      if (const size_t k = l.find('#'); k != std::string::npos) l.resize(k);
      if (!limpio(l).empty()) L.push_back(limpio(l));
      l.clear();
    } else
      l += c;
  auto nombre = [&](const std::string& n, const std::string& l) {
    if (n.empty() || std::isdigit((unsigned char)n[0]) || n.find_first_of(" ()+-*/^<>!,[]") != std::string::npos) throw falla(l, "a la izquierda del igual va un solo nombre.");
    if (n == "P" || n == "E" || n == "dia") throw falla(l, n + " es un dato: no se puede cambiar. Use otro nombre.");
  };
  struct E { std::string n, e, l; };
  std::vector<E> ini, paso;
  for (auto& r : L) {
    const bool par = r.rfind("parametro ", 0) == 0 || r.rfind("parámetro ", 0) == 0, es = r.rfind("estado ", 0) == 0;
    const std::string c = par || es ? r.substr(r.find(' ') + 1) : r;
    const size_t k = c.find('=');
    if (k == std::string::npos) throw falla(r, "falta el signo igual.");
    const std::string n = limpio(c.substr(0, k)), e = limpio(c.substr(k + 1));
    nombre(n, r);
    if (par) {
      const size_t a = e.find('['), b = e.find(']');
      if (a == std::string::npos || b == std::string::npos || e.find(',', a) == std::string::npos) throw falla(r, "escriba el intervalo entre corchetes: parametro k = 0.1 [0.01, 0.9].");
      const size_t co = e.find(',', a);
      const double v = solo(e.substr(0, a), r), lo = solo(e.substr(a + 1, co - a - 1), r), hi = solo(e.substr(co + 1, b - co - 1), r);
      if (!(lo < hi) || v < lo || v > hi) throw falla(r, "el valor debe quedar dentro del intervalo.");
      for (auto& p : M.m.par)
        if (p.id == n) throw falla(r, "ese parámetro ya está.");
      M.m.par.push_back({n, n, "", v, lo, hi, lo > 0 && hi / lo > 50}), M.x.push_back(v);
    } else
      (es ? ini : paso).push_back({n, e, r});
  }
  if (M.m.par.empty()) throw Error("ecuacion", "El modelo no tiene parámetros. Escriba, por ejemplo: parametro k = 0.1 [0.01, 0.9].", "modelo");
  if (M.m.par.size() > 20) throw Error("ecuacion", "El modelo tiene demasiados parámetros: 20 como mucho.", "modelo");
  for (auto& p : M.m.par) M.nom.push_back(p.id), sabe.push_back(p.id);
  auto slot = [&](const std::string& n) {
    for (size_t i = 0; i < M.nom.size(); i++)
      if (M.nom[i] == n) return (int)i;
    M.nom.push_back(n);
    return (int)M.nom.size() - 1;
  };
  std::vector<std::pair<int, E*>> oi, op;
  auto mira = [&](E& e) {
    const Expresion x(e.e);  // con nombre: su lista de variables debe seguir viva en el recorrido
    for (auto& v : x.variables())
      if (std::find(sabe.begin(), sabe.end(), v) == sabe.end()) throw falla(e.l, "«" + v + "» todavía no tiene valor. Póngalo antes, o declárelo como parametro o estado.");
  };
  for (auto& e : ini) {
    for (auto& p : M.m.par)
      if (p.id == e.n) throw falla(e.l, "ya es un parámetro.");
    mira(e);
    oi.push_back({slot(e.n), &e}), M.est.push_back(oi.back().first), sabe.push_back(e.n);
  }
  for (auto& e : paso) {
    for (auto& p : M.m.par)
      if (p.id == e.n) throw falla(e.l, "es un parámetro: no puede cambiar durante la serie.");
    mira(e);
    op.push_back({slot(e.n), &e});
    if (std::find(sabe.begin(), sabe.end(), e.n) == sabe.end()) sabe.push_back(e.n);
    if (e.n == "Q") M.q = op.back().first;
    if (e.n == "ET") M.et = op.back().first;
  }
  if (M.q < 0) throw Error("ecuacion", "El modelo no calcula Q. Un renglón debe empezar por Q = …, en mm por día.", "modelo");
  auto arma = [&](auto& de, auto& a) {
    for (auto& [s, e] : de) {
      Expresion x(e->e);
      x.ordena(M.nom);
      a.push_back({s, std::move(x)});
    }
  };
  arma(oi, M.ini), arma(op, M.paso);
  M.m.id = "propio", M.m.nombre = "Mi modelo";
  return M;
}
Resultado propio(const Datos& d, Contexto& ctx) {
  const Propio M = lee_modelo(d.op("modelo"));
  Modelo m = M.m;
  m.f = [&M](const Vec& P, const Vec& E, const Vec& x, const Topo&) {
    Vec q = M.corre(P, E, x);
    for (double& v : q)
      if (!std::isfinite(v)) v = 1e6;  // un modelo que se rompe pierde la búsqueda
    return q;
  };
  Resultado r = d.op("hacer") == "calibrar" ? calibrar(m, d, ctx) : simular(m, d, M.x);
  Vec x;
  for (auto& p : m.par) {
    double v = M.x[x.size()];
    for (auto& q : r.valores)
      if (q.id == p.id) v = q.v;
    x.push_back(v);
  }
  if (d.op("hacer") != "calibrar")
    for (size_t i = 0; i < x.size(); i++) r.da(m.par[i].id, m.par[i].nombre, "", x[i]);
  const Series s = series(d);
  Vec P = s.P;
  if (s.nieve == "no") {
    std::vector<Vec> V;
    const Vec q = M.corre(P, s.E, x, &V);
    for (size_t t = 0; t < V.size(); t++)
      for (double v : V[t])
        if (!std::isfinite(v)) throw Error("sin_solucion", "El modelo da un número imposible el día " + std::to_string(t + 1) + ". Revise divisiones por cero, raíces de negativos o almacenes que se vacían de más.", "modelo");
    if (*std::min_element(q.begin(), q.end()) < 0) r.avisa("grave", "El modelo da caudales negativos. Ponga un max(0, …) donde haga falta.", "modelo");
    std::vector<Columna> c{{"t", "Día", ""}};
    std::vector<int> id;
    for (size_t i = 3 + m.par.size(); i < M.nom.size(); i++) c.push_back({"v" + std::to_string(i), M.nom[i], ""}), id.push_back(i);
    auto& T = r.tabla("variables", "Variables del modelo", c);
    for (size_t t = 0; t < V.size(); t++) {
      Vec f{t + 1.};
      for (int i : id) f.push_back(V[t][i]);
      T.filas.push_back(f);
    }
    if (M.et >= 0 && !M.est.empty()) {  // ΣP = ΣET + ΣQ + cambio en los almacenes
      Vec v0(M.nom.size(), 0);
      for (size_t i = 0; i < x.size(); i++) v0[3 + i] = x[i];
      for (auto& o : M.ini) v0[o.slot] = o.e(v0);
      double b = 0, p = 0;
      for (size_t t = 0; t < V.size(); t++) b += P[t] - V[t][M.et] - q[t], p += P[t];
      for (int e : M.est) b -= V.back()[e] - v0[e];
      r.da("cierre", "Agua que falta en el balance", "mm", b);
      if (std::fabs(b) > .01 * p) r.avisa("aviso", "El balance no cierra: el modelo " + std::string(b > 0 ? "pierde " : "crea ") + cifra(std::fabs(b), 4) + " mm en la serie. Está bien solo si el agua sale de la cuenca por otro lado, o si algún estado no es un almacén en mm.", "modelo");
      r.paso("Balance", "ΣP − ΣET − ΣQ − ΔS", cifra(b, 4) + " mm");
    } else
      r.avisa("nota", "Llame ET a la evapotranspiración real y declare los almacenes como estado para que se compruebe el balance de agua.", "modelo");
  }
  return r;
}
// ---------- Qué modelo conviene, también en años secos (Klemeš, 1986)
Resultado comparar(const Datos& d, Contexto& ctx) {
  Resultado r;
  const Series s = series(d);
  const size_t w = d.ent("calentamiento"), N = s.P.size();
  const int na = N > w ? (N - w) / 365 : 0;
  if (na < 4) throw Error("pocos_datos", "Hacen falta al menos 4 años de 365 días después del calentamiento.", "series");
  std::vector<double> pa(na, 0);
  for (int a = 0; a < na; a++)
    for (int i = 0; i < 365; i++) pa[a] += s.P[w + a * 365 + i];
  std::vector<int> o(na);
  std::iota(o.begin(), o.end(), 0);
  std::sort(o.begin(), o.end(), [&](int a, int b) { return pa[a] > pa[b]; });
  std::vector<bool> hum(na, false), pri(na, false);
  for (int i = 0; i < na / 2; i++) hum[o[i]] = true;
  for (int i = 0; i < na / 2; i++) pri[i] = true;
  auto parte = [&](const std::vector<bool>& k, bool q) {  // solo deja los caudales de esos años
    Series z = s;
    for (size_t i = 0; i < N; i++) {
      const int a = i < w ? -1 : (int)((i - w) / 365);
      if (a < 0 || a >= na || k[a] != q) z.Qo[i] = NaN;
    }
    return z;
  };
  auto& A = r.tabla("anios", "Años de la serie", {{"a", "Año de la serie", ""}, {"p", "Lluvia", "mm"}, {"h", "Húmedo (1) o seco (0)", ""}});
  for (int a = 0; a < na; a++) A.filas.push_back({a + 1., pa[a], (double)hum[a]});
  std::vector<std::string> ids;
  for (auto& m : modelos())
    if (!m.topo && (d.op("modelos") == "todos" || m.id == "gr4j" || m.id == "gr5j" || m.id == "gr6j" || m.id == "hbv")) ids.push_back(m.id);
  const std::string ob = d.op("objetivo"), al = d.op("algoritmo");
  auto& T = r.tabla("modelos", "KGE con años que no se usaron para calibrar", {{"n", "Parámetros", ""}, {"m", "Segunda mitad de la serie", ""}, {"hs", "Calibrado en húmedos, probado en secos", ""}, {"sh", "Calibrado en secos, probado en húmedos", ""}, {"k", "Media de las tres", ""}, {"c", "En calibración, media", ""}, {"b", "Sesgo en secos", "%"}});
  double mk = -INF, ms = -INF;
  int bk = 0, bs = 0, hecho = 0;
  for (auto& id : ids) {
    const Modelo& m = modelo(id);
    const auto P = parametros(m, s.nieve);
    double c = 0, pb = NaN;
    Vec v;
    for (auto [k, q] : {std::pair{&pri, true}, {&hum, true}, {&hum, false}}) {
      const Series a = parte(*k, q), b = parte(*k, !q);
      Contexto x = ctx;
      const int h0 = hecho++;
      x.avance = [&, h0](double f) { return !ctx.avance || ctx.avance((h0 + f) / (3. * ids.size())); };
      const auto B = busca(al, [&](const Vec& u) { return objetivo(ob, a, corre(m, a, reales(P, u)), w, N); }, Vec(P.size(), 0), Vec(P.size(), 1), d.ent("evaluaciones"), x);
      const Vec z = corre(m, s, reales(P, B.x));
      const Bondad g = bondad(b.Qo, z, w, N), g1 = bondad(a.Qo, z, w, N);
      if (g.n < 30 || g1.n < 30) throw Error("pocos_datos", "Algún grupo de años tiene menos de 30 caudales observados.", "series");
      v.push_back(g.kge), c += g1.kge / 3;
      if (v.size() == 2) pb = g.pbias;
    }
    const double k = media(v);
    T.filas.push_back({(double)P.size(), v[0], v[1], v[2], k, c, -pb}), T.rotulos.push_back(m.nombre);
    const int i = T.filas.size() - 1;
    if (k > mk) mk = k, bk = i;
    if (v[1] > ms) ms = v[1], bs = i;
  }
  r.da("kge", "KGE medio del que mejor sale", "", mk);
  r.da("kge_seco", "KGE del mejor en años secos", "", ms);
  r.da("anios", "Años usados", "", na);
  r.da("lluvia_humedos", "Lluvia de los años húmedos", "mm", [&] { double t = 0; for (int i = 0; i < na / 2; i++) t += pa[o[i]] / (na / 2); return t; }());
  r.da("lluvia_secos", "Lluvia de los años secos", "mm", [&] { double t = 0; for (int i = na / 2; i < na; i++) t += pa[o[i]] / (na - na / 2); return t; }());
  r.avisa("nota", "El que mejor sale en conjunto: " + T.rotulos[bk] + ". En años secos: " + T.rotulos[bs] + ".");
  int cerca = 0;
  for (auto& f : T.filas) cerca += f[4] > mk - .02;
  if (cerca > 1) r.avisa("nota", "Hay " + std::to_string(cerca) + " modelos casi empatados. Elija el de menos parámetros.");
  if (mk < .5) r.avisa("grave", "Ningún modelo reproduce bien esta cuenca con años que no vio. Pase antes el Control de lluvia y caudal.", "series");
  else if (T.filas[bk][2] < T.filas[bk][1] - .2) r.avisa("aviso", "El modelo falla más en años secos. No lo use sin cuidado para sequías o cambio climático.", "series");
  if (na < 8) r.avisa("aviso", "Con " + std::to_string(na) + " años, cada grupo tiene pocos. El orden de los modelos puede cambiar con más datos.", "series");
  r.paso("Muestra partida", "Se calibra con la primera mitad y se prueba con la segunda");
  r.paso("Prueba diferencial", "Se calibra con los años húmedos y se prueba con los secos, y al revés");
  r.paso("Búsqueda", nombre_busca(al), std::to_string(d.ent("evaluaciones")) + " simulaciones en cada una");
  return r;
}

// ---------- Varios objetivos
Resultado pareto(const Datos& d, Contexto& ctx) {
  Resultado r;
  const std::string nm = d.op("modelo");
  const Modelo& m = modelo(nm);
  const Series s = series(d);
  const Tramo t = tramo(d, s);
  const auto P = parametros(m, s.nieve);
  const int NP = d.ent("poblacion"), G = d.ent("generaciones");
  auto F = nsga2([&](const Vec& u) {
    Vec q = corre(m, s, reales(P, u));
    return Vec{objetivo("kge", s, q, t.w, t.c), objetivo("nse_log", s, q, t.w, t.c)};
  }, Vec(P.size(), 0), Vec(P.size(), 1), NP, G, ctx);
  std::vector<Columna> c{{"i", "Solución", ""}, {"kge", "KGE, todo el caudal", ""}, {"nl", "NSE de logaritmos, caudales bajos", ""}};
  for (auto& p : P) c.push_back({p.id, p.nombre, p.unidad});
  auto& T = r.tabla("frente", "Soluciones que no se superan entre sí", c);
  int b = 0;
  double dm = INF;
  for (size_t i = 0; i < F.size(); i++) {
    Vec f{i + 1.0, F[i].f[0], F[i].f[1]};
    for (double v : reales(P, F[i].x)) f.push_back(v);
    T.filas.push_back(f);
    const double e = std::hypot(1 - F[i].f[0], 1 - F[i].f[1]);
    if (e < dm) dm = e, b = i;
  }
  const Vec x = reales(P, F[b].x), q = corre(m, s, x);
  r.da("soluciones", "Soluciones en el frente", "", F.size());
  r.da("kge_mejor", "Mejor KGE", "", F.front().f[0]);
  r.da("log_mejor", "Mejor NSE de logaritmos", "", F.back().f[1]);
  r.da("kge", "KGE de la solución intermedia", "", F[b].f[0]);
  r.da("nse_log", "NSE de logaritmos de la intermedia", "", F[b].f[1]);
  for (size_t k = 0; k < P.size(); k++) r.da(P[k].id, P[k].nombre, P[k].unidad, x[k]);
  juzga(r, s, q, t);
  r.graficos.push_back({"Crecidas contra estiaje", "frente", "kge", "lineal", {{"nl", "puntos"}}});
  salida(r, s, q, t.w);
  r.paso("NSGA-II", "dos objetivos: KGE del caudal y NSE de sus logaritmos", std::to_string(NP) + " miembros, " + std::to_string(G) + " generaciones");
  r.paso("Solución intermedia", "la más cercana a KGE = 1 y NSE = 1");
  return r;
}

// ---------- GLUE
Resultado glue(const Datos& d, Contexto& ctx) {
  Resultado r;
  const std::string nm = d.op("modelo");
  const Modelo& m = modelo(nm);
  const Series s = series(d);
  const Tramo t = tramo(d, s);
  const auto P = parametros(m, s.nieve);
  const int n = d.ent("muestras");
  const double um = d.num("umbral"), banda = d.num("banda") / 100;
  Azar g(ctx.semilla);
  auto U = hipercubo(n, (int)P.size(), g);
  Vec L(n);
  for (int a = 0; a < n; a += 64) {
    ctx.informa(.8 * a / n);
    en_paralelo(std::min(64, n - a), [&](int u, int v) {
      for (int i = u; i < v; i++) L[a + i] = objetivo("kge", s, corre(m, s, reales(P, U[a + i])), t.w, t.c);
    }, 1);
  }
  std::vector<int> K;
  for (int i = 0; i < n; i++)
    if (L[i] >= um) K.push_back(i);
  if (K.size() < 20) {
    Vec o = L;
    std::sort(o.rbegin(), o.rend());
    throw Error("no_converge", "Solo " + std::to_string(K.size()) + " juegos de parámetros pasan el límite de KGE. El mejor llega a " + cifra(o[0], 3) + ": baje el límite o pida más muestras.", "umbral");
  }
  std::sort(K.begin(), K.end(), [&](int a, int b) { return L[a] > L[b]; });
  if (K.size() > 2000) K.resize(2000);
  Vec w;
  double sw = 0;
  for (int i : K) w.push_back(L[i] - um + 1e-9), sw += w.back();
  for (double& v : w) v /= sw;
  std::vector<std::vector<float>> S(K.size());
  en_paralelo((int)K.size(), [&](int a, int b) {
    for (int i = a; i < b; i++) {
      Vec q = corre(m, s, reales(P, U[K[i]]));
      S[i].assign(q.begin(), q.end());
    }
  }, 1);
  const size_t N = s.P.size();
  Vec lo(N), me(N), hi(N);
  en_paralelo((int)N, [&](int a, int b) {
    std::vector<std::pair<float, double>> v(K.size());
    for (int j = a; j < b; j++) {
      for (size_t i = 0; i < K.size(); i++) v[i] = {S[i][j], w[i]};
      std::sort(v.begin(), v.end());
      auto cu = [&](double p) {
        double c = 0;
        for (auto& [q, z] : v)
          if ((c += z) >= p) return (double)q;
        return (double)v.back().first;
      };
      lo[j] = cu((1 - banda) / 2), me[j] = cu(.5), hi[j] = cu((1 + banda) / 2);
    }
  });
  auto cubre = [&](size_t a, size_t b) {
    int c = 0, k = 0;
    double an = 0, mo = 0;
    for (size_t i = a; i < b; i++)
      if (!std::isnan(s.Qo[i])) k++, c += s.Qo[i] >= lo[i] && s.Qo[i] <= hi[i], an += hi[i] - lo[i], mo += s.Qo[i];
    return k ? Vec{100.0 * c / k, an / k * s.k, 100 * an / mo} : Vec{NaN, NaN, NaN};
  };
  const Vec c1 = cubre(t.w, t.c), c2 = cubre(t.c, t.N);
  r.da("buenos", "Juegos que pasan el límite", "", (double)std::count_if(L.begin(), L.end(), [&](double v) { return v >= um; }));
  r.da("mejor", "Mejor KGE", "", L[K[0]]);
  r.da("dentro_c", "Mediciones dentro de la banda, calibración", "%", c1[0]);
  r.da("dentro_v", "Mediciones dentro de la banda, comprobación", "%", c2[0]);
  r.da("ancho", "Ancho medio de la banda", "m³/s", std::isnan(c2[1]) ? c1[1] : c2[1]);
  r.da("ancho_p", "Ancho entre caudal medio", "%", std::isnan(c2[2]) ? c1[2] : c2[2]);
  r.principal = std::isnan(c2[0]) ? "dentro_c" : "dentro_v";
  auto& T = r.tabla("banda", "Banda de caudales", {{"t", "Día", ""}, {"o", "Observado", "m³/s"}, {"m", "Mediana", "m³/s"}, {"lo", "Límite bajo", "m³/s"}, {"hi", "Límite alto", "m³/s"}});
  for (size_t i = 0; i < N; i++) T.filas.push_back({i + 1.0, s.Qo[i] * s.k, me[i] * s.k, lo[i] * s.k, hi[i] * s.k});
  auto& Q = r.tabla("parametros", "Lo que los datos enseñan de cada parámetro", {{"n", "Parámetro", ""}, {"lo", "Límite bajo", ""}, {"m", "Mediana", ""}, {"hi", "Límite alto", ""}, {"u_lo", "Bajo, en su intervalo", ""}, {"u_m", "Mediana, en su intervalo", ""}, {"u_hi", "Alto, en su intervalo", ""}});
  for (size_t k = 0; k < P.size(); k++) {
    std::vector<std::pair<double, double>> v;
    for (size_t i = 0; i < K.size(); i++) v.push_back({U[K[i]][k], w[i]});
    std::sort(v.begin(), v.end());
    auto cu = [&](double p) {
      double c = 0;
      for (auto& [x, z] : v)
        if ((c += z) >= p) return x;
      return v.back().first;
    };
    const double a = cu((1 - banda) / 2), b = cu(.5), c = cu((1 + banda) / 2);
    Q.filas.push_back({k + 1.0, real(P[k], a), real(P[k], b), real(P[k], c), a, b, c});
    Q.rotulos.push_back(P[k].id);
    if (c - a > .8 * banda) r.avisa("nota", P[k].id + " no queda definido con estos datos: casi cualquier valor sirve.");
  }
  auto& D = r.tabla("nube", "Cada juego de parámetros", [&] {
    std::vector<Columna> c{{"kge", "KGE", ""}};
    for (auto& p : P) c.push_back({p.id, p.nombre, p.unidad});
    return c;
  }());
  for (size_t i = 0; i < K.size(); i++) {
    Vec f{L[K[i]]};
    for (double v : reales(P, U[K[i]])) f.push_back(v);
    D.filas.push_back(f);
  }
  r.graficos.push_back({"Banda y caudal observado", "banda", "t", "lineal", {{"lo", "banda_inf"}, {"hi", "banda_sup"}, {"m", "linea"}, {"o", "linea"}}});
  r.graficos.push_back({"Lo que los datos enseñan de cada parámetro", "parametros", "n", "clases", {{"u_lo", "banda_inf"}, {"u_hi", "banda_sup"}, {"u_m", "puntos"}}});
  for (size_t k = 0; k < std::min<size_t>(P.size(), 4); k++) r.graficos.push_back({"KGE según " + P[k].id, "nube", P[k].id, P[k].log ? "log" : "lineal", {{"kge", "puntos"}}});
  r.avisa("aviso", "La banda depende del límite de KGE que se elige. No es un intervalo de confianza: solo dice qué caudales dan los juegos de parámetros que se aceptan.", "umbral");
  r.paso("Peso de cada juego", "wᵢ = (KGEᵢ − límite)/Σ(KGE − límite)", std::to_string(n) + " muestras, semilla " + std::to_string(ctx.semilla));
  return r;
}

// ---------- Sensibilidad de los parámetros
Resultado sensibilidad(const Datos& d, Contexto& ctx) {
  Resultado r;
  const std::string nm = d.op("modelo");
  const Modelo& m = modelo(nm);
  const Series s = series(d);
  const auto P = parametros(m, s.nieve);
  const size_t w = d.ent("calentamiento"), N = s.P.size();
  const std::string so = d.op("sobre");
  if (w + 60 > N) throw Error("pocos_datos", "La serie es muy corta.", "series");
  if ((so == "kge" || so == "nse_log") && !s.hay) throw Error("falta_dato", "Para medir la sensibilidad del ajuste hace falta el caudal observado.", "series");
  auto f = [&](const Vec& u) {
    Vec q = corre(m, s, reales(P, u));
    if (so == "kge" || so == "nse_log") return std::max(-1.0, objetivo(so, s, q, w, N));
    Vec c(q.begin() + w, q.end());
    return (so == "medio" ? media(c) : cuantil(c, so == "alto" ? .99 : .05)) * s.k;
  };
  const int k = P.size(), n = d.ent("muestras");
  const bool mo = d.op("metodo") == "morris";
  auto& T = r.tabla("indices", "Sensibilidad", mo ? std::vector<Columna>{{"n", "Parámetro", ""}, {"a", "Efecto medio μ*", ""}, {"b", "Interacción σ", ""}, {"mu", "Efecto con signo μ", ""}}
                                                  : std::vector<Columna>{{"n", "Parámetro", ""}, {"a", "Por sí solo, S₁", ""}, {"b", "Con sus combinaciones, S_T", ""}, {"ea", "Error de S₁", ""}, {"eb", "Error de S_T", ""}});
  Vec orden;
  if (mo) {
    auto M = morris(f, k, n, ctx);
    for (int i = 0; i < k; i++) T.filas.push_back({i + 1.0, M.mu_abs[i], M.sigma[i], M.mu[i]});
    orden = M.mu_abs;
    r.da("simulaciones", "Simulaciones", "", n * (k + 1));
    r.paso("Morris", "EEᵢ = [f(x + Δeᵢ) − f(x)]/Δ;  μ* = media|EE|", std::to_string(n) + " trayectorias");
  } else {
    auto S = sobol(f, k, n, ctx);
    double me = 0;
    for (int i = 0; i < k; i++) T.filas.push_back({i + 1.0, S.s1[i], S.st[i], S.s1_err[i], S.st_err[i]}), me = std::max(me, S.st_err[i]);
    orden = S.st;
    r.da("simulaciones", "Simulaciones", "", n * (k + 2.0));
    if (me > .1) r.avisa("aviso", "El error de muestreo llega a " + cifra(me, 2) + ": pida más muestras.", "muestras");
    r.paso("Sobol", "S₁ = V[E(Y|Xᵢ)]/V(Y);  S_T = 1 − V[E(Y|X sin Xᵢ)]/V(Y)", std::to_string(n) + " muestras por matriz");
  }
  for (auto& p : P) T.rotulos.push_back(p.id);
  int b = std::max_element(orden.begin(), orden.end()) - orden.begin();
  const double mx = orden[b];
  std::string poco;
  for (int i = 0; i < k; i++) {
    r.da(P[i].id, P[i].nombre, "", orden[i]);
    if (orden[i] < .05 * mx) poco += (poco.empty() ? "" : ", ") + P[i].id;
  }
  r.principal = P[b].id;
  if (!poco.empty()) r.avisa("nota", "Casi no influyen: " + poco + ". Se pueden fijar para calibrar más rápido.");
  r.graficos.push_back({"Cuánto pesa cada parámetro", "indices", "n", "clases", {{"a", "barras"}, {"b", "barras"}}});
  return r;
}

// ---------- Cuenca partida en subcuencas
Resultado semi(const Datos& d, Contexto& ctx) {
  Resultado r;
  const std::string nm = d.op("modelo");
  const Modelo& m = modelo(nm);
  struct S {
    double a, l, fp, fe;
  };
  std::vector<S> C;
  double A = 0;
  for (auto& f : d.tabla("subcuencas")) {
    if (!(f[0] > 0) || !(f[1] >= 0)) throw Error("dato", "Cada subcuenca necesita área y distancia a la salida.", "subcuencas");
    C.push_back({f[0], f[1], std::isnan(f[2]) ? 1 : f[2], std::isnan(f[3]) ? 1 : f[3]});
    A += f[0];
  }
  Series s;
  s.k = A / 86.4;
  double so = 0;
  int no = 0;
  for (auto& f : d.tabla("series")) {
    if (std::isnan(f[0]) || std::isnan(f[1])) throw Error("falta_dato", "Falta lluvia o ETP en el día " + std::to_string(s.P.size() + 1) + ".", "series");
    s.P.push_back(f[0]), s.E.push_back(f[1]), s.Qo.push_back(f[2] / s.k);
    if (!std::isnan(f[2])) so += f[2] / s.k, no++, s.hay = true;
  }
  if (no) s.eps = std::max(1e-6, .01 * so / no);
  auto P = m.par;
  P.push_back({"v", "Velocidad del agua en el río", "m/s", 1.2, .1, 5, true});
  const size_t N = s.P.size();
  std::vector<Vec> PP(C.size()), EE(C.size());
  for (size_t j = 0; j < C.size(); j++)
    for (size_t i = 0; i < N; i++) PP[j].push_back(s.P[i] * C[j].fp), EE[j].push_back(s.E[i] * C[j].fe);
  auto sim = [&](const Vec& x, std::vector<Vec>* cada = nullptr) {
    Vec q(N, 0);
    for (size_t j = 0; j < C.size(); j++) {
      Vec u = m.f(PP[j], EE[j], x, s.topo);
      const double lag = C[j].l / (x.back() * 86.4);  // días
      const int k = (int)lag;
      const double w = lag - k;
      for (size_t i = 0; i < N; i++) q[i] += C[j].a / A * ((1 - w) * (i >= (size_t)k ? u[i - k] : u[0]) + w * (i > (size_t)k ? u[i - k - 1] : u[0]));
      if (cada) cada->push_back(u);
    }
    return q;
  };
  Vec x;
  Tramo t{(size_t)d.ent("calentamiento"), 0, N};
  if (d.op("usar") == "dados") {
    x = d.lista("parametros");
    if (x.size() != P.size()) {
      std::string l;
      for (auto& p : P) l += (l.empty() ? "" : ", ") + p.id;
      throw Error("dato", "Hacen falta " + std::to_string(P.size()) + " parámetros, en este orden: " + l + ".", "parametros");
    }
    if (t.w >= N) throw Error("dato", "El calentamiento es más largo que la serie.", "calentamiento");
    Vec q = sim(x);
    if (s.hay) {
      const Bondad b = bondad(s.Qo, q, t.w, N);
      r.da("kge", "KGE", "", b.kge);
      r.da("nse", "NSE", "", b.nse);
      r.da("pbias", "PBIAS", "%", b.pbias);
    }
  } else {
    t = tramo(d, s);
    auto B = busca(d.op("algoritmo"), [&](const Vec& u) { return objetivo(d.op("objetivo"), s, sim(reales(P, u)), t.w, t.c); }, Vec(P.size(), 0), Vec(P.size(), 1), d.ent("evaluaciones"), ctx);
    x = reales(P, B.x);
    r.paso("Búsqueda", nombre_busca(d.op("algoritmo")), std::to_string(B.n) + " simulaciones");
  }
  for (size_t k = 0; k < P.size(); k++) r.da(P[k].id, P[k].nombre, P[k].unidad, x[k]);
  std::vector<Vec> U;
  Vec q = sim(x, &U);
  if (d.op("usar") != "dados") juzga(r, s, q, t);
  salida(r, s, q, t.w);
  auto& T = r.tabla("subcuencas", "Cada subcuenca", {{"n", "Subcuenca", ""}, {"a", "Área", "km²"}, {"q", "Caudal medio", "m³/s"}, {"e", "Escorrentía", "mm/año"}, {"lag", "Viaje hasta la salida", "h"}, {"p", "Parte del caudal", "%"}});
  const double qt = media(Vec(q.begin() + t.w, q.end())) * s.k;
  for (size_t j = 0; j < C.size(); j++) {
    const double e = media(Vec(U[j].begin() + t.w, U[j].end())), v = e * C[j].a / 86.4;
    T.filas.push_back({j + 1.0, C[j].a, v, e * 365.25, C[j].l / (x.back() * 3.6), 100 * v / qt});
  }
  r.graficos.push_back({"Lo que aporta cada subcuenca", "subcuencas", "n", "clases", {{"q", "barras"}}});
  r.paso("Cuenca partida", "Q(t) = Σ (Aⱼ/A)·qⱼ(t − Lⱼ/v)", std::to_string(C.size()) + " subcuencas con los mismos parámetros");
  return r;
}
}  // namespace

void inscribe_modeling(Registro& R) {
  std::vector<Vec> S;
  Vec Te;
  {
    Azar g(11);
    Vec P, E;
    for (int i = 0; i < 1096; i++) {
      double e = 2.6 + .9 * std::sin(2 * PI * (i - 80) / 365.25), m = std::max(0.0, std::cos(2 * PI * (i - 45) / 365.25));
      P.push_back(g.u() < .08 + .6 * m ? std::round(-10 * (1.5 + 8 * m) * std::log(g.u())) / 10 : 0);
      E.push_back(std::round(100 * e) / 100);
    }
    Vec q = gr4j(P, E, {320, -.6, 70, 1.8});
    for (int i = 0; i < 1096; i++) S.push_back({P[i], E[i], std::round(1000 * q[i] * 375.354 / 86.4 * (1 + .12 * g.n())) / 1000});
    for (int i = 0; i < 1096; i++) Te.push_back(std::round(10 * (6 + 2.5 * std::cos(2 * PI * (i - 20) / 365.25) + 1.2 * g.n())) / 10);
  }
  const auto T = tabla("series", "Series diarias", {{"p", "Lluvia", "mm"}, {"e", "ETP", "mm"}, {"q", "Observado", "m³/s"}}, S), A = numero("area", "Área de la cuenca", "km²", 375.354, .01, 200000), W = entero("calentamiento", "Días de calentamiento", "días", 365, 0, 3650).usual();
  const auto NI = opcion("nieve", "Nieve", {{"no", "No contar la nieve"}, {"cemaneige", "CemaNeige"}, {"grados", "Grados-día"}}).usual();
  const std::vector<Entrada> NV{NI, lista("temperatura", "Temperatura media de cada día", "°C", Te).si("nieve=grados|cemaneige"), numero("z", "Altitud de esa temperatura", "m", 4000, -100, 7000).si("nieve=grados|cemaneige"),
                                tabla("franjas", "Franjas de altitud", {{"z", "Altitud media", "m"}, {"a", "Área", "km²"}}, {{3400, 60}, {4000, 120}, {4500, 130}, {5000, 65}}).si("nieve=grados|cemaneige"), numero("grad_t", "Cambio de temperatura con la altura", "°C/km", -6.5, -10, 2).si("nieve=grados|cemaneige").usual(),
                                numero("grad_p", "Cambio de precipitación con la altura", "%/100 m", 2, -10, 30).si("nieve=grados|cemaneige").usual()};
  std::vector<Vec> TP;
  for (int i = 0; i < 14; i++) TP.push_back({4 + i * .8, std::round(1000 * std::exp(-std::pow((i - 3.2) / 2.7, 2))) / 10});
  const auto TO = tabla("topografia", "Índice topográfico de la cuenca", {{"i", "ln(a/tan β)", ""}, {"a", "Parte del área", "%"}}, TP);
  const auto OB = opcion("objetivo", "Que se parezca en", {{"kge", "Todo el caudal (KGE)"}, {"nse", "Las crecidas (NSE)"}, {"nse_log", "El estiaje (NSE de logaritmos)"}, {"kge_raiz", "Un punto medio (KGE de raíces)"}}).usual(),
             AL = opcion("algoritmo", "Búsqueda", {{"de", "Evolución diferencial"}, {"sce", "SCE-UA"}, {"ga", "Algoritmo genético"}, {"pso", "Enjambre de partículas"}}).usual(), PT = numero("parte", "Parte de la serie para calibrar", "%", 60, 20, 100).usual(), EV = entero("evaluaciones", "Simulaciones de la búsqueda", "", 4000, 200, 200000).usual();
  const Fuente KGE{"Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91.", "10.1016/j.jhydrol.2009.08.003"},
      KLE{"Klemeš, V. (1986). Operational testing of hydrological simulation models. Hydrol. Sci. J., 31, 13-24.", "10.1080/02626668609491024"}, CEMA{"Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187.", "10.1016/j.jhydrol.2014.04.058"};
  const std::vector<Fuente> BUS{{"Storn, R. y Price, K. (1997). Differential evolution: a simple and efficient heuristic for global optimization over continuous spaces. J. Glob. Optim., 11, 341-359.", "10.1023/A:1008202821328"},
                                {"Duan, Q., Sorooshian, S. y Gupta, V. (1992). Effective and efficient global optimization for conceptual rainfall-runoff models. Water Resour. Res., 28, 1015-1031.", "10.1029/91WR02985"},
                                {"Deb, K. y Agrawal, R. B. (1995). Simulated binary crossover for continuous search space. Complex Systems, 9, 115-148.", ""},
                                {"Clerc, M. y Kennedy, J. (2002). The particle swarm: explosion, stability, and convergence in a multidimensional complex space. IEEE Trans. Evol. Comput., 6, 58-73.", "10.1109/4235.985692"}};
  for (auto& m : modelos()) {
    std::vector<Entrada> e{T, A};
    for (auto& p : m.par) e.push_back(numero(p.id, p.nombre, p.unidad, p.ejemplo, p.lo - (p.lo < 0 ? 20 : p.log ? p.lo * .9 : 0), p.id == "BETA" || p.hi > 1 ? p.hi * 3 : 1).exige_origen());
    if (m.topo) e.push_back(TO);
    for (auto& v : NV) e.push_back(v);
    e.push_back(numero("factor", "Factor grados-día", "mm/°C/día", 4, .1, 20).si("nieve=grados").exige_origen());
    e.push_back(numero("t_nieve", "Nieva por debajo de", "°C", 1, -3, 5).si("nieve=grados"));
    e.push_back(numero("ctg", "Inercia del calor de la nieve, CTG", "", .3, 0, 1).si("nieve=cemaneige"));
    e.push_back(numero("kf", "Factor de fusión, Kf", "mm/°C/día", 4, .1, 20).si("nieve=cemaneige").exige_origen());
    e.push_back(W);
    auto F = m.fuentes;
    F.push_back(CEMA);
    R.inscribe({"mod." + m.id, m.nombre + ": simular", M_, "Lluvia-caudal", m.proposito, m.ecuacion, e, m.supuestos, m.limites, F}, [&m](const Datos& d, Contexto&) { return simular(m, d); });
    std::vector<Entrada> c{T, A, OB, AL, PT, entero("cal_ini", "Calibrar desde el día", "", 0, 0, 200000).usual(),
                           entero("cal_fin", "Calibrar hasta el día", "", 0, 0, 200000).usual().nota("Con cero vale el porcentaje. Con un periodo, todo lo demás sirve para comprobar: lo de antes y lo de después."), EV};
    if (m.topo) c.push_back(TO);
    for (auto& v : NV) c.push_back(v);
    c.push_back(W);
    F.push_back(KGE), F.push_back(KLE);
    for (auto& b : BUS) F.push_back(b);
    R.inscribe({"mod." + m.id + "_calibrar", m.nombre + ": calibrar y comprobar", M_, "Lluvia-caudal", "Busca los " + std::to_string(m.par.size()) + " parámetros con una parte de la serie y los comprueba con la otra.", "máx KGE = 1 − √[(r − 1)² + (α − 1)² + (β − 1)²]", c, m.supuestos, m.limites, F},
               [&m](const Datos& d, Contexto& x) { return calibrar(m, d, x); });
  }
  std::vector<Opcion> O;
  for (auto& m : modelos()) O.push_back({m.id, m.nombre});
  const Entrada MO = opcion("modelo", "Modelo", O);
  {
    std::vector<Vec> S6;  // seis años inventados con un modelo, para que el ejemplo tenga años secos y húmedos
    Azar g(21);
    Vec P, E;
    for (int i = 0; i < 2555; i++) {
      const double es = .5 + .5 * std::cos(2 * PI * (i - 45) / 365.25), an[] = {1, 1.35, .6, 1.15, .55, 1.3, .8};
      P.push_back(g.u() < .08 + .55 * es ? std::round(-100 * std::log(g.u()) * (1 + 6 * es) * an[i / 365 % 7]) / 100 : 0);
      E.push_back(std::round(100 * (3.3 + .6 * std::cos(2 * PI * (i - 320) / 365.25))) / 100);
    }
    const Vec q = gr4j(P, E, {320, -.6, 70, 1.8});
    for (size_t i = 0; i < P.size(); i++) S6.push_back({P[i], E[i], std::round(1000 * q[i] * 375.354 / 86.4 * (1 + .1 * g.n())) / 1000});
    Entrada T6 = T;
    T6.ejemplo = S6;
    std::vector<Entrada> c{T6, A, opcion("modelos", "Modelos", {{"rapidos", "GR4J, GR5J, GR6J y HBV"}, {"todos", "Todos, salvo TOPMODEL"}}).usual(), OB, AL, entero("evaluaciones", "Simulaciones de cada búsqueda", "", 1200, 200, 50000).usual()};
    for (auto& v : NV) c.push_back(v);
    c.push_back(W);
    R.inscribe({"mod.comparar", "Comparar modelos, también en años secos", M_, "Calibración", "Calibra varios modelos con unos años y los prueba con otros: la segunda mitad, los secos y los húmedos.", "Klemeš: muestra partida y prueba diferencial", c,
                {"Los años se cuentan de 365 en 365 días desde que acaba el calentamiento."}, {"Un modelo que gana aquí puede perder en otra cuenca."}, {KLE, KGE}}, comparar);
    const std::string EC = "# Un suelo y un acuífero. P y E llegan en mm por día\nparametro Smax = 250 [50, 1500]\nparametro b = 2 [0.5, 6]\nparametro c = 0.05 [0.001, 0.5]\nparametro k = 0.03 [0.002, 0.3]\nestado S = 0.5*Smax\nestado G = 10\nPe = P*min(1, S/Smax)^b\nET = min(S + P - Pe, E*S/Smax)\nS = S + P - Pe - ET\nD = c*S*S/Smax\nS = S - D\nX = max(0, S - Smax)\nS = S - X\nG = G + D\nQb = k*G\nG = G - Qb\nQ = Pe + X + Qb";
    Entrada TP = T;
    {
      std::vector<Vec> S7 = S;
      Vec P, E;
      for (auto& f : S7) P.push_back(f[0]), E.push_back(f[1]);
      const Propio m = lee_modelo(EC);
      const Vec q = m.corre(P, E, m.x);
      for (size_t i = 0; i < S7.size(); i++) S7[i][2] = std::round(1000 * q[i] * 375.354 / 86.4 * (1 + .12 * g.n())) / 1000;
      TP.ejemplo = S7;
    }
    std::vector<Entrada> e{TP, A, texto("modelo", "Ecuaciones, una por renglón", EC)
                                       .nota("P es la lluvia, E la ETP y Q el caudal, en mm por día. Un «estado» guarda su valor de un día a otro."),
                           opcion("hacer", "Qué hacer", {{"simular", "Simular con los valores escritos"}, {"calibrar", "Buscar los parámetros"}})};
    auto si = [](Entrada q, const char* x) { return q.si(x); };
    for (auto& q : {OB, AL, PT, EV}) e.push_back(si(q, "hacer=calibrar"));
    for (auto& v : NV) e.push_back(v);
    e.push_back(numero("factor", "Factor grados-día", "mm/°C/día", 4, .1, 20).si("nieve=grados").exige_origen());
    e.push_back(numero("t_nieve", "Nieva por debajo de", "°C", 1, -3, 5).si("nieve=grados"));
    e.push_back(numero("ctg", "Inercia del calor de la nieve, CTG", "", .3, 0, 1).si("nieve=cemaneige"));
    e.push_back(numero("kf", "Factor de fusión, Kf", "mm/°C/día", 4, .1, 20).si("nieve=cemaneige").exige_origen());
    e.push_back(W);
    R.inscribe({"mod.propio", "Escribir mi modelo", M_, "Propio", "Sus propias ecuaciones de cuenca, simuladas día a día, calibradas y comprobadas con el caudal medido.", "S(t+1) = S(t) + P − ET − Q", e,
                {"Las ecuaciones se calculan en el orden en que están escritas."}, {"El programa comprueba el balance de agua, no si las ecuaciones tienen sentido en su cuenca."}, {KGE, KLE}}, propio);
  }
  Entrada TT = TO;
  TT.si("modelo=topmodel");
  auto junta = [&](std::vector<Entrada> a, std::vector<Entrada> b) {
    for (auto& v : NV) a.push_back(v);
    a.push_back(TT);
    for (auto& v : b) a.push_back(v);
    a.push_back(W);
    return a;
  };
  R.inscribe({"mod.varios_objetivos", "Calibrar con dos objetivos: NSGA-II", M_, "Calibración", "Busca a la vez el mejor ajuste en crecidas y en estiaje, y enseña cuánto se pierde en uno por ganar en el otro.", "máx {KGE(Q), NSE(ln Q)}",
              junta({MO, T, A}, {PT, entero("poblacion", "Miembros", "", 40, 8, 400).usual(), entero("generaciones", "Generaciones", "", 50, 2, 2000).usual()}), {"La mejor solución depende de para qué se usará el modelo."}, {"Tarda más que calibrar con un objetivo."},
              {{"Deb, K., Pratap, A., Agarwal, S. y Meyarivan, T. (2002). A fast and elitist multiobjective genetic algorithm: NSGA-II. IEEE Trans. Evol. Comput., 6, 182-197.", "10.1109/4235.996017"}, KGE}},
             pareto);
  R.inscribe({"mod.glue", "Incertidumbre del modelo: GLUE", M_, "Incertidumbre", "Banda de caudales que dan todos los juegos de parámetros que se aceptan como buenos.", "wᵢ ∝ KGEᵢ − límite, si KGEᵢ ≥ límite",
              junta({MO, T, A}, {PT, entero("muestras", "Juegos de parámetros", "", 4000, 100, 1000000).usual(), numero("umbral", "KGE mínimo que se acepta", "", .6, -1, .99).usual(), numero("banda", "Banda", "%", 90, 50, 99).usual()}), {"Antes de ver los datos, todos los valores de cada intervalo son igual de posibles."}, {"No separa el error del modelo del error de los datos."},
              {{"Beven, K. y Binley, A. (1992). The future of distributed models: model calibration and uncertainty prediction. Hydrol. Process., 6, 279-298.", "10.1002/hyp.3360060305"}, KGE}},
             glue);
  R.inscribe({"mod.sensibilidad", "Sensibilidad de los parámetros: Morris y Sobol", M_, "Incertidumbre", "Qué parámetros mandan en el resultado del modelo y cuáles se pueden fijar.", "S₁ = V[E(Y|Xᵢ)]/V(Y);  μ* = media|EE|",
              junta({MO, T, A}, {opcion("metodo", "Método", {{"morris", "Morris (rápido, ordena)"}, {"sobol", "Sobol (parte de la variación)"}}), opcion("sobre", "Resultado que se mira", {{"kge", "El ajuste (KGE)"}, {"nse_log", "El ajuste en estiaje"}, {"medio", "El caudal medio"}, {"alto", "Los caudales altos (Q1)"}, {"bajo", "Los caudales bajos (Q95)"}}),
                               entero("muestras", "Trayectorias de Morris o muestras de Sobol", "", 40, 4, 100000).nota("Morris: de 20 a 100. Sobol: de 500 a 5000.")}),
              {"Los parámetros varían en todo su intervalo y por separado."}, {"El orden cambia de una cuenca a otra."},
              {{"Morris, M. D. (1991). Factorial sampling plans for preliminary computational experiments. Technometrics, 33, 161-174.", "10.1080/00401706.1991.10484804"},
               {"Saltelli, A., Annoni, P., Azzini, I., Campolongo, F., Ratto, M. y Tarantola, S. (2010). Variance based sensitivity analysis of model output. Comput. Phys. Commun., 181, 259-270.", "10.1016/j.cpc.2009.09.018"}}},
             sensibilidad);
  O.erase(std::find_if(O.begin(), O.end(), [](auto& o) { return o.id == "topmodel"; }));
  R.inscribe({"mod.semidistribuido", "Cuenca partida en subcuencas", M_, "Lluvia-caudal", "Corre un modelo en cada subcuenca con su lluvia y lleva el agua por el río hasta la salida.", "Q(t) = Σ (Aⱼ/A)·qⱼ(t − Lⱼ/v)",
              {opcion("modelo", "Modelo", O), tabla("subcuencas", "Subcuencas", {{"a", "Área", "km²"}, {"l", "Distancia por el río hasta la salida", "km"}, {"fp", "Factor de lluvia (vacío = 1)", ""}, {"fe", "Factor de ETP (vacío = 1)", ""}}, {{120, 4, .85, 1.1}, {95, 22, 1, 1}, {160.354, 45, 1.12, .92}}), T,
               opcion("usar", "Parámetros", {{"calibrar", "Buscarlos"}, {"dados", "Usar los que doy"}}), lista("parametros", "Parámetros del modelo y velocidad", "", {320, -.6, 70, 1.8, 1.2}).si("usar=dados"), [&] { Entrada e = OB; return e.si("usar=calibrar"); }(), [&] { Entrada e = AL; return e.si("usar=calibrar"); }(), [&] { Entrada e = PT; return e.si("usar=calibrar"); }(),
               [&] { Entrada e = EV; return e.si("usar=calibrar"); }(), W},
              {"Todas las subcuencas usan los mismos parámetros.", "El agua viaja a velocidad constante."}, {"Un caudal medido solo en la salida no dice si cada subcuenca está bien."},
              {{"Beven, K. (2012). Rainfall-Runoff Modelling: The Primer, 2.ª ed. Wiley-Blackwell.", "10.1002/9781119951001"}, KLE}},
             semi);
}
}  // namespace ys
