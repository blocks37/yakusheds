// YakuSheds · Servicio para asistentes: protocolo MCP por la entrada y la salida estándar, un mensaje JSON por renglón.
// El asistente pide cálculos; los hace el motor, con sus avisos, sus límites y sus fuentes. Solo lee proyectos: no los cambia.
#include <iostream>
#include "../api/yakusheds.h"
#include "../projects/proyecto.h"
#include "../projects/series.h"
namespace ys {
namespace {
json pide(char* t) {
  json j = json::parse(t);
  ys_libera(t);
  if (!j["ok"]) throw Error(j["error"]["codigo"], j["error"]["mensaje"], j["error"].value("campo", ""));
  return j["resultado"];
}
json texto(const char* d) { return {{"type", "string"}, {"description", d}}; }
json objeto(const char* d) { return {{"type", "object"}, {"description", d}}; }
json herramientas() {
  auto h = [](const char* n, const char* d, json p, std::vector<std::string> r = {}) {
    json e{{"type", "object"}, {"properties", p.is_null() ? json::object() : p}};
    if (!r.empty()) e["required"] = r;
    return json{{"name", n}, {"description", d}, {"inputSchema", e}, {"annotations", {{"readOnlyHint", true}}}};
  };
  return json::array(
      {h("buscar_metodos", "Busca entre los métodos de hidrología de YakuSheds. Sin texto, los da todos.", {{"texto", texto("Palabras del nombre, el propósito o el grupo")}}),
       h("ficha_metodo", "Datos que pide un método, con sus unidades, intervalos, supuestos, límites y fuentes. Léala antes de calcular.", {{"metodo", texto("Por ejemplo, hid.crecida")}}, {"metodo"}),
       h("ejemplo_metodo", "Datos de ejemplo de un método, con la forma que espera «calcular».", {{"metodo", texto("Identificador del método")}}, {"metodo"}),
       h("calcular", "Calcula un método. Los datos que mandan en el resultado llevan su origen: {\"v\": 75, \"origen\": \"medido|calculado|tabla|supuesto\"}. No invente un origen: si no lo sabe, pregunte.",
         {{"metodo", texto("Identificador del método")}, {"datos", objeto("Un valor por cada dato de la ficha")}, {"semilla", {{"type", "integer"}, {"description", "Para repetir un cálculo con azar"}}}, {"filas", {{"type", "integer"}, {"description", "Filas que se devuelven de cada tabla; 40 si no se dice"}}}}, {"metodo", "datos"}),
       h("incertidumbre", "Cuánto puede variar un resultado y qué dato lo causa: Monte Carlo, Morris o Sobol sobre cualquier método.", {{"pedido", objeto("{metodo, datos, salida, n, analisis, variables: [{id, dist, a, b, c}]}")}}, {"pedido"}),
       h("delimitar_cuenca", "Delimita la cuenca de un punto en un terreno y da su morfología.", {{"terreno", texto("Ruta de un GeoTIFF en este equipo")}, {"x", {{"type", "number"}, {"description", "Este, o longitud"}}}, {"y", {{"type", "number"}, {"description", "Norte, o latitud"}}}, {"radio_m", {{"type", "number"}, {"description", "Hasta dónde se busca el río"}}}}, {"terreno", "x", "y"}),
       h("leer_proyecto", "Resumen de un proyecto .yks: cuenca, series y resultados guardados.", {{"ruta", texto("Ruta del archivo .yks")}}, {"ruta"}),
       h("resultado_de_proyecto", "Un resultado guardado, completo, con sus datos, avisos y pasos.", {{"ruta", texto("Ruta del archivo .yks")}, {"id", texto("Por ejemplo, R3")}}, {"ruta", "id"}),
       h("datos_de_proyecto", "Los datos de un método que ya están en un proyecto: la cuenca y las series. Sirven para completar «calcular». El proyecto no se modifica.", {{"ruta", texto("Ruta del archivo .yks")}, {"metodo", texto("Identificador del método")}}, {"ruta", "metodo"}),
       h("version", "Versión del motor.", nullptr)});
}
std::string minus(std::string s) {  // sin mayúsculas ni tildes, para buscar
  for (auto [a, b] : {std::pair<const char*, const char*>{"á", "a"}, {"é", "e"}, {"í", "i"}, {"ó", "o"}, {"ú", "u"}, {"ü", "u"}, {"ñ", "n"}, {"Á", "a"}, {"É", "e"}, {"Í", "i"}, {"Ó", "o"}, {"Ú", "u"}, {"Ñ", "n"}})
    for (size_t p; (p = s.find(a)) != std::string::npos;) s.replace(p, std::char_traits<char>::length(a), b);
  for (char& c : s)
    if (c >= 'A' && c <= 'Z') c += 32;
  return s;
}
json recorta(json r, int n) {  // las tablas largas no le sirven a un asistente: van las primeras filas y cuántas hay
  for (auto& t : r["tablas"])
    if (const int k = t["filas"].size(); k > n) {
      t["filas"].erase(t["filas"].begin() + n, t["filas"].end());
      if (t.contains("rotulos") && (int)t["rotulos"].size() > n) t["rotulos"].erase(t["rotulos"].begin() + n, t["rotulos"].end());
      t["filas_en_total"] = k;
    }
  r.erase("graficos");
  if (r.contains("entradas"))
    for (auto& [k, v] : r["entradas"].items())
      if (v.is_array() && (int)v.size() > n) v = std::to_string(v.size()) + " datos";
  return r;
}
json usa(const std::string& h, const json& a) {
  auto pon = [&](const char* k) {
    if (!a.contains(k) || !a[k].is_string() || a[k].get<std::string>().empty()) throw Error("falta_dato", std::string("Falta «") + k + "».", k);
    return a[k].get<std::string>();
  };
  if (h == "version") return pide(ys_version());
  if (h == "buscar_metodos") {
    std::vector<std::string> p;
    std::string w;
    for (char c : minus(a.value("texto", std::string())) + " ")
      if (c == ' ') {
        if (!w.empty()) p.push_back(w);
        w.clear();
      } else
        w += c;
    json o = json::array();
    for (auto& m : Registro::uno().todos()) {
      const Ficha& f = m.ficha;
      const std::string t = minus(f.id + " " + f.nombre + " " + f.proposito + " " + f.modulo + " " + f.grupo);
      if (std::all_of(p.begin(), p.end(), [&](auto& q) { return t.find(q) != std::string::npos; })) o.push_back({{"id", f.id}, {"nombre", f.nombre}, {"grupo", f.modulo + ", " + f.grupo}, {"para_que", f.proposito}});
    }
    return {{"metodos", o}};
  }
  if (h == "ficha_metodo") return pide(ys_ficha(pon("metodo").c_str()));
  if (h == "ejemplo_metodo") return pide(ys_ejemplo(pon("metodo").c_str()));
  if (h == "calcular") {
    if (!a.contains("datos") || !a["datos"].is_object()) throw Error("falta_dato", "Falta «datos».", "datos");
    return recorta(pide(ys_calcular(pon("metodo").c_str(), a["datos"].dump().c_str(), a.value("semilla", 0ull), nullptr, nullptr)), std::max(1, a.value("filas", 40)));
  }
  if (h == "incertidumbre") return recorta(pide(ys_incertidumbre(a.at("pedido").dump().c_str(), 0, nullptr, nullptr)), 40);
  if (h == "delimitar_cuenca") {
    json q{{"terreno", pon("terreno")}, {"x", a.at("x")}, {"y", a.at("y")}};
    if (a.contains("radio_m")) q["radio_m"] = a["radio_m"];
    return recorta(pide(ys_cuenca(q.dump().c_str(), nullptr, nullptr)), 25);
  }
  if (h == "leer_proyecto" || h == "resultado_de_proyecto" || h == "datos_de_proyecto") {
    const Proyecto p = Proyecto::abre(pon("ruta"));
    if (h == "resultado_de_proyecto") {
      const json* r = p.resultado(pon("id"));
      if (!r) throw Error("dato", "El proyecto no tiene ese resultado.", "id");
      json o{{"id", (*r)["id"]}, {"fecha", (*r)["fecha"]}, {"nota", (*r)["nota"]}, {"estado", p.estado(*r)}, {"resultado", recorta((*r)["resultado"], 40)}};
      return o;
    }
    if (h == "datos_de_proyecto") {
      const std::string m = pon("metodo");
      Registro::uno().busca(m);  // da su propio error si no existe
      json o = llena_de_series(p, m);
      const json c = p.rellena(m);
      for (auto& [k, v] : c.items()) o[k] = v;
      return {{"metodo", m}, {"datos", o}};
    }
    json o{{"nombre", p.j["nombre"]}, {"cuencas", json::array()}, {"series", json::array()}, {"resultados", json::array()}};
    for (auto& c : p.j["cuencas"]) o["cuencas"].push_back({{"nombre", c["nombre_propio"]}, {"salida", c["salida"]}, {"valores", c.contains("morfologia") ? c["morfologia"]["valores"] : c["valores"]}});
    for (auto& s : p.j["series"]) o["series"].push_back({{"nombre", s["nombre"]}, {"clase", clase_serie(s)}, {"unidad", s["unidad"]}, {"inicio", s.value("inicio", json())}, {"datos", s.contains("v") ? s["v"].size() : s["filas"].size()}, {"generada", es_generada(s)}});
    for (auto& r : p.j["resultados"]) o["resultados"].push_back({{"id", r["id"]}, {"nombre", r["resultado"]["nombre"]}, {"fecha", r["fecha"]}, {"estado", p.estado(r)}, {"valores", r["resultado"]["valores"]}, {"avisos", r["resultado"]["avisos"]}});
    return o;
  }
  throw Error("dato", "No existe la herramienta «" + h + "».");
}
}  // namespace
int servicio_mcp() {
  std::ios::sync_with_stdio(false);
  auto manda = [](const json& j) { std::cout << j.dump(-1, ' ', false, json::error_handler_t::replace) << "\n" << std::flush; };
  for (std::string l; std::getline(std::cin, l);) {
    if (l.find_first_not_of(" \r\t") == std::string::npos) continue;
    json id = nullptr;
    try {
      const json q = json::parse(l);
      const bool pregunta = q.is_object() && q.contains("id");
      if (pregunta) id = q["id"];
      if (!q.is_object() || !q.contains("method") || !q["method"].is_string()) {
        manda({{"jsonrpc", "2.0"}, {"id", id}, {"error", {{"code", -32600}, {"message", "Petición no válida"}}}});
        continue;
      }
      if (!pregunta) continue;  // las notificaciones no llevan respuesta
      const std::string m = q["method"];
      const json a = q.contains("params") && q["params"].is_object() ? q["params"] : json::object();
      json r;
      if (m == "initialize") {
        static const std::vector<std::string> V{"2025-06-18", "2025-03-26", "2024-11-05"};
        const std::string v = a.value("protocolVersion", V[0]);
        r = {{"protocolVersion", std::find(V.begin(), V.end(), v) != V.end() ? v : V[0]}, {"capabilities", {{"tools", json::object()}}}, {"serverInfo", {{"name", "yakusheds"}, {"title", "YakuSheds"}, {"version", VERSION}}},
             {"instructions", "Motor de cálculo hidrológico. Busque el método, lea su ficha, y calcule con los datos del usuario. Diga siempre los avisos del resultado, sobre todo los de nivel «grave», y de dónde salió cada dato. No complete con valores de ejemplo."}};
      } else if (m == "ping")
        r = json::object();
      else if (m == "tools/list")
        r = {{"tools", herramientas()}};
      else if (m == "tools/call") {
        try {
          const json x = usa(a.value("name", std::string()), a.value("arguments", json::object()));
          r = {{"content", json::array({{{"type", "text"}, {"text", x.dump(1, ' ', false, json::error_handler_t::replace)}}})}, {"structuredContent", x}, {"isError", false}};
        } catch (const Error& e) {  // el asistente lo lee y puede corregir el dato
          r = {{"content", json::array({{{"type", "text"}, {"text", std::string(e.what()) + (e.campo.empty() ? "" : " [" + e.campo + "]")}}})}, {"isError", true}};
        } catch (const json::exception&) {
          r = {{"content", json::array({{{"type", "text"}, {"text", "Los datos no tienen la forma que pide la herramienta."}}})}, {"isError", true}};
        } catch (const std::exception& e) {
          r = {{"content", json::array({{{"type", "text"}, {"text", e.what()}}})}, {"isError", true}};
        }
      } else {
        manda({{"jsonrpc", "2.0"}, {"id", id}, {"error", {{"code", -32601}, {"message", "No existe el método " + m}}}});
        continue;
      }
      manda({{"jsonrpc", "2.0"}, {"id", id}, {"result", r}});
    } catch (const json::exception&) {
      manda({{"jsonrpc", "2.0"}, {"id", nullptr}, {"error", {{"code", -32700}, {"message", "No es JSON válido"}}}});
    }
  }
  return 0;
}
}  // namespace ys
