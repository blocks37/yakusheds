// YakuSheds · Monte Carlo, Morris y Sobol sobre un método del registro.
#include "incertidumbre.h"
#include "../core/hilos.h"
#include "busca.h"
namespace ys {
namespace {
struct Var {
  std::string id, nombre, unidad;
  int d = 0;
  double a = 0, b = 0, c = 0, mn = -INF, mx = INF;
  double en(double u) const {
    u = std::clamp(u, 1e-9, 1 - 1e-9);
    double x;
    if (d == 0) x = a + b * normal_q(u);
    else if (d == 1) {
      const double s2 = std::log(1 + b * b / (a * a));
      x = std::exp(std::log(a) - s2 / 2 + std::sqrt(s2) * normal_q(u));
    } else if (d == 2) x = a + (b - a) * u;
    else {
      const double f = (b - a) / (c - a);
      x = u < f ? a + std::sqrt(u * (c - a) * (b - a)) : c - std::sqrt((1 - u) * (c - a) * (c - b));
    }
    return std::clamp(x, mn, mx);
  }
};
}  // namespace
json incertidumbre(const json& p, const Contexto& ctx) {
  const std::string id = p.at("metodo"), sal = p.value("salida", std::string()), an = p.value("analisis", std::string("monte_carlo"));
  const int n = p.value("n", an == "morris" ? 40 : 2000);
  if (n < 4 || n > 1000000) throw Error("dato", "Las muestras van de 4 a 1 000 000.", "n");
  const Ficha& F = Registro::uno().busca(id).ficha;
  const json base = p.at("datos");
  std::vector<Var> V;
  static const std::map<std::string, int> D{{"normal", 0}, {"lognormal", 1}, {"uniforme", 2}, {"triangular", 3}};
  for (auto& v : p.at("variables")) {
    Var x;
    x.id = v.at("id");
    auto e = std::find_if(F.entradas.begin(), F.entradas.end(), [&](auto& q) { return q.id == x.id; });
    if (e == F.entradas.end() || e->tipo != Tipo::Numero) throw Error("dato", "Solo pueden variar los datos que son un número.", x.id);
    auto d = D.find(v.at("dist").get<std::string>());
    if (d == D.end()) throw Error("dato", "Distribución desconocida para «" + e->nombre + "».", x.id);
    x.nombre = e->nombre, x.unidad = e->unidad, x.d = d->second, x.mn = e->min, x.mx = e->max;
    x.a = v.at("a"), x.b = v.at("b"), x.c = v.value("c", 0.0);
    const bool mal = x.d <= 1 ? x.b <= 0 || (x.d == 1 && x.a <= 0) : x.d == 2 ? x.b <= x.a : !(x.a <= x.b && x.b <= x.c && x.a < x.c);
    if (mal) throw Error("dato", "Revise los valores de «" + e->nombre + "»: no forman una distribución válida.", x.id);
    V.push_back(x);
  }
  if (V.empty()) throw Error("falta_dato", "Elija al menos un dato que pueda variar.", "variables");
  std::string nom, uni;
  auto corre = [&](const Vec& u) {
    json d = base;
    for (size_t k = 0; k < V.size(); k++) {
      const double x = V[k].en(u[k]);
      if (d.contains(V[k].id) && d[V[k].id].is_object()) d[V[k].id]["v"] = x;
      else if (d.contains(V[k].id)) d[V[k].id] = x;
      else d[V[k].id] = {{"v", x}, {"origen", "supuesto"}};
    }
    Contexto c;
    c.semilla = ctx.semilla;
    return Registro::uno().ejecuta(id, d, c);
  };
  auto valor = [&](const json& r) {
    const std::string q = sal.empty() ? (r.contains("principal") && r["principal"].is_string() && !r["principal"].get<std::string>().empty() ? r["principal"].get<std::string>() : r["valores"][0]["id"].get<std::string>()) : sal;
    for (auto& v : r["valores"])
      if (v["id"] == q) {
        return v["v"].is_number() ? v["v"].get<double>() : NaN;
      }
    throw Error("dato", "El método no da el resultado «" + q + "».", "salida");
  };
  const int k = V.size();
  const json r0 = corre(Vec(k, .5));
  const double centro = valor(r0);
  {
    const std::string q = sal.empty() ? (r0.contains("principal") && r0["principal"].is_string() && !r0["principal"].get<std::string>().empty() ? r0["principal"].get<std::string>() : r0["valores"][0]["id"].get<std::string>()) : sal;
    for (auto& v : r0["valores"])
      if (v["id"] == q) nom = v["nombre"], uni = v["unidad"];
  }
  std::atomic<int> malos{0};
  auto f = [&](const Vec& u) {
    try {
      const double y = valor(corre(u));
      if (std::isnan(y) || std::isinf(y)) malos++;
      return std::isnan(y) || std::isinf(y) ? centro : y;
    } catch (const Error&) {
      malos++;
      return centro;
    }
  };
  Resultado R;
  if (an == "monte_carlo") {
    Azar g(ctx.semilla);
    auto U = hipercubo(n, k, g);
    Vec Y(n);
    std::vector<char> ok(n, 1);
    for (int a = 0; a < n; a += 256) {
      ctx.informa((double)a / n);
      en_paralelo(std::min(256, n - a), [&](int u, int v) {
        for (int i = a + u; i < a + v; i++) {
          try {
            Y[i] = valor(corre(U[i]));
            ok[i] = std::isfinite(Y[i]);
          } catch (const Error&) {
            ok[i] = 0;
          }
        }
      }, 1);
    }
    Vec y;
    std::vector<int> I;
    for (int i = 0; i < n; i++)
      if (ok[i]) y.push_back(Y[i]), I.push_back(i);
    malos = n - (int)y.size();
    if (y.size() < 20) throw Error("no_converge", "Casi ninguna combinación de datos da un resultado: revise los intervalos.", "variables");
    const double lo = cuantil(y, .025), hi = cuantil(y, .975);
    R.da("media", nom + ", promedio", uni, media(y));
    R.da("desviacion", "Desviación", uni, desviacion(y));
    R.da("bajo", "95 %, límite inferior", uni, lo);
    R.da("alto", "95 %, límite superior", uni, hi);
    R.da("centro", "Con los valores centrales", uni, centro);
    if (p.contains("limite") && p["limite"].is_number()) {
      const double L = p["limite"];
      R.da("supera", "Probabilidad de pasar de " + cifra(L), "%", 100.0 * std::count_if(y.begin(), y.end(), [&](double v) { return v > L; }) / y.size());
    }
    auto& H = R.tabla("histograma", "Valores posibles", {{"x", nom, uni}, {"dentro", "95 % central", "%"}, {"fuera", "Extremos", "%"}});
    Vec s = y;
    std::sort(s.begin(), s.end());
    const double a = s[(size_t)(.001 * s.size())], b = s[std::min(s.size() - 1, (size_t)(.999 * s.size()))];
    const int B = 45;
    Vec c(B, 0);
    for (double v : y)
      if (v >= a && v <= b && b > a) c[std::min(B - 1, (int)((v - a) / (b - a) * B))] += 100.0 / y.size();
    for (int i = 0; i < B; i++) {
      const double x = a + (i + .5) * (b - a) / B;
      const bool d = x >= lo && x <= hi;
      H.filas.push_back({x, d ? c[i] : NaN, d ? NaN : c[i]});
    }
    auto& E = R.tabla("excedencia", "Probabilidad de pasar un valor", {{"x", nom, uni}, {"p", "Probabilidad de superarlo", "%"}});
    for (int i = 0; i <= 200; i++) {
      const size_t j = std::min(s.size() - 1, (size_t)(i / 200.0 * (s.size() - 1)));
      E.filas.push_back({s[j], 100.0 * (1 - (double)j / s.size())});
    }
    // Cuánto pesa cada dato: correlación de rangos al cuadrado, repartida
    auto rango = [](const Vec& v) {
      std::vector<int> o(v.size());
      std::iota(o.begin(), o.end(), 0);
      std::sort(o.begin(), o.end(), [&](int i, int j) { return v[i] < v[j]; });
      Vec r(v.size());
      for (size_t i = 0; i < o.size(); i++) r[o[i]] = i;
      return r;
    };
    const Vec ry = rango(y);
    auto& W = R.tabla("peso", "Cuánto pesa cada dato", {{"n", "Dato", ""}, {"p", "Parte de la variación", "%"}, {"r", "Correlación de rangos", ""}});
    Vec co;
    double sc = 0;
    for (int j = 0; j < k; j++) {
      Vec x;
      for (int i : I) x.push_back(U[i][j]);
      Recta q = recta(rango(x), ry);
      co.push_back(std::copysign(std::sqrt(q.r2), q.b)), sc += q.r2;
    }
    for (int j = 0; j < k; j++) W.filas.push_back({j + 1.0, sc > 0 ? 100 * co[j] * co[j] / sc : 0, co[j]}), W.rotulos.push_back(V[j].nombre);
    const int m = std::max_element(co.begin(), co.end(), [](double x, double z) { return std::fabs(x) < std::fabs(z); }) - co.begin();
    auto& N = R.tabla("nube", "Resultado según cada dato", [&] {
      std::vector<Columna> cc;
      for (auto& v : V) cc.push_back({v.id, v.nombre, v.unidad});
      cc.push_back({"y", nom, uni});
      return cc;
    }());
    const size_t pasoN = std::max<size_t>(1, I.size() / 1500);
    for (size_t i = 0; i < I.size(); i += pasoN) {
      Vec q;
      for (int j = 0; j < k; j++) q.push_back(V[j].en(U[I[i]][j]));
      q.push_back(y[i]);
      N.filas.push_back(q);
    }
    R.graficos.push_back({"Valores posibles", "histograma", "x", "lineal", {{"dentro", "barras"}, {"fuera", "barras"}}});
    R.graficos.push_back({"Cuánto pesa cada dato", "peso", "n", "clases", {{"p", "barras"}}});
    R.graficos.push_back({"Probabilidad de pasar un valor", "excedencia", "x", "lineal", {{"p", "linea"}}});
    R.graficos.push_back({"Resultado según " + V[m].nombre, "nube", V[m].id, "lineal", {{"y", "puntos"}}});
    if (k > 1) R.avisa("nota", V[m].nombre + " causa la mayor parte de la variación: medirlo mejor es lo que más ayuda.");
    R.paso("Monte Carlo", "se sortean los datos y se repite el método", std::to_string(n) + " sorteos en hipercubo latino, semilla " + std::to_string(ctx.semilla));
  } else {
    const bool mo = an == "morris";
    Vec o;
    auto& T = R.tabla("indices", "Sensibilidad", mo ? std::vector<Columna>{{"n", "Dato", ""}, {"a", "Efecto medio μ*", uni}, {"b", "Interacción σ", uni}} : std::vector<Columna>{{"n", "Dato", ""}, {"a", "Por sí solo, S₁", ""}, {"b", "Con sus combinaciones, S_T", ""}, {"ea", "Error de S₁", ""}, {"eb", "Error de S_T", ""}});
    if (mo) {
      auto M = morris(f, k, n, ctx);
      for (int j = 0; j < k; j++) T.filas.push_back({j + 1.0, M.mu_abs[j], M.sigma[j]});
      o = M.mu_abs;
      R.paso("Morris", "μ* = media|[f(x + Δeᵢ) − f(x)]/Δ|", std::to_string(n) + " trayectorias");
    } else {
      auto S = sobol(f, k, n, ctx);
      for (int j = 0; j < k; j++) T.filas.push_back({j + 1.0, S.s1[j], S.st[j], S.s1_err[j], S.st_err[j]});
      o = S.st;
      R.da("media", nom + ", promedio", uni, S.media);
      R.da("desviacion", "Desviación", uni, std::sqrt(S.varianza));
      R.paso("Sobol", "S₁ = V[E(Y|Xᵢ)]/V(Y)", std::to_string(n) + " muestras por matriz");
    }
    for (int j = 0; j < k; j++) T.rotulos.push_back(V[j].nombre), R.da(V[j].id, V[j].nombre, mo ? uni : "", o[j]);
    R.graficos.push_back({"Cuánto pesa cada dato", "indices", "n", "clases", {{"a", "barras"}, {"b", "barras"}}});
  }
  if (malos) R.avisa("aviso", std::to_string(malos.load()) + " combinaciones no dieron resultado y no se cuentan.");
  R.avisa("nota", "Los datos se sortean por separado: si dos van juntos en la realidad, la banda real es otra.");
  json r{{"metodo", id}, {"nombre", F.nombre + (an == "monte_carlo" ? ": cuánto puede variar" : ": qué dato pesa más")}, {"version_metodo", F.version}, {"version_motor", VERSION}, {"estado", malos ? "con_avisos" : "calculado"},
         {"huella", sha256("incertidumbre@" + id + std::to_string(ctx.semilla) + p.dump())}, {"entradas", p}, {"origenes", json::object()}, {"semilla", ctx.semilla}};
  json q = resultado_json(R);
  for (auto& [k2, v] : q.items()) r[k2] = v;
  ctx.informa(1);
  return r;
}
}  // namespace ys
