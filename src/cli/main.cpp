// YakuSheds · Línea de órdenes. Sirve para calcular sin ventana y para automatizar.
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include "../api/yakusheds.h"
#include "../core/tipos.h"
#ifdef _WIN32
#include <windows.h>
#endif
using ys::json;
namespace ys { int servicio_mcp(); }
static json pide(char* t) {
  json j = json::parse(t);
  ys_libera(t);
  return j;
}
static std::string lee(const std::string& r) {
  if (r == "-") {
    std::stringstream s;
    s << std::cin.rdbuf();
    return s.str();
  }
  std::ifstream f(r, std::ios::binary);
  if (!f) throw std::runtime_error("No se pudo abrir " + r);
  std::stringstream s;
  s << f.rdbuf();
  return s.str();
}
static int avance(double f, void*) {
  std::fprintf(stderr, "\r%3.0f %%", 100 * f);
  if (f >= 1) std::fprintf(stderr, "\r      \r");
  return 1;
}
static const char* AYUDA = R"(YakuSheds, motor de cálculo hidrológico
Autor: Juan Pablo Sebastián Chavarría Castillo

  yakusheds-cli lista                          métodos disponibles
  yakusheds-cli ficha <método>                 datos que pide, unidades, límites y fuentes
  yakusheds-cli ejemplo <método>               datos de ejemplo, listos para guardar en un archivo
  yakusheds-cli calcula <método> <datos.json>  calcula; con - lee de la entrada estándar
  yakusheds-cli varia <pedido.json>            cuánto puede variar un resultado y qué dato lo causa
  yakusheds-cli cuenca <pedido.json>           delimita una cuenca
  yakusheds-cli mcp                            servicio para asistentes que hablan el protocolo MCP
  yakusheds-cli version

Opciones: --json escribe la respuesta completa; --semilla N fija el azar.
)";
static void muestra(const json& r) {
  std::printf("%s  [%s]\n", r["nombre"].get<std::string>().c_str(), r["estado"].get<std::string>().c_str());
  for (auto& v : r["valores"]) std::printf("  %-52s %14s %s\n", v["nombre"].get<std::string>().c_str(), v["v"].is_null() ? "sin dato" : ys::cifra(v["v"], 7).c_str(), v["unidad"].get<std::string>().c_str());
  for (auto& a : r["avisos"]) std::printf("  %s: %s\n", a["nivel"] == "grave" ? "NO ADOPTAR" : a["nivel"] == "aviso" ? "Aviso" : "Nota", a["texto"].get<std::string>().c_str());
}
int main(int n, char** v) {
#ifdef _WIN32
  SetConsoleOutputCP(CP_UTF8);
#endif
  std::vector<std::string> a;
  bool crudo = false;
  unsigned long long semilla = 0;
  try {
    for (int i = 1; i < n; i++) {
      std::string s = v[i];
      if (s == "--json") crudo = true;
      else if (s == "--semilla" && i + 1 < n) semilla = std::stoull(v[++i]);
      else a.push_back(s);
    }
    if (a.empty() || a[0] == "ayuda" || a[0] == "--help" || a[0] == "-h") { std::fputs(AYUDA, stdout); return 0; }
    json r;
    if (a[0] == "mcp") return ys::servicio_mcp();
    if (a[0] == "version") r = pide(ys_version());
    else if (a[0] == "lista") r = pide(ys_metodos());
    else if (a.size() < 2) { std::fputs(AYUDA, stderr); return 2; }
    else if (a[0] == "ficha") r = pide(ys_ficha(a[1].c_str()));
    else if (a[0] == "ejemplo") r = pide(ys_ejemplo(a[1].c_str()));
    else if (a[0] == "calcula" && a.size() > 2) r = pide(ys_calcular(a[1].c_str(), lee(a[2]).c_str(), semilla, nullptr, nullptr));
    else if (a[0] == "varia") r = pide(ys_incertidumbre(lee(a[1]).c_str(), semilla, avance, nullptr));
    else if (a[0] == "cuenca") r = pide(ys_cuenca(lee(a[1]).c_str(), avance, nullptr));
    else { std::fputs(AYUDA, stderr); return 2; }
    if (!r["ok"]) { std::fprintf(stderr, "Error: %s\n", r["error"]["mensaje"].get<std::string>().c_str()); return 1; }
    json& q = r["resultado"];
    if (crudo || a[0] == "ficha" || a[0] == "ejemplo" || a[0] == "version") std::cout << q.dump(2) << "\n";
    else if (a[0] == "lista") {
      std::string m;
      for (auto& x : q) {
        if (x["modulo"] != m) { m = x["modulo"]; std::printf("\n%s\n", m.c_str()); }
        std::printf("  %-24s %s\n", x["id"].get<std::string>().c_str(), x["nombre"].get<std::string>().c_str());
      }
    } else muestra(q);
    return 0;
  } catch (const std::exception& e) {
    std::fprintf(stderr, "Error: %s\n", e.what());
    return 1;
  }
}
