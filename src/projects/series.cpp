#include "series.h"
#include <algorithm>
#include <array>
#include <functional>
#include "../core/numerico.h"
#include "../data/fechas.h"
#include "estudio.h"
namespace ys {
static long dia(const json& s) {
  const int f = s["inicio"];
  return dia_corrido(f / 10000, f / 100 % 100, f % 100);
}
static double num(const json& v) { return v.is_number() ? v.get<double>() : NaN; }
static json nulo(double x) { return std::isnan(x) ? json(nullptr) : json(x); }
std::string clase_serie(const json& s) {
  if (s.contains("tipo")) return s["tipo"];
  const std::string u = s["unidad"];
  return u == "mm" ? "lluvia" : u == "m³/s" ? "caudal" : u == "°C" ? "tmed" : "otra";
}
bool es_anual(const json& s) {
  const std::string c = clase_serie(s);
  return c == "maximos" || c == "qmax";
}
bool es_generada(const json& s) { return s.value("generada", false); }
int busca_serie(const json& j, const std::string& c, bool g) {
  for (size_t i = 0; i < j["series"].size(); i++)
    if (clase_serie(j["series"][i]) == c && es_generada(j["series"][i]) == g) return (int)i;
  return -1;
}
json alinea(const json& b, const json& s) {
  const long d = dia(b) - dia(s);
  json o = json::array();
  for (long i = 0; i < (long)b["v"].size(); i++) o.push_back(i + d >= 0 && i + d < (long)s["v"].size() ? s["v"][i + d] : json(nullptr));
  return o;
}
void corrige_dato(Proyecto& p, int k, int f, const json& valor, const std::string& motivo, const std::string& autor) {
  if (k < 0 || k >= (int)p.j["series"].size()) throw Error("dato", "Esa serie no existe.");
  if (motivo.find_first_not_of(" \t\n") == std::string::npos) throw Error("falta_dato", "Escriba por qué se corrige el dato.", "motivo");
  if (!valor.is_null() && !valor.is_number()) throw Error("dato", "El valor nuevo debe ser un número, o quedar vacío si no hay dato.", "valor");
  auto& s = p.j["series"][k];
  json* q = nullptr;
  if (es_anual(s)) {
    for (auto& x : s["filas"])
      if (x[0] == f) q = &x[1];
    if (!q) throw Error("dato", "La serie no tiene el año " + std::to_string(f) + ".", "fecha");
    if (valor.is_null()) throw Error("dato", "En una serie de máximos escriba un valor.", "valor");
  } else {
    if (!fecha_valida(f)) throw Error("dato", "Esa fecha no existe.", "fecha");
    const long i = dia_corrido(f / 10000, f / 100 % 100, f % 100) - dia(s);
    if (i < 0 || i >= (long)s["v"].size()) throw Error("dato", "Esa fecha queda fuera de la serie.", "fecha");
    q = &s["v"][i];
    if (const std::string c = clase_serie(s); valor.is_number() && valor.get<double>() < 0 && (c == "lluvia" || c == "caudal" || c == "etp")) throw Error("dato", "Ese dato no puede ser negativo.", "valor");
  }
  if (*q == valor) throw Error("dato", "El valor nuevo es igual al que ya estaba.", "valor");
  p.recuerda();
  auto& w = p.j["series"][k];
  const json antes = *q;
  *q = valor;  // antes de añadir la clave nueva, que mueve la serie de sitio y deja q sin valor
  w["correcciones"].push_back({{"fecha", f}, {"antes", antes}, {"despues", valor}, {"motivo", motivo}, {"autor", autor}, {"cuando", ahora()}});
  p.cambiado = true;
  p.anota("Dato corregido en " + w["nombre"].get<std::string>() + ", " + std::to_string(f) + ": " + motivo);
}
json datos_de_modelo(const Proyecto& p, int k) {
  const auto& j = p.j;
  if (k < 0) k = busca_serie(j, "lluvia");
  if (k < 0) return nullptr;
  const json& b = j["series"][k];
  json d{{"inicio", b["inicio"]}, {"lluvia", b["v"]}, {"fuente", b["nombre"]}};
  for (auto* c : {"etp", "tmin", "tmax", "tmed", "caudal"})
    if (int i = busca_serie(j, c); i >= 0) d[c] = alinea(b, j["series"][i]);
  if (j["comunes"].contains("lat")) d["lat"] = j["comunes"]["lat"]["v"];
  if (j["comunes"].contains("area")) d["area"] = j["comunes"]["area"]["v"];
  return d;
}
namespace {
struct Mes {
  int a, m, dias = 0;
  double p = 0, e = 0, q = 0;
  int np = 0, ne = 0, nq = 0;
};
std::vector<Mes> por_mes(long z0, const Vec& p, const Vec& e, const Vec& q) {
  std::vector<Mes> M;
  for (size_t i = 0; i < p.size(); i++) {
    const Fecha f = fecha(z0 + (long)i);
    if (M.empty() || M.back().m != f.m || M.back().a != f.a) M.push_back({f.a, f.m});
    Mes& m = M.back();
    m.dias++;
    if (!std::isnan(p[i])) m.p += p[i], m.np++;
    if (i < e.size() && !std::isnan(e[i])) m.e += e[i], m.ne++;
    if (i < q.size() && !std::isnan(q[i])) m.q += q[i], m.nq++;
  }
  // Solo meses enteros al principio y al final
  if (!M.empty() && M.front().dias < dias_mes(M.front().a, M.front().m)) M.erase(M.begin());
  if (!M.empty() && M.back().dias < dias_mes(M.back().a, M.back().m)) M.pop_back();
  return M;
}
Vec vec(const json& a) {
  Vec v;
  for (auto& x : a) v.push_back(num(x));
  return v;
}
const json* calibrado(const Proyecto& p, const std::string& id) {  // la última calibración de ese modelo
  for (auto i = p.j["resultados"].rbegin(); i != p.j["resultados"].rend(); ++i)
    if ((*i)["resultado"]["metodo"] == id) return &(*i)["resultado"];
  if (p.j["estudios"].contains("caudales"))
    for (auto& q : p.j["estudios"]["caudales"]["resultado"]["pasos"])
      if (q["resultado"]["metodo"] == id) return &q["resultado"];
  return nullptr;
}
}  // namespace
json llena_de_series(const Proyecto& p, const std::string& m, int act) {
  json o = json::object();
  const auto& j = p.j;
  const Ficha& fi = Registro::uno().busca(m).ficha;
  auto pide = [&](const char* id) { return std::any_of(fi.entradas.begin(), fi.entradas.end(), [&](auto& e) { return e.id == id; }); };
  std::function<json(const json&)> seis = [&](const json& x) {  // 6 cifras: lo que se ve es lo que se usa
    if (x.is_number_float()) return json(std::stod(cifra(x.get<double>(), 6)));
    if (!x.is_array()) return x;
    json q = json::array();
    for (auto& y : x) q.push_back(seis(y));
    return q;
  };
  auto pon = [&](const char* c, const json& v, const std::string& n) { o[c] = {{"v", seis(v)}, {"nota", n}}; };
  double factor = 1;  // el de la lluvia, si el caudal generado la corrigió
  const bool mod = m.rfind("mod.", 0) == 0 && m != "mod.ecuacion" && m != "mod.formula", simula = mod && m.find("_calibrar") == std::string::npos && m.find("_ajustar") == std::string::npos && m != "mod.comparar";
  // Parámetros: los de la última calibración, o los del caudal generado
  if (simula) {
    const std::string cal = Registro::uno().hay(m + "_calibrar") ? m + "_calibrar" : m + "_ajustar";
    const json* r = Registro::uno().hay(cal) ? calibrado(p, cal) : nullptr;
    const bool gen = !r && m == "mod.gr4j" && (r = calibrado(p, "mod.sin_aforo"));
    if (gen)
      for (auto& v : (*r)["valores"])
        if (v["id"] == "factor_lluvia") factor = v["v"];
    bool uno = false;
    for (auto& e : fi.entradas) {
      if (!e.sensible) continue;
      if (r)
        for (auto& v : (*r)["valores"])
          if (v["id"] == e.id && v["v"].is_number()) o[e.id] = {{"v", seis(v["v"])}, {"origen", gen ? "supuesto" : "calculado"}, {"nota", gen ? "Del caudal generado sin aforo" : "De la calibración"}};
      if (!o.contains(e.id) && Registro::uno().hay(cal)) {
        if (!uno) o[e.id] = {{"v", nullptr}, {"nota", m == "mod.gr4j" ? "Salen al calibrar o en Caudales, Generar" : "Salen al calibrar el modelo"}};
        uno = true;
      }
    }
  }
  // Las que sirven para cualquier serie: la que se está viendo
  const int n = j["series"].size();
  auto serie = [&](int i) -> const json& { return j["series"][i]; };
  const int ll = busca_serie(j, "lluvia");
  int ca = busca_serie(j, "caudal"), cu = act >= 0 && act < n && !es_anual(serie(act)) ? act : ll;
  if (ca < 0) ca = busca_serie(j, "caudal", true);
  auto nom = [&](int i) { return serie(i)["nombre"].get<std::string>() + (es_generada(serie(i)) ? " (generado, no medido)" : ""); };
  auto lista = [&](const char* c, int i) {
    if (i < 0) return;
    pon(c, serie(i)["v"], nom(i));
    if (pide("inicio")) o["inicio"] = {{"v", serie(i)["inicio"]}, {"nota", "Primer día de " + nom(i)}};
  };
  if (m == "est.descriptiva" || m == "met.mensual" || m == "est.histograma") lista("serie", cu);
  if (m == "hid.traslado") lista("caudales", ca);
  if (m == "met.maximos" || m == "est.pot") lista("serie", ll);
  if (m == "hid.duracion" || m == "hid.caudal_base" || m == "hid.caudal_ecologico" || m == "hid.gasto_solido" || m == "hid.arrastre") lista("caudales", ca);
  // Totales o medias de cada año completo
  if ((m == "est.tendencia" || m == "est.cambio" || m == "est.no_estacionario" || m == "met.homogeneidad") && cu >= 0) {
    const std::string c = clase_serie(serie(cu));
    const bool suma = c == "lluvia" || c == "etp";
    const long z = dia(serie(cu));
    std::map<int, std::pair<double, int>> A;
    for (size_t i = 0; i < serie(cu)["v"].size(); i++)
      if (const double x = num(serie(cu)["v"][i]); !std::isnan(x)) A[fecha(z + (long)i).a].first += x, A[fecha(z + (long)i).a].second++;
    json t = json::array();
    for (auto& [a, q] : A)
      if (q.second >= 360) {
        t.push_back({a, suma ? q.first * 365.25 / q.second : q.first / q.second});
        if (m == "met.homogeneidad") t.back().push_back(nullptr);
      }
    if (t.size() >= 5) pon("serie", t, std::string(suma ? "Total" : "Media") + " de cada año de " + nom(cu));
  }
  // Años por filas y meses por columnas
  auto doce = [&](const char* campo, int i) {
    if (i < 0) return;
    const json& s = serie(i);
    const std::string c = clase_serie(s);
    const bool suma = c == "lluvia" || c == "etp";
    const Vec v = vec(s["v"]);
    std::map<int, json> A;
    for (auto& q : por_mes(dia(s), v, {}, v)) {
      auto& f = A[q.a];
      if (f.is_null()) {
        f = json::array({q.a});
        for (int k = 0; k < 12; k++) f.push_back(nullptr);
      }
      if (q.nq > .8 * q.dias) f[q.m] = suma ? q.q * q.dias / q.nq : q.q / q.nq;
    }
    json t = json::array();
    for (auto& [a, f] : A) t.push_back(f);
    if (!t.empty()) pon(campo, t, std::string(suma ? "Total" : "Media") + " de cada mes de " + nom(i));
  };
  if (m == "est.persistencia" || m == "est.sinteticas") doce("meses", ca);
  if (m == "est.pronostico") {
    const int i = ca >= 0 ? ca : cu;
    doce("meses", i);
    if (i >= 0) o["escala"] = {{"v", clase_serie(serie(i)).rfind("t", 0) == 0 ? "directa" : "log"}};
  }
  if (m == "met.anual" && cu >= 0) {
    const std::string c = clase_serie(serie(cu));
    doce("meses", cu);
    o["resumen"] = {{"v", c == "lluvia" || c == "etp" ? "suma" : "media"}};
  }
  if (m == "met.sequia_rio") doce("lluvia", ll), doce("caudal", ca), doce("etp", busca_serie(j, "etp"));
  if (m == "met.el_nino") {
    doce("serie", ll);
    if (ll >= 0) {  // la mayor lluvia de cada año, con su fecha
      const long z = dia(serie(ll));
      std::map<int, std::pair<double, int>> A;
      for (size_t i = 0; i < serie(ll)["v"].size(); i++)
        if (const double x = num(serie(ll)["v"][i]); !std::isnan(x)) {
          const Fecha f = fecha(z + (long)i);
          auto& a = A[f.a];
          if (!a.second || x > a.first) a = {x, f.a * 10000 + f.m * 100 + f.d};
        }
      json t = json::array();
      for (auto& [a, q] : A) t.push_back({q.second, q.first});
      if (!t.empty()) o["maximos"] = {{"v", t}, {"nota", "Mayor lluvia de un día de cada año de " + nom(ll)}};
    }
  }
  if (m == "est.posicion" || m == "est.intervalos") {
    json t = json::array();
    std::string n;
    if (const int k = busca_serie(j, "maximos"); k >= 0 && m == "est.posicion") {
      for (auto& f : serie(k)["filas"]) t.push_back(f[1]);
      n = nom(k);
    } else if (cu >= 0) {
      const std::string c = clase_serie(serie(cu));
      const bool suma = c == "lluvia" || c == "etp", mx = m == "est.posicion";
      std::map<int, std::array<double, 3>> A;
      const long z = dia(serie(cu));
      for (size_t i = 0; i < serie(cu)["v"].size(); i++)
        if (const double x = num(serie(cu)["v"][i]); !std::isnan(x)) {
          auto& a = A.try_emplace(fecha(z + (long)i).a, std::array<double, 3>{0, 0, -INF}).first->second;
          a[0] += x, a[1]++, a[2] = std::max(a[2], x);
        }
      for (auto& [a, q] : A)
        if (q[1] >= 360) t.push_back(mx ? q[2] : suma ? q[0] * 365.25 / q[1] : q[0] / q[1]);
      n = std::string(mx ? "Máximo" : suma ? "Total" : "Media") + " de cada año de " + nom(cu);
    }
    if (t.size() >= 4) pon("serie", t, n);
  }
  if (m == "est.frecuencia" || m == "est.ajuste") {
    if (int k = busca_serie(j, "maximos"); k >= 0)
      pon("serie", serie(k)["filas"], nom(k));
    else if (ll >= 0)
      try {
        json r = Registro::uno().ejecuta("met.maximos", [&] {
          json q = Registro::uno().ejemplo("met.maximos");
          q["inicio"] = serie(ll)["inicio"], q["serie"] = serie(ll)["v"];
          return q;
        }());
        json t = json::array();
        for (auto& T : r["tablas"])
          if (T["id"] == "anual")
            for (auto& f : T["filas"]) t.push_back({f[0], f[1]});
        pon("serie", t, "Máximo de cada año de " + nom(ll));
      } catch (const Error&) {
      }
  }
  // Temperatura media
  const int tm = busca_serie(j, "tmed"), tx = busca_serie(j, "tmax"), tn = busca_serie(j, "tmin");
  auto temperatura = [&](const json& base) {
    json t = json::array();
    if (tm >= 0) return alinea(base, serie(tm));
    if (tx < 0 || tn < 0) return t;
    const json a = alinea(base, serie(tx)), b = alinea(base, serie(tn));
    for (size_t i = 0; i < a.size(); i++) t.push_back(a[i].is_number() && b[i].is_number() ? json((a[i].get<double>() + b[i].get<double>()) / 2) : json(nullptr));
    return t;
  };
  if (m == "met.oudin" && (tm >= 0 || (tx >= 0 && tn >= 0))) {
    const json& b = serie(tm >= 0 ? tm : tx);
    pon("tmed", temperatura(b), tm >= 0 ? nom(tm) : "Media de " + nom(tx) + " y " + nom(tn));
    o["inicio"] = {{"v", b["inicio"]}, {"nota", ""}};
  }
  if (m == "met.eto_mensual" && tx >= 0 && tn >= 0) {
    std::array<std::array<double, 4>, 12> A{};
    for (int k = 0; k < 2; k++) {
      const json& s = serie(k ? tn : tx);
      const long z = dia(s);
      for (size_t i = 0; i < s["v"].size(); i++)
        if (const double x = num(s["v"][i]); !std::isnan(x)) A[fecha(z + (long)i).m - 1][2 * k] += x, A[fecha(z + (long)i).m - 1][2 * k + 1]++;
    }
    json t = json::array();
    for (auto& a : A) t.push_back({nulo(a[1] ? a[0] / a[1] : NaN), nulo(a[3] ? a[2] / a[3] : NaN), nullptr, nullptr, nullptr});
    pon("clima", t, "Temperaturas del proyecto. Faltan humedad, viento y sol");
  }
  if (m == "met.cambio_climatico" && ll >= 0) {
    pon("lluvia", serie(ll)["v"], nom(ll));
    o["inicio"] = {{"v", serie(ll)["inicio"]}, {"nota", ""}};
    if (const json t = temperatura(serie(ll)); !t.empty()) pon("temperatura", t, "Del proyecto");
  }
  if (ll < 0) return o;
  // Lluvia, ETP y caudal juntos
  static const std::vector<std::string> DIARIOS{"mod.varios_objetivos", "mod.glue", "mod.sensibilidad", "mod.semidistribuido", "mod.sin_aforo", "hid.qocha", "sub.recarga_balance", "hid.nieve"},
      MENSUALES{"mod.gr2m", "mod.gr2m_ajustar", "mod.temez", "mod.temez_ajustar", "mod.lutz_scholz", "met.sequia", "met.pdsi", "met.balance_suelo", "hid.balance_cuenca", "hid.bofedal"};
  bool diario = std::count(DIARIOS.begin(), DIARIOS.end(), m);
  const bool mensual = std::count(MENSUALES.begin(), MENSUALES.end(), m), deq = m == "hid.reservorio" || m == "hid.oferta_demanda";
  if (mod && !mensual) diario = true;
  if (deq && ca >= 0) {
    const json& s = serie(ca);
    const auto M = por_mes(dia(s), vec(s["v"]), {}, vec(s["v"]));
    json t = json::array();
    if (m == "hid.reservorio")
      for (auto& q : M) t.push_back({q.dias, nulo(q.nq > .8 * q.dias ? q.q / q.nq : NaN), nullptr, nullptr, nullptr});
    else
      for (int k = 1; k <= 12; k++) {  // el que se iguala o supera tres de cada cuatro años
        Vec v;
        for (auto& q : M)
          if (q.m == k && q.nq > .8 * q.dias) v.push_back(q.q / q.nq);
        t.push_back({nulo(v.empty() ? NaN : cuantil(v, .25)), nullptr, nullptr, nullptr, nullptr, nullptr});
      }
    pon("meses", t, (m == "hid.reservorio" ? "Entrada: media de cada mes de " : "Oferta: caudal al 75 % de ") + nom(ca));
  }
  if (!diario && !mensual) return o;
  json d = datos_de_modelo(p), c;
  std::string et;
  try {
    c = clima_diario(d);
    et = d.contains("etp") ? nom(busca_serie(j, "etp")) : "ETP calculada de la temperatura";
  } catch (const Error&) {  // sin ETP ni temperatura: queda la lluvia
    c = {{"p", d["lluvia"]}, {"e", json::array()}};
    et = "falta la ETP o la temperatura";
  }
  if (factor != 1)
    for (auto& x : c["p"]) x = x.get<double>() * factor;
  const json &P = c["p"], &E = c["e"];
  const std::string nota = "Del proyecto: " + nom(ll) + (factor != 1 ? " × " + cifra(factor, 3) + " (como en el caudal generado)" : "") + " y " + et;
  const long z = dia(serie(ll));
  if (diario) {
    // Para calibrar basta el tramo con caudal medido y un año antes
    size_t a = 0, b = P.size();
    if (d.contains("caudal") && mod && m != "mod.sin_aforo") {
      size_t u = b, w = 0;
      for (size_t i = 0; i < d["caudal"].size(); i++)
        if (d["caudal"][i].is_number()) u = std::min(u, i), w = i + 1;
      if (w > 0 && !simula) a = u > 365 ? u - 365 : 0, b = w;
    }
    json t = json::array(), T = json::array();
    json tt = pide("temperatura") || m == "hid.nieve" ? temperatura(serie(ll)) : json::array();
    for (size_t i = a; i < b; i++) {
      const json e = i < E.size() ? E[i] : json(nullptr);
      if (m == "hid.nieve") t.push_back({P[i], i < tt.size() ? tt[i] : json(nullptr)});
      else if (m == "sub.recarga_balance") t.push_back({P[i], e, 0});
      else if (m == "hid.qocha" || m == "mod.sin_aforo") t.push_back({P[i], e});
      else t.push_back({P[i], e, d.contains("caudal") ? d["caudal"][i] : json(nullptr)});
      if (i < tt.size()) T.push_back(tt[i]);
    }
    const char* campo = m == "hid.qocha" || m == "sub.recarga_balance" || m == "hid.nieve" ? "dias" : "series";
    pon(campo, t, m == "hid.nieve" ? "Lluvia y temperatura del proyecto" : nota);
    if (pide("temperatura") && !T.empty()) pon("temperatura", T, "Del proyecto");
    if (m == "mod.sin_aforo" || m == "mod.control") o["inicio"] = {{"v", d["inicio"]}, {"nota", ""}};
    return o;
  }
  auto M = por_mes(z, vec(P), vec(E), d.contains("caudal") ? vec(d["caudal"]) : Vec{});
  if (m.find("_ajustar") != std::string::npos) {  // para calibrar, desde un año antes del primer mes medido
    size_t u = M.size(), w = 0;
    for (size_t i = 0; i < M.size(); i++)
      if (M[i].nq > .8 * M[i].dias) u = std::min(u, i), w = i + 1;
    if (w > 0) M = std::vector<Mes>(M.begin() + (u > 12 ? u - 12 : 0), M.begin() + w);
  }
  if (M.empty()) return o;
  auto e_ = [](const Mes& q) { return nulo(q.ne ? q.e : NaN); };
  auto q_ = [](const Mes& q) { return nulo(q.nq > .8 * q.dias ? q.q / q.nq : NaN); };
  if (pide("mes_inicial")) o["mes_inicial"] = {{"v", M[0].m}, {"origen", "medido"}, {"nota", "Primer mes completo"}};
  if (m == "mod.lutz_scholz" || m == "met.balance_suelo") {
    std::array<std::array<double, 3>, 12> A{};
    json L = json::array(), t = json::array();
    for (auto& q : M) A[q.m - 1][0] += q.p, A[q.m - 1][1] += q.e, A[q.m - 1][2]++, L.push_back(q.p);
    for (auto& a : A) t.push_back({nulo(a[2] ? a[0] / a[2] : NaN), nulo(a[2] && E.size() ? a[1] / a[2] : NaN)});
    pon(m == "mod.lutz_scholz" ? "anio" : "meses", t, "Año promedio. " + nota);
    if (m == "mod.lutz_scholz") pon("lluvia", L, "Lluvia de cada mes de " + nom(ll));
    return o;
  }
  json t = json::array(), a = json::array(), b = json::array();
  for (auto& q : M) {
    if (m == "hid.balance_cuenca") t.push_back({q.dias, q.p, nullptr, q_(q), nullptr, e_(q)});
    else if (m == "hid.bofedal") t.push_back({q.dias, q.p, e_(q)});
    else if (m == "met.pdsi") t.push_back({q.p, e_(q)});
    else t.push_back({q.p, e_(q), q_(q)});
    a.push_back(q.p), b.push_back(e_(q));
  }
  if (m == "met.sequia") {
    pon("serie", a, "Lluvia de cada mes de " + nom(ll));
    if (E.size()) pon("etp", b, et);
  } else
    pon(m == "hid.bofedal" ? "pasos" : m == "met.pdsi" ? "serie" : "meses", t, nota);
  return o;
}
json tabla_correcciones(const json& s) {
  const json u = s["unidad"];
  json t{{"id", "correcciones"}, {"nombre", "Datos corregidos"}, {"columnas", json::array({{{"id", "a"}, {"nombre", "Antes"}, {"unidad", u}}, {{"id", "b"}, {"nombre", "Ahora"}, {"unidad", u}}})}, {"filas", json::array()}, {"rotulos", json::array()}};
  for (auto& c : s["correcciones"]) {
    const int f = c["fecha"];
    char q[24];
    if (f > 9999) std::snprintf(q, sizeof q, "%02d/%02d/%04d", f % 100, f / 100 % 100, f / 10000);
    else std::snprintf(q, sizeof q, "%d", f);
    const std::string a = c["autor"];
    t["filas"].push_back({c["antes"], c["despues"]});
    t["rotulos"].push_back(std::string(q) + ": " + c["motivo"].get<std::string>() + (a.empty() ? "" : " (" + a + ")"));
  }
  return t;
}
json tabla_puntos(const json& q) {
  json t{{"id", "puntos"}, {"nombre", "Puntos de interés"}, {"columnas", json::array()}, {"filas", json::array()}, {"rotulos", json::array()}};
  auto col = [&](const std::string& id, const std::string& n, const char* u) { t["columnas"].push_back({{"id", id}, {"nombre", n}, {"unidad", u}}); };
  col("area", "Área", "km²"), col("mueve", "Se movió al río", "m"), col("cauce", "Cauce", "km"), col("tc", "Tiempo de concentración", "h");
  Vec T;
  for (auto& f : q)
    if (f.contains("q") && f["q"].size() > T.size()) {
      T.clear();
      for (auto& x : f["q"]) T.push_back(x[0]);
    }
  for (double x : T) col("q" + cifra(x), "Q de " + cifra(x) + " años", "m³/s");
  col("pendiente", "Pendiente media", "%"), col("s1085", "Pendiente del cauce", "%");
  for (auto& f : q) {
    json r = json::array();
    auto dato = [&](const char* k) { r.push_back(f[k].is_number() ? f[k] : json(nullptr)); };
    dato("area"), dato("mueve"), dato("cauce"), dato("tc");
    for (size_t i = 0; i < T.size(); i++) r.push_back(f.contains("q") && i < f["q"].size() ? f["q"][i][1] : json(nullptr));
    dato("pendiente"), dato("s1085");
    t["filas"].push_back(r), t["rotulos"].push_back(f["nombre"]);
  }
  return t;
}
}  // namespace ys
