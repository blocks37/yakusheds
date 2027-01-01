#include "csv.h"
#include <algorithm>
#include <charconv>
#include "fechas.h"
namespace ys {
static std::string limpia(std::string s) {
  while (!s.empty() && std::isspace((unsigned char)s.back())) s.pop_back();
  size_t i = 0;
  while (i < s.size() && std::isspace((unsigned char)s[i])) i++;
  s = s.substr(i);
  if (s.size() > 1 && s.front() == '"' && s.back() == '"') s = s.substr(1, s.size() - 2);
  return s;
}
static std::vector<std::string> corta(const std::string& l, char c) {
  std::vector<std::string> r;
  std::string s;
  bool q = false;
  for (char x : l) {
    if (x == '"') q = !q;
    if (x == c && !q) {
      r.push_back(limpia(s));
      s.clear();
    } else
      s += x;
  }
  r.push_back(limpia(s));
  return r;
}
double a_numero(const std::string& t, char dec) {
  std::string s;
  for (char c : limpia(t)) {
    if (c == dec)
      s += '.';
    else if (c == ' ' || (dec == ',' && c == '.') || (dec == '.' && c == ','))
      continue;
    else
      s += c;
  }
  if (s.empty()) return NaN;
  double v;
  const char* b = s.c_str() + (s[0] == '+');
  auto r = std::from_chars(b, s.c_str() + s.size(), v);
  if (r.ec != std::errc() || r.ptr != s.c_str() + s.size()) return NaN;
  return v == -99 || v == -99.9 || v == -999 || v == -9999 || v == -999.9 ? NaN : v;
}
int a_fecha(const std::string& t) {
  std::string s = limpia(t);
  int n[3] = {0, 0, 0}, k = 0, largo[3] = {0, 0, 0};
  size_t i = 0;
  if (s.size() == 8 && std::all_of(s.begin(), s.end(), ::isdigit)) {
    int f = std::stoi(s);
    return fecha_valida(f) ? f : 0;
  }
  while (i < s.size() && k < 3) {
    if (std::isdigit((unsigned char)s[i])) {
      while (i < s.size() && std::isdigit((unsigned char)s[i]) && largo[k] < 5) {
        n[k] = n[k] * 10 + (s[i] - '0');
        largo[k]++;
        i++;
      }
      k++;
    } else if (s[i] == '-' || s[i] == '/' || s[i] == '.')
      i++;
    else
      break;
  }
  if (k < 3) return 0;
  int f = largo[0] == 4 ? n[0] * 10000 + n[1] * 100 + n[2] : largo[2] == 4 ? n[2] * 10000 + n[1] * 100 + n[0] : 0;
  return fecha_valida(f) ? f : 0;
}
TablaTexto lee_tabla(const std::string& texto) {
  TablaTexto t;
  std::vector<std::string> L;
  {
    std::string s = texto;
    if (s.rfind("\xEF\xBB\xBF", 0) == 0) s = s.substr(3);
    std::string l;
    for (char c : s + "\n") {
      if (c == '\n') {
        if (!limpia(l).empty() && l[0] != '#') L.push_back(l);
        l.clear();
      } else if (c != '\r')
        l += c;
    }
  }
  if (L.empty()) throw Error("archivo", "El archivo está vacío.");
  // Separador: el que da más columnas y siempre el mismo número. La coma va al final porque también es decimal.
  int mejor = -1;
  for (char c : {'\t', ';', ',', ' '}) {
    std::map<size_t, int> h;
    int n = 0;
    for (auto& l : L) {
      h[corta(l, c).size()]++;
      if (++n > 200) break;
    }
    auto m = std::max_element(h.begin(), h.end(), [](auto& a, auto& b) { return a.second < b.second; });
    int p = m->first < 2 ? 0 : (int)(100.0 * m->second / n) * 10 + std::min<int>(9, m->first);
    if (p > mejor + (c == ',' || c == ' ' ? 100 : 0)) {
      mejor = p;
      t.separador = c;
    }
  }
  int comas = 0, puntos = 0;
  std::vector<std::vector<std::string>> F;
  for (auto& l : L) F.push_back(corta(l, t.separador));
  for (size_t i = 1; i < std::min<size_t>(F.size(), 400); i++)
    for (auto& c : F[i])
      if (!a_fecha(c)) {
        comas += std::count(c.begin(), c.end(), ',');
        puntos += std::count(c.begin(), c.end(), '.');
      }
  t.decimal = t.separador != ',' && comas > puntos ? ',' : '.';
  size_t n = 0;
  for (auto& f : F) n = std::max(n, f.size());
  bool cab = true;
  for (auto& c : F[0])
    if (!c.empty() && (a_fecha(c) || !std::isnan(a_numero(c, t.decimal)))) cab = false;
  if (cab)
    t.cabecera = F[0];
  else
    for (size_t i = 0; i < n; i++) t.cabecera.push_back("Columna " + std::to_string(i + 1));
  t.cabecera.resize(n);
  for (size_t i = cab; i < F.size(); i++) {
    F[i].resize(n);
    t.filas.push_back(F[i]);
  }
  if (t.filas.empty()) throw Error("archivo", "El archivo solo tiene cabecera.");
  return t;
}
Serie arma_serie(const TablaTexto& t, int cf, int cv) {
  std::map<long, double> m;
  int malas = 0;
  for (size_t i = 0; i < t.filas.size(); i++) {
    int f = a_fecha(t.filas[i].at(cf));
    if (!f) {
      malas++;
      continue;
    }
    long d = dia_corrido(f / 10000, f / 100 % 100, f % 100);
    if (!m.emplace(d, a_numero(t.filas[i].at(cv), t.decimal)).second)
      throw Error("fecha_repetida", "La fecha " + t.filas[i][cf] +
                                        " aparece dos veces. Una serie diaria necesita un solo valor por día.");
  }
  if (m.size() < 2) throw Error("dato", "No se reconocen las fechas de esa columna.");
  if (malas > (int)t.filas.size() / 20)
    throw Error("dato", std::to_string(malas) + " filas no tienen una fecha que se entienda.");
  Serie s;
  s.nombre = t.cabecera[cv];
  Fecha q = fecha(m.begin()->first);
  s.inicio = q.a * 10000 + q.m * 100 + q.d;
  long a = m.begin()->first, b = m.rbegin()->first;
  if (b - a > 200000) throw Error("dato", "Las fechas abarcan más de 500 años: revise el formato.");
  s.v.assign(b - a + 1, NaN);
  for (auto& [d, v] : m) s.v[d - a] = v;
  for (double v : s.v) s.huecos += std::isnan(v);
  return s;
}
std::string a_csv(const json& t, char sep, char dec) {
  std::string s = "\xEF\xBB\xBF";
  bool rot = t.contains("rotulos");
  if (rot) {
    s += "Método";
    s += sep;
  }
  auto celda = [&](std::string x) {
    return x.find(sep) != std::string::npos || x.find('"') != std::string::npos ? "\"" + x + "\"" : x;
  };
  size_t k = 0;
  for (auto& c : t["columnas"]) {
    if (k++) s += sep;
    std::string u = c["unidad"];
    s += celda(c["nombre"].get<std::string>() + (u.empty() ? "" : " (" + u + ")"));
  }
  s += "\r\n";
  size_t i = 0;
  for (auto& f : t["filas"]) {
    if (rot) {
      s += celda(t["rotulos"][i]);
      s += sep;
    }
    i++;
    k = 0;
    for (auto& x : f) {
      if (k++) s += sep;
      if (!x.is_null()) {
        std::string v = cifra(x.get<double>(), 10);
        std::replace(v.begin(), v.end(), '.', dec);
        s += v;
      }
    }
    s += "\r\n";
  }
  return s;
}
}  // namespace ys
