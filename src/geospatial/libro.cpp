#include "libro.h"
#include <cpl_minixml.h>
#include <cpl_vsi.h>
#include <memory>
#include <set>
#include "../data/fechas.h"
namespace ys {
namespace {
struct Suelta {
  void operator()(CPLXMLNode* n) const { CPLDestroyXMLNode(n); }
};
using Xml = std::unique_ptr<CPLXMLNode, Suelta>;
Xml abre(const std::string& r) {
  GByte* b = nullptr;
  vsi_l_offset n = 0;
  if (!VSIIngestFile(nullptr, r.c_str(), &b, &n, 400 << 20) || !b) return nullptr;
  Xml x(CPLParseXMLString((const char*)b));
  VSIFree(b);
  return x;
}
std::string pelado(const char* s) {  // sin el espacio de nombres
  const char* p = std::strchr(s, ':');
  return p ? p + 1 : s;
}
template <class F>
void recorre(const CPLXMLNode* n, const char* etiqueta, F f) {  // todos los descendientes con esa etiqueta, en orden
  for (; n; n = n->psNext)
    if (n->eType == CXT_Element) {
      if (pelado(n->pszValue) == etiqueta) f(n);
      else recorre(n->psChild, etiqueta, f);
    }
}
std::string atributo(const CPLXMLNode* n, const char* a) {
  for (auto* c = n->psChild; c; c = c->psNext)
    if (c->eType == CXT_Attribute && pelado(c->pszValue) == a && c->psChild) return c->psChild->pszValue;
  return "";
}
std::string texto(const CPLXMLNode* n) {  // todo el texto de un nodo
  std::string s;
  for (auto* c = n->psChild; c; c = c->psNext) {
    if (c->eType == CXT_Text) s += c->pszValue;
    if (c->eType == CXT_Element && pelado(c->pszValue) != "rPh") s += texto(c);
  }
  return s;
}
}  // namespace
TablaTexto lee_libro(const std::string& ruta) {
  const std::string z = "/vsizip/{" + ruta + "}/";
  Xml wb = abre(z + "xl/workbook.xml");
  if (!wb) throw Error("formato", "No se pudo leer el libro de Excel. Si tiene contraseña o es un .xls antiguo, guárdelo como .xlsx o CSV.");
  // Textos compartidos
  std::vector<std::string> T;
  if (Xml x = abre(z + "xl/sharedStrings.xml")) recorre(x.get(), "si", [&](auto* n) { T.push_back(texto(n)); });
  // Qué estilos son fechas
  std::set<int> E;
  if (Xml x = abre(z + "xl/styles.xml")) {
    std::set<int> F;
    recorre(x.get(), "numFmt", [&](auto* n) {
      std::string c = atributo(n, "formatCode"), l;
      bool q = false;
      for (char k : c) {
        if (k == '"' || k == '[' || k == ']') q = !q;
        else if (!q) l += (char)std::tolower((unsigned char)k);
      }
      if (l.find('y') != std::string::npos || l.find('d') != std::string::npos || l.find("mm/") != std::string::npos) F.insert(std::atoi(atributo(n, "numFmtId").c_str()));
    });
    recorre(x.get(), "cellXfs", [&](auto* n) {
      int k = 0;
      recorre(n->psChild, "xf", [&](auto* e) {
        const int f = std::atoi(atributo(e, "numFmtId").c_str());
        if ((f >= 14 && f <= 17) || f == 22 || F.count(f)) E.insert(k);
        k++;
      });
    });
  }
  bool d1904 = false;
  recorre(wb.get(), "workbookPr", [&](auto* n) { const std::string v = atributo(n, "date1904"); d1904 = v == "1" || v == "true"; });
  std::map<std::string, std::string> L;
  if (Xml x = abre(z + "xl/_rels/workbook.xml.rels")) recorre(x.get(), "Relationship", [&](auto* n) { L[atributo(n, "Id")] = atributo(n, "Target"); });
  std::vector<std::string> H;
  recorre(wb.get(), "sheet", [&](auto* n) {
    if (std::string s = atributo(n, "state"); s == "hidden" || s == "veryHidden") return;
    // r:id y sheetId terminan distinto: el que interesa es r:id
    for (auto* c = n->psChild; c; c = c->psNext)
      if (c->eType == CXT_Attribute && std::strchr(c->pszValue, ':') && pelado(c->pszValue) == "id" && c->psChild) H.push_back(L[c->psChild->pszValue]);
  });
  for (auto& h : H) {
    if (h.empty()) continue;
    Xml x = abre(z + (h[0] == '/' ? h.substr(1) : "xl/" + h));
    if (!x) continue;
    std::vector<std::vector<std::string>> F;
    size_t ancho = 0;
    recorre(x.get(), "row", [&](auto* r) {
      std::vector<std::string> f;
      recorre(r->psChild, "c", [&](auto* c) {
        const std::string ref = atributo(c, "r"), t = atributo(c, "t"), s = atributo(c, "s");
        size_t k = 0;
        for (char q : ref) {
          if (!std::isalpha((unsigned char)q)) break;
          k = k * 26 + (std::toupper((unsigned char)q) - 'A' + 1);
        }
        k = ref.empty() ? f.size() : k - 1;
        if (k > 2000) return;
        std::string v;
        if (t == "inlineStr") v = texto(c);
        else recorre(c->psChild, "v", [&](auto* n) { v = texto(n); });
        if (t == "s") {
          const size_t i = std::strtoul(v.c_str(), nullptr, 10);
          v = i < T.size() ? T[i] : "";
        } else if ((t.empty() || t == "n") && !s.empty() && E.count(std::atoi(s.c_str())) && !v.empty()) {
          const long d = (long)std::floor(std::strtod(v.c_str(), nullptr)) + (d1904 ? 1462 : 0);
          const Fecha q = fecha(d - 25569);  // 25569: el 1 de enero de 1970 en Excel
          char b[24];
          std::snprintf(b, sizeof b, "%04d-%02d-%02d", q.a, q.m, q.d);
          v = b;
        }
        if (f.size() <= k) f.resize(k + 1);
        f[k] = v;
      });
      if (std::any_of(f.begin(), f.end(), [](auto& q) { return !q.empty(); })) ancho = std::max(ancho, f.size()), F.push_back(f);
    });
    // Se salta los títulos de encima: la tabla empieza en la primera fila con dos celdas o más
    size_t a = 0;
    auto llenas = [&](const std::vector<std::string>& f) { return std::count_if(f.begin(), f.end(), [](auto& q) { return !q.empty(); }); };
    while (a < F.size() && llenas(F[a]) < 2) a++;
    if (F.size() < a + 2) continue;
    TablaTexto t;
    t.separador = ';', t.decimal = '.';
    for (auto& f : F) f.resize(ancho);
    // ¿La primera fila es de títulos?
    bool cab = true;
    for (auto& q : F[a])
      if (!q.empty() && (a_fecha(q) || !std::isnan(a_numero(q, '.')))) cab = false;
    for (size_t i = 0; i < ancho; i++) t.cabecera.push_back(cab && !F[a][i].empty() ? F[a][i] : "Columna " + std::to_string(i + 1));
    t.filas.assign(F.begin() + a + cab, F.end());
    return t;
  }
  throw Error("archivo", "El libro de Excel no tiene una hoja con datos.");
}
}  // namespace ys
