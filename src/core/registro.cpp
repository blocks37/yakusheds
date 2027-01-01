#include "registro.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
namespace ys {
Vec Datos::lista(const std::string& k) const {
  Vec v;
  for (auto& x : j.at(k)) v.push_back(x.is_null() ? NaN : x.get<double>());
  return v;
}
std::vector<Vec> Datos::tabla(const std::string& k) const {
  std::vector<Vec> t;
  for (auto& f : j.at(k)) {
    Vec v;
    for (auto& x : f) v.push_back(x.is_null() ? NaN : x.get<double>());
    t.push_back(v);
  }
  return t;
}
Vec Datos::col(const std::string& k, int c) const {
  Vec v;
  for (auto& f : tabla(k)) v.push_back(c < (int)f.size() ? f[c] : NaN);
  return v;
}

std::string cifra(double v, int s) {
  if (std::isnan(v)) return "sin dato";
  char b[64];
  std::snprintf(b, sizeof b, "%.*g", s, v);
  if (std::strchr(b, 'e') && std::fabs(v) >= 1 && std::fabs(v) < 1e9) std::snprintf(b, sizeof b, "%.0f", v);
  return b;
}

// SHA-256 (FIPS 180-4)
std::string sha256(const std::string& s) {
  static const uint32_t K[64] = {
      0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
      0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
      0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
      0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
      0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
      0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
      0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
      0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
  uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  std::string m = s;
  uint64_t bits = (uint64_t)s.size() * 8;
  m += (char)0x80;
  while (m.size() % 64 != 56) m += (char)0;
  for (int i = 7; i >= 0; i--) m += (char)(bits >> (8 * i));
  auto R = [](uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
  for (size_t p = 0; p < m.size(); p += 64) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++) {
      w[i] = 0;
      for (int b = 0; b < 4; b++) w[i] = (w[i] << 8) | (uint8_t)m[p + 4 * i + b];
    }
    for (int i = 16; i < 64; i++) {
      uint32_t a = R(w[i - 15], 7) ^ R(w[i - 15], 18) ^ (w[i - 15] >> 3),
               b = R(w[i - 2], 17) ^ R(w[i - 2], 19) ^ (w[i - 2] >> 10);
      w[i] = w[i - 16] + a + w[i - 7] + b;
    }
    uint32_t a[8];
    std::memcpy(a, h, sizeof a);
    for (int i = 0; i < 64; i++) {
      uint32_t S1 = R(a[4], 6) ^ R(a[4], 11) ^ R(a[4], 25), ch = (a[4] & a[5]) ^ (~a[4] & a[6]),
               t1 = a[7] + S1 + ch + K[i] + w[i], S0 = R(a[0], 2) ^ R(a[0], 13) ^ R(a[0], 22),
               mj = (a[0] & a[1]) ^ (a[0] & a[2]) ^ (a[1] & a[2]), t2 = S0 + mj;
      for (int q = 7; q > 0; q--) a[q] = a[q - 1];
      a[4] += t1;
      a[0] = t1 + t2;
    }
    for (int i = 0; i < 8; i++) h[i] += a[i];
  }
  char o[65];
  for (int i = 0; i < 8; i++) std::snprintf(o + 8 * i, 9, "%08x", h[i]);
  return o;
}

Registro& Registro::uno() {
  static Registro r = [] {
    Registro x;
    inscribe_statistics(x);
    inscribe_extremos(x);
    inscribe_datos(x);
    inscribe_meteorology(x);
    inscribe_lluvias(x);
    inscribe_clima(x);
    inscribe_sequias(x);
    inscribe_escenarios(x);
    inscribe_hydrology(x);
    inscribe_campo(x);
    inscribe_procesos(x);
    inscribe_nieve(x);
    inscribe_gestion(x);
    inscribe_groundwater(x);
    inscribe_balance_sub(x);
    inscribe_modeling(x);
    inscribe_mensual(x);
    inscribe_propios(x);
    return x;
  }();
  return r;
}
void Registro::inscribe(Ficha f, Funcion fn) {
  if (i_.count(f.id)) throw std::logic_error("Método inscrito dos veces: " + f.id);
  if (f.fuentes.empty() || f.ecuacion.empty() || f.limites.empty()) throw std::logic_error("Ficha incompleta: " + f.id);
  for (auto& e : f.entradas)
    if (e.habitual && e.sensible)
      throw std::logic_error("Un dato que exige origen no puede tener valor de costumbre: " + f.id + "." + e.id);
  i_[f.id] = m_.size();
  m_.push_back({std::move(f), std::move(fn)});
}
bool Registro::hay(const std::string& id) const {
  return std::any_of(m_.begin(), m_.end(), [&](auto& q) { return q.ficha.id == id; });
}
const Metodo& Registro::busca(const std::string& id) const {
  auto p = i_.find(id);
  if (p == i_.end()) throw Error("metodo_desconocido", "No existe el método «" + id + "».");
  return m_[p->second];
}

static const char* TIPOS[] = {"numero", "entero", "opcion", "lista", "tabla", "texto"};
static bool activa(const Entrada& e, const json& j) {
  if (e.cuando.empty()) return true;
  size_t p = e.cuando.find('=');
  std::string k = e.cuando.substr(0, p), v = e.cuando.substr(p + 1);
  if (!j.contains(k) || !j[k].is_string()) return false;
  std::string x = j[k], s = "|" + v + "|";
  return s.find("|" + x + "|") != std::string::npos;
}

Datos valida(const Ficha& f, const json& in, json& ori, std::vector<Aviso>& av) {
  std::vector<const Entrada*> supuestos;
  static const std::vector<std::string> OK = {"medido", "calculado", "tabla", "supuesto"};
  if (!in.is_object()) throw Error("datos", "Los datos deben ser un objeto con nombre y valor.");
  Datos d;
  d.j = json::object();
  json crudo = json::object();
  for (auto& [k, v] : in.items()) {
    auto p = std::find_if(f.entradas.begin(), f.entradas.end(), [&](auto& e) { return e.id == k; });
    if (p == f.entradas.end()) throw Error("dato_desconocido", "«" + k + "» no es un dato de este método.", k);
    if (v.is_object()) {
      if (!v.contains("v")) throw Error("dato", "Al dato «" + p->nombre + "» le falta el valor «v».", k);
      crudo[k] = v["v"];
      json o = json::object();
      if (v.contains("origen")) {
        std::string s = v["origen"];
        if (std::find(OK.begin(), OK.end(), s) == OK.end())
          throw Error("origen", "El origen de «" + p->nombre + "» debe ser medido, calculado, tabla o supuesto.", k);
        o["origen"] = s;
      }
      if (v.contains("nota")) o["nota"] = v["nota"];
      ori[k] = o;
    } else
      crudo[k] = v;
  }
  // Una opción de costumbre que no viene toma su valor de costumbre, y queda anotado
  for (auto& e : f.entradas)
    if (e.tipo == Tipo::Opcion && e.habitual && (!crudo.contains(e.id) || crudo[e.id].is_null()) && activa(e, crudo)) {
      crudo[e.id] = e.ejemplo;
      ori[e.id] = {{"origen", "supuesto"}, {"nota", "Valor de costumbre"}};
    }
  for (auto& e : f.entradas) {
    if (!activa(e, crudo)) continue;
    bool falta = !crudo.contains(e.id) || crudo[e.id].is_null() || (e.opcional && crudo[e.id].is_array() && crudo[e.id].empty());
    if (falta) {
      if (e.opcional) continue;
      throw Error("falta_dato", "Falta «" + e.nombre + "»" + (e.unidad.empty() ? "" : " (" + e.unidad + ")") + ".",
                  e.id);
    }
    const json& v = crudo[e.id];
    auto dentro = [&](double x, const std::string& donde) {
      if (std::isnan(x) || std::isinf(x)) throw Error("dato", "«" + e.nombre + "»" + donde + " no es un número.", e.id);
      if (x < e.min || x > e.max)
        throw Error("fuera_de_intervalo",
                    "«" + e.nombre + "»" + donde + " vale " + cifra(x) + " y debe estar " +
                        (std::isinf(e.max)   ? "desde " + cifra(e.min)
                         : std::isinf(e.min) ? "hasta " + cifra(e.max)
                                             : "entre " + cifra(e.min) + " y " + cifra(e.max)) +
                        (e.unidad.empty() ? "" : " " + e.unidad) + ".",
                    e.id);
    };
    switch (e.tipo) {
      case Tipo::Numero:
      case Tipo::Entero:
        if (!v.is_number()) throw Error("dato", "«" + e.nombre + "» debe ser un número.", e.id);
        dentro(v.get<double>(), "");
        if (e.tipo == Tipo::Entero && std::fabs(v.get<double>() - std::round(v.get<double>())) > 1e-9)
          throw Error("dato", "«" + e.nombre + "» debe ser un número entero.", e.id);
        break;
      case Tipo::Opcion: {
        bool ok = v.is_string();
        if (ok)
          ok = std::any_of(e.opciones.begin(), e.opciones.end(), [&](auto& o) { return o.id == v.get<std::string>(); });
        if (!ok) {
          std::string s;
          for (auto& o : e.opciones) s += (s.empty() ? "" : ", ") + o.id;
          throw Error("dato", "«" + e.nombre + "» debe ser una de estas opciones: " + s + ".", e.id);
        }
        break;
      }
      case Tipo::Texto:
        if (!v.is_string() || v.get<std::string>().find_first_not_of(" \t\r\n") == std::string::npos) throw Error("dato", "«" + e.nombre + "» está vacío.", e.id);
        if (v.get<std::string>().size() > 20000) throw Error("dato", "«" + e.nombre + "» es demasiado largo.", e.id);
        break;
      case Tipo::Lista:
        if (!v.is_array() || v.empty()) throw Error("dato", "«" + e.nombre + "» debe ser una lista con datos.", e.id);
        for (size_t i = 0; i < v.size(); i++) {
          if (v[i].is_null()) continue;
          if (!v[i].is_number())
            throw Error("dato", "«" + e.nombre + "», dato " + std::to_string(i + 1) + ": no es un número.", e.id);
          dentro(v[i].get<double>(), ", dato " + std::to_string(i + 1) + ",");
        }
        break;
      case Tipo::Tabla:
        if (!v.is_array() || v.empty()) throw Error("dato", "«" + e.nombre + "» debe tener al menos una fila.", e.id);
        for (size_t i = 0; i < v.size(); i++) {
          if (!v[i].is_array() || v[i].size() != e.columnas.size())
            throw Error("dato",
                        "«" + e.nombre + "», fila " + std::to_string(i + 1) + ": debe tener " +
                            std::to_string(e.columnas.size()) + " columnas.",
                        e.id);
          for (auto& x : v[i])
            if (!x.is_null() && !x.is_number())
              throw Error("dato",
                          "«" + e.nombre + "», fila " + std::to_string(i + 1) + ": hay un dato que no es número.",
                          e.id);
        }
        break;
    }
    if (e.sensible) {
      std::string o = ori.contains(e.id) && ori[e.id].contains("origen") ? ori[e.id]["origen"].get<std::string>() : "";
      if (o.empty())
        throw Error(
            "falta_origen",
            "«" + e.nombre + "» manda en el resultado: indique de dónde sale (medido, calculado, tabla o supuesto).",
            e.id);
      if (o == "supuesto") supuestos.push_back(&e);
    }
    d.j[e.id] = v;
  }
  if (supuestos.size() == 1)
    av.push_back({"aviso", "«" + supuestos[0]->nombre + "» es un valor supuesto. Respáldelo antes de adoptar el resultado.", supuestos[0]->id});
  else if (!supuestos.empty()) {  // un solo aviso, aunque sean muchos
    std::string n;
    for (size_t i = 0; i < supuestos.size(); i++) n += (i ? i + 1 == supuestos.size() ? " y " : ", " : "") + supuestos[i]->nombre;
    av.push_back({"aviso", "Son valores supuestos: " + n + ". Respáldelos antes de adoptar el resultado.", supuestos[0]->id});
  }
  return d;
}

static json jn(double v) { return std::isfinite(v) ? json(v) : json(nullptr); }
json resultado_json(const Resultado& r) {
  json o;
  o["valores"] = json::array();
  for (auto& v : r.valores)
    o["valores"].push_back({{"id", v.id}, {"nombre", v.nombre}, {"unidad", v.unidad}, {"v", jn(v.v)}});
  o["principal"] = r.principal.empty() && !r.valores.empty() ? r.valores[0].id : r.principal;
  o["tablas"] = json::array();
  for (auto& t : r.tablas) {
    json c = json::array(), f = json::array();
    for (auto& x : t.columnas) c.push_back({{"id", x.id}, {"nombre", x.nombre}, {"unidad", x.unidad}});
    for (auto& x : t.filas) {
      json q = json::array();
      for (double y : x) q.push_back(jn(y));
      f.push_back(q);
    }
    json q{{"id", t.id}, {"nombre", t.nombre}, {"columnas", c}, {"filas", f}};
    if (!t.rotulos.empty()) q["rotulos"] = t.rotulos;
    o["tablas"].push_back(q);
  }
  o["avisos"] = json::array();
  for (auto& a : r.avisos) o["avisos"].push_back({{"nivel", a.nivel}, {"texto", a.texto}, {"campo", a.campo}});
  o["pasos"] = json::array();
  for (auto& p : r.pasos)
    o["pasos"].push_back({{"que", p.que}, {"formula", p.formula}, {"sustitucion", p.sustitucion}});
  o["graficos"] = json::array();
  for (auto& g : r.graficos) {
    json s = json::array();
    for (auto& x : g.series) {
      json q{{"columna", x.columna}, {"tipo", x.tipo}};
      if (x.eje_invertido) q["eje_invertido"] = true;
      s.push_back(q);
    }
    json q{{"titulo", g.titulo}, {"tabla", g.tabla}, {"x", g.x}, {"escala_x", g.escala_x}, {"series", s}};
    for (auto& m : g.marcas) q["marcas"].push_back({{"x", std::isnan(m.x) ? json(nullptr) : json(m.x)}, {"y", std::isnan(m.y) ? json(nullptr) : json(m.y)}, {"texto", m.texto}});
    if (!g.caja.empty()) q["caja"] = g.caja;
    if (!g.eje_y.empty()) q["eje_y"] = g.eje_y;
    o["graficos"].push_back(q);
  }
  return o;
}
json ficha_json(const Ficha& f) {
  json e = json::array();
  for (auto& x : f.entradas) {
    json q{{"id", x.id}, {"nombre", x.nombre}, {"unidad", x.unidad}, {"tipo", TIPOS[(int)x.tipo]}};
    if (std::isfinite(x.min)) q["min"] = x.min;
    if (std::isfinite(x.max)) q["max"] = x.max;
    q["ejemplo"] = x.ejemplo;
    if (!x.opciones.empty()) {
      q["opciones"] = json::array();
      for (auto& o : x.opciones) q["opciones"].push_back({{"id", o.id}, {"nombre", o.nombre}});
    }
    if (!x.columnas.empty()) {
      q["columnas"] = json::array();
      for (auto& c : x.columnas) q["columnas"].push_back({{"id", c.id}, {"nombre", c.nombre}, {"unidad", c.unidad}});
    }
    if (x.sensible) q["exige_origen"] = true;
    if (x.opcional) q["opcional"] = true;
    if (x.habitual) q["habitual"] = true;
    if (!x.cuando.empty()) q["cuando"] = x.cuando;
    if (!x.ayuda.empty()) q["ayuda"] = x.ayuda;
    e.push_back(q);
  }
  json s = json::array();
  for (auto& x : f.fuentes) s.push_back({{"texto", x.texto}, {"doi", x.doi}});
  return {{"id", f.id},
          {"nombre", f.nombre},
          {"modulo", f.modulo},
          {"grupo", f.grupo},
          {"version", f.version},
          {"proposito", f.proposito},
          {"ecuacion", f.ecuacion},
          {"entradas", e},
          {"supuestos", f.supuestos},
          {"limites", f.limites},
          {"fuentes", s}};
}
json Registro::ficha(const std::string& id) const { return ficha_json(busca(id).ficha); }
json Registro::ejemplo(const std::string& id) const {
  const Ficha& f = busca(id).ficha;
  json base = json::object(), o = json::object();
  for (auto& e : f.entradas) base[e.id] = e.ejemplo;
  for (auto& e : f.entradas) {
    if (!activa(e, base) || e.ejemplo.is_null()) continue;
    if (e.sensible)
      o[e.id] = {{"v", e.ejemplo}, {"origen", "supuesto"}, {"nota", "Valor de ejemplo"}};
    else
      o[e.id] = e.ejemplo;
  }
  return o;
}
json Registro::ejecuta(const std::string& id, const json& in, Contexto ctx) const {
  const Metodo& m = busca(id);
  json ori = json::object();
  std::vector<Aviso> av;
  Datos d = valida(m.ficha, in, ori, av);
  Resultado r = m.f(d, ctx);
  r.avisos.insert(r.avisos.begin(), av.begin(), av.end());
  std::string estado = "calculado";
  for (auto& a : r.avisos) {
    if (a.nivel == "grave")
      estado = "no_adoptar";
    else if (a.nivel == "aviso" && estado == "calculado")
      estado = "con_avisos";
  }
  json o{{"metodo", id},
         {"nombre", m.ficha.nombre},
         {"version_metodo", m.ficha.version},
         {"version_motor", VERSION},
         {"estado", estado},
         {"huella", sha256(id + "@" + m.ficha.version + d.j.dump())},
         {"entradas", d.j},
         {"origenes", ori}};
  json q = resultado_json(r);
  for (auto& [k, v] : q.items()) o[k] = v;
  return o;
}
}  // namespace ys
