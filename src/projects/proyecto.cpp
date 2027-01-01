#include "proyecto.h"
#include <chrono>
#include <ctime>
#include <fstream>
namespace fs = std::filesystem;
namespace ys {
fs::path camino(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
static std::string texto(const fs::path& p) {
  auto s = p.generic_u8string();
  return std::string(s.begin(), s.end());
}
std::string ahora() {
  std::time_t t = std::time(nullptr);
  std::tm m{};
#ifdef _WIN32
  localtime_s(&m, &t);
#else
  localtime_r(&t, &m);
#endif
  char b[32];
  std::strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%S", &m);
  return b;
}

const std::vector<DatoComun>& datos_comunes() {
  static const std::vector<DatoComun> D = [] {
    std::vector<DatoComun> D = {
      {"area",
       "Área de la cuenca",
       {{"hid.forma", "area"},
        {"hid.red", "area"},
        {"hid.tc", "area"},
        {"hid.temez", "area"},
        {"hid.fuller", "area"},
        {"hid.hu_scs", "area"},
        {"hid.hu_snyder", "area"},
        {"hid.hu_clark", "area"},
        {"hid.hu_nash", "area"},
        {"hid.crecida", "area"},
        {"mod.gr4j", "area"},
        {"mod.gr4j_calibrar", "area"}}},
      {"longitud",
       "Longitud del cauce",
       {{"hid.tc", "longitud"}, {"hid.temez", "longitud"}, {"hid.hu_snyder", "longitud"}}},
      {"desnivel", "Desnivel del cauce", {{"hid.tc", "desnivel"}}},
      {"altura_media", "Altitud media sobre la salida", {{"hid.tc", "altura_media"}}},
      {"pendiente_cuenca", "Pendiente de la cuenca", {{"hid.tc", "pendiente_cuenca"}}},
      {"pendiente_cauce", "Pendiente del cauce", {{"hid.temez", "pendiente"}}},
      {"perimetro", "Perímetro", {{"hid.forma", "perimetro"}}},
      {"centroide", "Distancia al centroide", {{"hid.hu_snyder", "centroide"}}},
      {"lat", "Latitud", {{"met.eto_diaria", "lat"}, {"met.eto_mensual", "lat"}}},
      {"altitud", "Altitud media", {{"met.eto_diaria", "z"}, {"met.eto_mensual", "z"}}},
      {"perfil", "Perfil del cauce", {{"hid.cauce", "perfil"}}},
      {"franjas", "Franjas de altitud", {{"hid.hipsometria", "franjas"}}},
      {"ordenes", "Cauces por orden", {{"hid.red", "ordenes"}}},
      {"tc", "Tiempo de concentración", {{"hid.hu_scs", "tc"}, {"hid.hu_clark", "tc"}, {"hid.crecida", "tc"}}},
      {"nc",
       "Número de curva",
       {{"hid.numero_curva", "nc"}, {"hid.tc", "nc"}, {"hid.temez", "nc"}, {"hid.crecida", "nc"}}},
      {"lluvias", "Lluvia por periodo de retorno", {{"hid.crecida", "lluvias"}, {"met.idf", "p24"}}},
      {"serie_anual",
       "Serie anual",
       {{"est.tendencia", "serie"}, {"est.cambio", "serie"}, {"est.frecuencia", "serie"}, {"est.ajuste", "serie"}}},
      {"serie_mensual", "Serie mensual", {{"met.sequia", "serie"}}},
      {"mes_inicial", "Mes del primer dato", {{"met.sequia", "mes_inicial"}}},
      {"hietograma",
       "Lluvia por intervalo",
       {{"hid.horton", "lluvias"}, {"hid.green_ampt", "lluvias"}, {"hid.indice_phi", "lluvias"}}},
      {"hidrograma", "Hidrograma de entrada", {{"hid.muskingum", "entrada"}, {"hid.embalse", "entrada"}}},
      {"hu", "Hidrograma unitario", {{"hid.convolucion", "hu"}}},
      {"exceso", "Lluvia que escurre", {{"hid.convolucion", "exceso"}}},
      {"franjas_z", "Área por altitud", {{"hid.nieve", "franjas"}}},
      {"tiempo_area", "Curva tiempo-área", {{"hid.hu_clark", "curva"}}},
      {"zonas", "Zonas por distancia", {{"hid.modclark", "zonas"}}},
      {"subcuencas", "Subcuencas principales", {{"mod.semidistribuido", "subcuencas"}}},
      {"niveles_embalse", "Área del embalse por cota", {{"hid.curva_embalse", "niveles"}}},
      {"topografia", "Índice topográfico", {}}};
    // Los métodos que piden lo mismo con el mismo nombre lo reciben también
    for (auto& m : Registro::uno().todos())
      for (auto& e : m.ficha.entradas) {
        std::string d;
        const bool mod = m.ficha.id.rfind("mod.", 0) == 0;
        if (e.id == "area" && e.unidad == "km²" && e.nombre.rfind("Área de la cuenca", 0) == 0) d = "area";
        else if (e.id == "lat") d = "lat";
        else if (e.id == "tc" && e.nombre == "Tiempo de concentración") d = "tc";
        else if (e.id == "nc" && m.ficha.id != "hid.qocha" && e.nombre.rfind("Número de curva", 0) == 0) d = "nc";
        else if (e.id == "mes_inicial") d = "mes_inicial";
        else if (e.id == "franjas" && mod) d = "franjas_z";
        else if (e.id == "topografia") d = "topografia";
        else if (e.id == "z" && m.ficha.id == "met.eto_horaria") d = "altitud";
        if (d.empty()) continue;
        for (auto& q : D)
          if (q.id == d && std::find(q.destinos.begin(), q.destinos.end(), std::pair{m.ficha.id, e.id}) == q.destinos.end()) q.destinos.push_back({m.ficha.id, e.id});
      }
    return D;
  }();
  return D;
}
std::string dato_de_campo(const std::string& m, const std::string& c) {
  for (auto& d : datos_comunes())
    for (auto& [a, b] : d.destinos)
      if (a == m && b == c) return d.id;
  return "";
}

static const json* tabla_de(const json& r, const std::string& id) {
  for (auto& t : r["tablas"])
    if (t["id"] == id) return &t;
  return nullptr;
}
static json columnas(const json& t, const std::vector<std::string>& c, bool lista) {
  std::vector<int> k;
  for (auto& n : c)
    for (size_t i = 0; i < t["columnas"].size(); i++)
      if (t["columnas"][i]["id"] == n) k.push_back(i);
  json o = json::array();
  for (auto& f : t["filas"]) {
    if (lista) {
      o.push_back(f[k[0]]);
      continue;
    }
    json q = json::array();
    for (int i : k) q.push_back(f[i]);
    o.push_back(q);
  }
  return o;
}
std::vector<Aporte> aportes(const json& r) {
  std::vector<Aporte> a;
  std::string m = r["metodo"], n = r["nombre"];
  auto tab = [&](const char* metodo, const char* t, std::vector<std::string> c, bool lista, const char* dato,
                 const char* et) {
    if (m == metodo)
      if (auto* p = tabla_de(r, t)) a.push_back({dato, et, columnas(*p, c, lista)});
  };
  if (m == "hid.tc")
    for (auto& v : r["valores"])
      if (v["unidad"] == "h") a.push_back({"tc", v["nombre"], v["v"]});
  if (m == "hid.numero_curva")
    for (auto& v : r["valores"])
      if (v["id"] == "nc") a.push_back({"nc", "Número de curva usado", v["v"]});
  if (m == "met.mensual")
    for (auto& v : r["valores"])
      if (v["id"] == "mes_inicial") a.push_back({"mes_inicial", "Mes del primer dato", v["v"]});
  tab("est.ajuste", "cuantiles", {"T", "x"}, false, "lluvias", "Lluvia por periodo de retorno");
  tab("met.maximos", "anual", {"anio", "valor"}, false, "serie_anual", "Máximos anuales");
  tab("met.mensual", "mensual", {"valor"}, true, "serie_mensual", "Serie mensual");
  tab("met.tormenta", "hietograma", {"p"}, true, "hietograma", "Lluvia por intervalo");
  tab("hid.crecida", "hidrograma", {"q"}, true, "hidrograma", "Hidrograma de la crecida");
  for (const char* h : {"hid.hu_scs", "hid.hu_snyder", "hid.hu_clark", "hid.hu_nash"})
    if (m == h)
      if (auto* p = tabla_de(r, "hu")) {
        json u = columnas(*p, {"u"}, true);
        u.erase(0);
        a.push_back({"hu", "Hidrograma unitario", u});
      }
  for (const char* h : {"hid.horton", "hid.green_ampt", "hid.indice_phi"})
    tab(h, "intervalos", {"pe"}, true, "exceso", "Lluvia que escurre");
  return a;
}

Proyecto Proyecto::nuevo(const std::string& n) {
  Proyecto p;
  p.j = {{"formato", "yakusheds"},
         {"version", 1},
         {"motor", VERSION},
         {"nombre", n},
         {"creado", ahora()},
         {"modificado", ahora()},
         {"terreno", nullptr},
         {"cuenca", nullptr},
         {"cuencas", json::array()},
         {"activa", ""},
         {"estudios", json::object()},
         {"capas", json::array()},
         {"comunes", json::object()},
         {"series", json::array()},
         {"resultados", json::array()},
         {"registro", json::array()}};
  return p;
}
Proyecto Proyecto::abre(const std::string& r) {
  std::ifstream f(camino(r), std::ios::binary);
  if (!f) throw Error("archivo", "No se pudo abrir el proyecto.");
  Proyecto p;
  try {
    p.j = json::parse(f);
  } catch (const json::exception&) {
    throw Error("archivo", "El archivo no es un proyecto de YakuSheds o está dañado.");
  }
  if (!p.j.is_object() || p.j.value("formato", "") != "yakusheds")
    throw Error("archivo", "El archivo no es un proyecto de YakuSheds.");
  if (p.j.value("version", 0) > 1)
    throw Error("version", "El proyecto se guardó con una versión más nueva de YakuSheds. Actualice el programa.");
  json base = nuevo("").j;
  for (auto& [k, v] : base.items())
    if (!p.j.contains(k)) p.j[k] = v;
  if (p.j["cuencas"].empty() && !p.j["cuenca"].is_null()) {  // proyectos de la versión 0.1: una sola cuenca
    json c = p.j["cuenca"];
    c["id"] = "C1";
    c["nombre_propio"] = "Cuenca 1";
    c["visible"] = true;
    p.j["cuencas"].push_back(c);
    p.j["activa"] = "C1";
  }
  p.ruta = r;
  return p;
}
void Proyecto::guarda(const std::string& r) {
  json o = j;
  o["modificado"] = ahora();
  o["motor"] = VERSION;
  fs::path d = camino(r), t = d;
  t += ".tmp";
  if (!o["terreno"].is_null()) {
    std::error_code e;
    fs::path rel = fs::relative(camino(o["terreno"]["ruta"]), fs::absolute(d).parent_path(), e);
    o["terreno"]["relativa"] = e || rel.empty() ? "" : texto(rel);
  }
  {
    std::ofstream f(t, std::ios::binary);
    f << o.dump(1, ' ', false, json::error_handler_t::replace);
    if (!f)
      throw Error("archivo", "No se pudo escribir el proyecto. Revise el permiso de la carpeta y el espacio en disco.");
  }
  std::error_code e;
  fs::rename(t, d, e);
  if (e) {
    fs::remove(d, e);
    fs::rename(t, d, e);
  }
  if (e) throw Error("archivo", "No se pudo reemplazar el proyecto anterior: " + e.message());
  j = o;
  ruta = r;
  cambiado = false;
}
std::string Proyecto::terreno() const {
  if (j["terreno"].is_null()) return "";
  std::string a = j["terreno"]["ruta"];
  std::error_code e;
  if (fs::exists(camino(a), e)) return a;
  std::string r = j["terreno"].value("relativa", "");
  if (!r.empty() && !ruta.empty()) {
    fs::path q = fs::absolute(camino(ruta)).parent_path() / camino(r);
    if (fs::exists(q, e)) return texto(q.lexically_normal());
  }
  return a;
}
void Proyecto::pon_terreno(const std::string& r, const json& f) {
  std::error_code e;
  j["terreno"] = f;
  j["terreno"]["ruta"] = texto(fs::absolute(camino(r), e));
  j["cuenca"] = nullptr;
  j["cuencas"] = json::array();
  j["activa"] = "";
  cambiado = true;
  anota("Terreno: " + texto(camino(r).filename()));
}
std::string Proyecto::agrega_cuenca(const json& c, double x, double y, double um, const std::string& nombre) {
  int k = 1;
  for (auto& q : j["cuencas"]) k = std::max(k, std::stoi(q["id"].get<std::string>().substr(1)) + 1);
  json n = c;
  std::string id = "C" + std::to_string(k);
  n["id"] = id;
  n["nombre_propio"] = nombre.empty() ? "Cuenca " + std::to_string(k) : nombre;
  n["visible"] = true;
  n["salida"] = {{"x", x}, {"y", y}};
  n["umbral_km2"] = um;
  j["cuencas"].push_back(n);
  for (auto& v : c["valores"])
    if (v["id"] == "area") anota(n["nombre_propio"].get<std::string>() + " delimitada: " + cifra(v["v"].get<double>(), 5) + " km²");
  activa_cuenca(id);
  return id;
}
json* Proyecto::cuenca(const std::string& id) {
  for (auto& q : j["cuencas"])
    if (q["id"] == id) return &q;
  return nullptr;
}
void Proyecto::cambia_cuenca(const std::string& id, const json& c, double um) {
  auto* q = cuenca(id);
  if (!q) return;
  for (auto& [k, v] : c.items()) (*q)[k] = v;
  (*q)["umbral_km2"] = um;
  if (activa() == id) activa_cuenca(id);
}
void Proyecto::activa_cuenca(const std::string& id) {
  auto* q = cuenca(id);
  j["activa"] = q ? id : "";
  j["cuenca"] = q ? *q : json(nullptr);
  cambiado = true;
  if (q) vuelca(*q);
}
void Proyecto::quita_cuenca(const std::string& id) {
  auto& C = j["cuencas"];
  for (size_t i = 0; i < C.size(); i++)
    if (C[i]["id"] == id) {
      anota(C[i]["nombre_propio"].get<std::string>() + " quitada");
      C.erase(i);
      if (activa() == id) activa_cuenca(C.empty() ? "" : C[std::min(i, C.size() - 1)]["id"].get<std::string>());
      cambiado = true;
      return;
    }
}
void Proyecto::quita_serie(int i) {
  if (i < 0 || i >= (int)j["series"].size()) return;
  anota("Serie quitada: " + j["series"][i]["nombre"].get<std::string>());
  j["series"].erase(i);
  cambiado = true;
}
Proyecto::Foto Proyecto::toma() const {
  Foto f;
  for (auto& [k, v] : j.items()) {
    auto b = std::make_shared<const std::vector<std::uint8_t>>(json::to_cbor(v));
    Parte p = b;
    for (auto* l : {&antes_, &despues_})
      if (!l->empty())
        for (auto& [n, x] : l->back())
          if (n == k && *x == *b) p = x;
    f.emplace_back(k, p);
  }
  return f;
}
void Proyecto::vuelve(const Foto& f) {
  json n = json::object();
  for (auto& [k, b] : f) n[k] = json::from_cbor(*b);
  j = std::move(n);
}
void Proyecto::recuerda() {
  antes_.push_back(toma());
  if (antes_.size() > 25) antes_.erase(antes_.begin());
  despues_.clear();
}
bool Proyecto::deshace() {
  if (antes_.empty()) return false;
  despues_.push_back(toma());
  vuelve(antes_.back());
  antes_.pop_back();
  return cambiado = true;
}
bool Proyecto::rehace() {
  if (despues_.empty()) return false;
  antes_.push_back(toma());
  vuelve(despues_.back());
  despues_.pop_back();
  return cambiado = true;
}
void Proyecto::vuelca(const json& c) {
  auto v = [&](const char* id) {
    for (auto& q : c["valores"])
      if (q["id"] == id) return q["v"];
    return json(nullptr);
  };
  static const char* M[][2] = {{"area", "area"},
                               {"longitud", "cauce"},
                               {"desnivel", "desnivel"},
                               {"altura_media", "altura_media"},
                               {"pendiente_cuenca", "pendiente"},
                               {"pendiente_cauce", "pendiente_cauce"},
                               {"perimetro", "perimetro"},
                               {"centroide", "lc"},
                               {"lat", "lat"},
                               {"altitud", "zmed"}};
  for (auto& m : M) pon_comun(m[0], v(m[1]), "calculado", "Cuenca delimitada");
  if (auto* t = tabla_de(c, "perfil")) {
    json p = json::array();
    double u = -1;
    for (auto& f : (*t)["filas"])
      if (f[0].get<double>() > u) {
        p.push_back(f);
        u = f[0];
      }
    pon_comun("perfil", p, "calculado", "Cuenca delimitada");
  }
  if (auto* t = tabla_de(c, "hipsometrica")) {
    auto& f = (*t)["filas"];
    json p = json::array();
    double A = v("area");
    for (size_t i = 4; i < f.size(); i += 4) {
      double a = f[i - 4][1], b = f[i][1], q = (f[i - 4][0].get<double>() - f[i][0].get<double>()) / 100 * A;
      if (b > a) p.push_back({a, b, q});
    }
    pon_comun("franjas", p, "calculado", "Cuenca delimitada");
  }
  if (auto* t = tabla_de(c, "ordenes"))
    pon_comun("ordenes", columnas(*t, {"n", "l"}, false), "calculado", "Cuenca delimitada");
  if (!c.contains("morfologia")) return;
  const json& m = c["morfologia"];
  const char* de = "Cuenca delimitada";
  if (auto* t = tabla_de(m, "franjas")) {  // de 20 franjas a 5: bastan para la nieve
    json p = json::array();
    auto& f = (*t)["filas"];
    for (size_t i = 0; i + 3 < f.size(); i += 4) {
      double a = 0, z = 0;
      for (size_t k = i; k < i + 4; k++) a += f[k][1].get<double>(), z += f[k][0].get<double>() * f[k][1].get<double>();
      if (a > 0) p.push_back({z / a, a});
    }
    if (!p.empty()) pon_comun("franjas_z", p, "calculado", de);
  }
  if (auto* t = tabla_de(m, "tiempo_area")) pon_comun("tiempo_area", columnas(*t, {"t", "suma"}, false), "calculado", de);
  if (auto* t = tabla_de(m, "topografico"); t && !(*t)["filas"].empty()) pon_comun("topografia", columnas(*t, {"i", "a"}, false), "calculado", de);
  if (auto* t = tabla_de(m, "distancias")) {
    json p = json::array();
    for (auto& f : (*t)["filas"]) p.push_back({f[0], f[1], nullptr, nullptr});
    pon_comun("zonas", p, "calculado", de);
  }
  if (auto* t = tabla_de(m, "partes")) {
    json p = json::array();
    for (auto& f : (*t)["filas"]) p.push_back({f[0], f[1], nullptr, nullptr});
    if (p.size() > 1) pon_comun("subcuencas", p, "calculado", de);
  }
}
void Proyecto::pon_comun(const std::string& d, const json& v, const std::string& o, const std::string& n) {
  if (v.is_null()) return;
  std::function<json(const json&)> redondea = [&](const json& x) {  // 6 cifras: lo que se ve es lo que se usa
    if (x.is_number_float()) return json(std::stod(cifra(x.get<double>(), 6)));
    if (!x.is_array()) return x;
    json o = json::array();
    for (auto& q : x) o.push_back(redondea(q));
    return o;
  };
  j["comunes"][d] = {{"v", redondea(v)}, {"origen", o}, {"nota", n}};
  cambiado = true;
}
json Proyecto::comun(const std::string& d) const { return j["comunes"].contains(d) ? j["comunes"][d] : json(nullptr); }
json Proyecto::rellena(const std::string& m) const {
  json o = json::object();
  for (auto& d : datos_comunes())
    if (j["comunes"].contains(d.id))
      for (auto& [a, b] : d.destinos)
        if (a == m) o[b] = j["comunes"][d.id];
  // Las zonas de ModClark vienen sin número de curva: toman el del proyecto
  if (o.contains("zonas") && m == "hid.modclark" && j["comunes"].contains("nc"))
    for (auto& f : o["zonas"]["v"])
      if (f.size() > 2 && f[2].is_null()) f[2] = j["comunes"]["nc"]["v"];
  return o;
}
static json vinculos(const json& comunes, const json& r) {
  json vin = json::object();
  for (auto& [c, v] : r["entradas"].items()) {
    std::string d = dato_de_campo(r["metodo"], c);
    if (!d.empty() && comunes.contains(d) && comunes[d]["v"] == v) vin[c] = d;
  }
  return vin;
}
void Proyecto::cambia(const std::string& id, const json& in, const json& r) {
  for (auto& q : j["resultados"])
    if (q["id"] == id) {
      q["fecha"] = ahora();
      q["entradas"] = in;
      q["vinculos"] = vinculos(j["comunes"], r);
      q["resultado"] = r;
      cambiado = true;
      anota(id + " calculado otra vez: " + r["nombre"].get<std::string>());
      return;
    }
}
std::string Proyecto::agrega(const json& in, const json& r, const std::string& nota) {
  int k = 1;
  for (auto& q : j["resultados"]) k = std::max(k, std::stoi(q["id"].get<std::string>().substr(1)) + 1);
  std::string id = "R" + std::to_string(k);
  j["resultados"].push_back(
      {{"id", id}, {"fecha", ahora()}, {"nota", nota}, {"entradas", in}, {"vinculos", vinculos(j["comunes"], r)}, {"resultado", r}});
  cambiado = true;
  anota(id + ": " + r["nombre"].get<std::string>());
  return id;
}
void Proyecto::quita(const std::string& id) {
  auto& R = j["resultados"];
  for (size_t i = 0; i < R.size(); i++)
    if (R[i]["id"] == id) {
      R.erase(i);
      cambiado = true;
      anota(id + " borrado");
      return;
    }
}
const json* Proyecto::resultado(const std::string& id) const {
  for (auto& r : j["resultados"])
    if (r["id"] == id) return &r;
  return nullptr;
}
std::string Proyecto::estado(const json& g) const {
  for (auto& [c, d] : g["vinculos"].items())
    if (!j["comunes"].contains(d) || j["comunes"][d.get<std::string>()]["v"] != g["resultado"]["entradas"][c])
      return "desactualizado";
  return g["resultado"]["estado"];
}
void Proyecto::agrega_serie(const std::string& n, const std::string& u, int ini, const Vec& v) {
  json a = json::array();
  for (double x : v) a.push_back(std::isnan(x) ? json(nullptr) : json(x));
  j["series"].push_back({{"nombre", n}, {"unidad", u}, {"inicio", ini}, {"v", a}});
  cambiado = true;
  anota("Serie: " + n);
}
void Proyecto::anota(const std::string& t) { j["registro"].push_back({{"fecha", ahora()}, {"texto", t}}); }
}  // namespace ys
