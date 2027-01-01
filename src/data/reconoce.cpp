#include "reconoce.h"
#include <algorithm>
#include "../core/numerico.h"
namespace ys {
std::string sencillo(const std::string& s) {
  std::string o;
  for (size_t i = 0; i < s.size(); i++) {
    const unsigned char c = s[i];
    if (c == 0xC3 && i + 1 < s.size()) {
      const unsigned char d = (unsigned char)s[++i] | 0x20;  // las mayúsculas acentuadas van 32 antes
      o += d >= 0xA0 && d <= 0xA5 ? 'a' : d >= 0xA8 && d <= 0xAB ? 'e' : d >= 0xAC && d <= 0xAF ? 'i' : d == 0xB1 ? 'n' : d >= 0xB2 && d <= 0xB6 ? 'o' : d >= 0xB9 && d <= 0xBC ? 'u' : ' ';
    } else
      o += (char)std::tolower(c);
  }
  return o;
}
static std::vector<std::string> palabras(const std::string& s) {
  std::vector<std::string> v(1);
  for (unsigned char c : s)
    if (std::isalnum(c) || c >= 0x80) v.back() += c;
    else if (!v.back().empty()) v.emplace_back();
  if (v.back().empty()) v.pop_back();
  return v;
}
// Lo que dice un texto. Vacío si no dice nada
static std::string dice(const std::string& t) {
  const auto P = palabras(t);
  auto hay = [&](std::initializer_list<const char*> l) { return std::any_of(l.begin(), l.end(), [&](const char* x) { return t.find(x) != std::string::npos; }); };
  auto es = [&](std::initializer_list<const char*> l) {
    return std::any_of(P.begin(), P.end(), [&](const std::string& p) { return std::any_of(l.begin(), l.end(), [&](const char* x) { return p == x; }); });
  };
  const bool mx = hay({"max"}) || es({"tx", "mayor"}), mn = hay({"min"}) || es({"tn", "menor"});
  if (hay({"evapo", "etp"}) || es({"pet", "et0", "eto", "etp", "etref", "ev"})) return "etp";
  if (hay({"lluv", "precip", "rain", "pluv", "pp24", "p24", "piscop", "chirps"}) || es({"pp", "p", "prec", "prcp", "ppt", "pr", "ptot"})) return "lluvia";
  if (hay({"caudal", "qobs", "q_obs", "discharge", "streamflow", "descarga", "aforo", "escorrent", "m3/s", "m³/s"}) || es({"q", "qm", "qmed", "qd", "flow"})) return "caudal";
  const bool te = hay({"temp", "tmax", "tmin", "tmed", "tmean", "tmx", "tmn", "tprom", "tavg", "t_m", "°c", "ºc"}) || es({"tx", "tn", "tm", "t", "t2m"});
  if (te) return mx ? "tmax" : mn ? "tmin" : "tmed";
  return "";
}
// Las columnas de CAMELS-PE, que trae el caudal como lámina (Llauca y otros, 2026)
static bool camels(const std::string& t, Reconocida& r) {
  struct C {
    const char *id, *tipo, *nombre, *unidad;
  };
  static const C T[] = {{"flow_obs", "caudal", "Caudal medido", "m³/s"}, {"prec_pisco", "lluvia", "Lluvia", "mm"}, {"pet_hs", "etp", "Evapotranspiración", "mm"}, {"tmin", "tmin", "Temperatura mínima", "°C"},
                        {"tmean", "tmed", "Temperatura media", "°C"}, {"tmax", "tmax", "Temperatura máxima", "°C"}, {"srad", "otra", "Radiación solar", "MJ/m²/día"}, {"vprp", "otra", "Presión de vapor", "hPa"}};
  for (auto& c : T)
    if (t == c.id) {
      r = {c.tipo, true, "Es una columna de CAMELS-PE"};
      r.nombre = c.nombre, r.unidad = c.unidad, r.lamina = t == "flow_obs";
      return true;
    }
  if (t == "flow_sim" || t.rfind("flow_obs_", 0) == 0) {
    r = {"otra", true, t == "flow_sim" ? "Es el caudal de otro modelo, no uno medido" : "Es una columna de control de CAMELS-PE"};
    r.salta = true;
    return true;
  }
  return false;
}
Reconocida reconoce(const std::string& titulo, const std::string& archivo, const Vec& v) {
  Reconocida r;
  if (camels(sencillo(titulo), r)) return r;
  if (std::string q = dice(sencillo(titulo)); !q.empty()) {
    r = {q, true, "Lo dice el título de la columna"};
    const std::string s = sencillo(titulo);
    r.lamina = q == "caudal" && (s.find("mm/d") != std::string::npos || s.find("mm d") != std::string::npos || s.find("mm/24") != std::string::npos);
    return r;
  }
  if (std::string q = dice(sencillo(archivo)); !q.empty()) return {q, true, "Lo dice el nombre del archivo"};
  Vec x;
  for (double a : v)
    if (!std::isnan(a)) x.push_back(a);
  const std::string t = sencillo(titulo);
  if (x.size() < 60 || t.find("mm") == std::string::npos) return r;
  const double ce = std::count_if(x.begin(), x.end(), [](double a) { return a <= 0; }) / (double)x.size(), mi = *std::min_element(x.begin(), x.end()), ma = *std::max_element(x.begin(), x.end()), cv = desviacion(x) / media(x);
  // La evapotranspiración no tiene días en cero y cambia poco de un día a otro; la lluvia, al revés
  if (ce < .01 && mi > .2 && cv < .6 && ma < 20) return {"etp", false, "Nunca llega a cero y cambia poco: parece evapotranspiración"};
  return {"lluvia", false, "Tiene días en cero y días altos: parece lluvia"};
}
bool parece_malla(const Vec& v) {
  size_t n = 0, c = 0;
  double m = 0;
  for (double a : v) {
    if (std::isnan(a)) continue;
    n++, c += a <= 0, m = std::max(m, a);
  }
  return n > 3650 && c < .25 * n && m < 30;  // una estación real pasa muchos días en cero y algún día de 10 años da más
}
}  // namespace ys
