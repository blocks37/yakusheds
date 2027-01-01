#include "yakusheds.h"
#include <cstring>
#include "../core/registro.h"
#include "../modeling/incertidumbre.h"
#ifdef YS_SIG
#include "../geospatial/terreno.h"
#endif
using namespace ys;
static char* copia(const std::string& s) {
  char* p = new char[s.size() + 1];
  std::memcpy(p, s.c_str(), s.size() + 1);
  return p;
}
static char* responde(const std::function<json()>& f) {
  json r;
  try {
    r = {{"ok", true}, {"resultado", f()}};
  } catch (const Error& e) {
    r = {{"ok", false}, {"error", {{"codigo", e.codigo}, {"mensaje", e.what()}, {"campo", e.campo}}}};
  } catch (const json::exception& e) {
    r = {{"ok", false}, {"error", {{"codigo", "json"}, {"mensaje", std::string("Los datos no se entienden: ") + e.what()}, {"campo", ""}}}};
  } catch (const std::bad_alloc&) {
    r = {{"ok", false}, {"error", {{"codigo", "memoria"}, {"mensaje", "No hay memoria para este cálculo."}, {"campo", ""}}}};
  } catch (const std::exception& e) {
    r = {{"ok", false}, {"error", {{"codigo", "interno"}, {"mensaje", std::string("Fallo del cálculo: ") + e.what()}, {"campo", ""}}}};
  }
  return copia(r.dump(-1, ' ', false, json::error_handler_t::replace));
}
static Contexto contexto(unsigned long long s, ys_avance a, void* d) {
  Contexto c;
  if (s) c.semilla = s;
  if (a) c.avance = [a, d](double f) { return a(f, d) != 0; };
  return c;
}
extern "C" {
char* ys_version(void) {
  return responde([] {
    json j{{"motor", VERSION}, {"metodos", Registro::uno().todos().size()}, {"sig", false}};
#ifdef YS_SIG
    j["sig"] = true;
    j["gdal"] = version_gdal();
#endif
    return j;
  });
}
char* ys_metodos(void) {
  return responde([] {
    json l = json::array();
    for (auto& m : Registro::uno().todos()) l.push_back({{"id", m.ficha.id}, {"nombre", m.ficha.nombre}, {"modulo", m.ficha.modulo}, {"grupo", m.ficha.grupo}, {"version", m.ficha.version}});
    return l;
  });
}
char* ys_ficha(const char* id) { return responde([&] { return Registro::uno().ficha(id); }); }
char* ys_ejemplo(const char* id) { return responde([&] { return Registro::uno().ejemplo(id); }); }
char* ys_calcular(const char* id, const char* datos, unsigned long long semilla, ys_avance a, void* d) {
  return responde([&] { return Registro::uno().ejecuta(id, json::parse(datos), contexto(semilla, a, d)); });
}
char* ys_incertidumbre(const char* pedido, unsigned long long semilla, ys_avance a, void* d) {
  return responde([&] { return incertidumbre(json::parse(pedido), contexto(semilla, a, d)); });
}
char* ys_cuenca(const char* pedido, ys_avance a, void* d) {
  return responde([&]() -> json {
#ifdef YS_SIG
    json p = json::parse(pedido);
    Contexto c = contexto(0, a, d);
    for (const char* k : {"terreno", "x", "y"})
      if (!p.contains(k)) throw Error("falta_dato", std::string("Falta «") + k + "».", k);
    Malla m = lee_terreno(p["terreno"], p.value("celda", 0.0), c);
    double x = p["x"], y = p["y"];
    if (p.value("grados", false)) a_terreno(m, x, y);
    Flujo f = calcula_flujo(m, c);
    auto s = propone_salidas(m, f, x, y, p.value("radio", 100.0));
    size_t k = p.value("propuesta", 0);
    if (k >= s.size()) throw Error("dato", "No existe esa propuesta de salida.", "propuesta");
    Cuenca q = delimita(m, f, s[k].celda, p.value("umbral_km2", 1.0), c);
    json r = cuenca_json(q);
    r["terreno"] = {{"crs", m.crs}, {"epsg", m.epsg}, {"celda_m", m.celda}, {"columnas", m.nx}, {"filas", m.ny}, {"reproyectado", m.reproyectada}};
    r["propuestas"] = json::array();
    for (auto& v : s) r["propuestas"].push_back({{"area_km2", v.area_km2}, {"distancia_m", v.distancia_m}, {"x", m.x(v.celda)}, {"y", m.y(v.celda)}});
    if (p.contains("exporta"))
      for (auto& v : p["exporta"]) exporta_cuenca(q, r, v);
    return r;
#else
    (void)pedido, (void)a, (void)d;
    throw Error("sin_sig", "Esta compilación del motor no trae el módulo de terreno.");
#endif
  });
}
void ys_carpeta_datos(const char* c) {
#ifdef YS_SIG
  datos_gdal(c);
#else
  (void)c;
#endif
}
void ys_libera(char* t) { delete[] t; }
}
