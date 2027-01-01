#include "productos.h"
#include <queue>
#include <map>
#include <set>
#include "../core/hilos.h"
#include "../core/registro.h"
namespace ys {
static const int DX[8] = {1, 1, 0, -1, -1, -1, 0, 1}, DY[8] = {0, 1, 1, 1, 0, -1, -1, -1};
static const double PASO[8] = {1, 1.4142135623730951, 1, 1.4142135623730951,
                               1, 1.4142135623730951, 1, 1.4142135623730951};
static const std::uint32_t TONOS[12] = {0x3b7fb6, 0xe08a3c, 0x4f9d69, 0xb5566b, 0x7f6bb3, 0xc9a93a,
                                        0x3aa3a0, 0xa9724e, 0x6f8fc9, 0x9bb64c, 0xd47fa6, 0x5e7a86};
const std::vector<ClaseProducto>& productos() {
  static const std::vector<ClaseProducto> P{
      {"altitud", "Altitud", "Relieve", "Altura del terreno"},
      {"bandas", "Bandas de altitud", "Relieve", "Franjas de igual desnivel con su área"},
      {"pendiente", "Pendiente", "Relieve", "Inclinación de cada celda, por Horn"},
      {"clases_pendiente", "Clases de pendiente", "Relieve", "De plano a muy escarpado"},
      {"orientacion", "Orientación", "Relieve", "Hacia dónde mira cada ladera"},
      {"curvatura_perfil", "Curvatura en el perfil", "Relieve", "Dónde el agua acelera o frena"},
      {"curvatura_planta", "Curvatura en planta", "Relieve", "Dónde el flujo se junta o se abre"},
      {"subcuencas", "Subcuencas", "Red", "Una por cada tramo de río"},
      {"pfafstetter", "Unidades de Pfafstetter", "Red", "Nueve unidades, como las codifica la ANA"},
      {"distancia", "Distancia a la salida", "Red", "Metros que recorre el agua"},
      {"isocronas", "Isócronas", "Red", "Horas que tarda el agua en llegar a la salida"},
      {"hand", "Altura sobre el río", "Red", "Desnivel hasta el cauce más cercano aguas abajo"},
      {"area_d8", "Área que drena, D8", "Flujo", "Una sola dirección por celda"},
      {"area_dinf", "Área que drena, D-infinito", "Flujo", "Reparte entre dos celdas, según el ángulo"},
      {"area_mfd", "Área que drena, flujo múltiple", "Flujo", "Reparte entre todas las celdas más bajas"},
      {"humedad", "Índice de humedad", "Flujo", "ln(a/tan β): dónde se junta el agua"},
      {"potencia", "Potencia del flujo", "Flujo", "a·tan β: dónde el agua erosiona"},
      {"ls", "Factor LS", "Erosión", "Largo y pendiente de la ladera, para RUSLE"},
      {"rusle", "Pérdida de suelo, RUSLE", "Erosión", "R·K·LS·C·P en cada celda"},
      {"lluvia_anual", "Lluvia anual", "Balance del agua", "De una estación y su gradiente con la altitud, o de un ráster"},
      {"etr_anual", "Evapotranspiración real anual", "Balance del agua", "Por Turc, con lluvia y temperatura, o de un ráster"},
      {"escorrentia_anual", "Escorrentía anual", "Balance del agua", "Lluvia menos evapotranspiración real en cada celda"},
      {"embalse", "Embalse en la salida", "Embalse", "Espejo de agua, hondura y volumen con una presa en la salida de la cuenca"},
      {"propio", "Un mapa suyo", "Otros", "Cualquier ráster: SSEBop, MOD16, GLEAM, PISCO, suelos…"}};
  return P;
}
static int baja(const Cuenca& c, int i) { return i + DX[(int)c.dir[i]] + DY[(int)c.dir[i]] * c.m->nx; }
template <class F>
static std::vector<float> cada(const Cuenca& c, F f) {
  std::vector<float> v(c.m->z.size(), NAN);
  en_paralelo(c.m->ny, [&](int a, int b) {
    for (int i = a * c.m->nx; i < b * c.m->nx; i++)
      if (c.dentro[i]) v[i] = (float)f(i);
  });
  return v;
}
static std::vector<float> pendientes(const Cuenca& c) {
  return cada(c, [&](int i) {
    double x, y;
    return pendiente_en(*c.m, i, x, y) ? std::hypot(x, y) : NaN;
  });
}
static void limites(Producto& p, double a, double b) {
  std::vector<float> u;
  for (size_t i = 0; i < p.v.size(); i += 1 + p.v.size() / 400000)
    if (!std::isnan(p.v[i])) u.push_back(p.v[i]);
  if (u.empty()) return;
  auto q = [&](double f) {
    size_t k = f * (u.size() - 1);
    std::nth_element(u.begin(), u.begin() + k, u.end());
    return (double)u[k];
  };
  p.v0 = q(a);
  p.v1 = std::max(p.v0 + 1e-9, q(b));
}
// Reparte el área de cada celda entre las que la reciben. `rec` llena hasta 8 destinos con su fracción.
static std::vector<double> reparte(const Cuenca& c,
                                   const std::function<int(int, std::array<int, 8>&, std::array<double, 8>&)>& rec) {
  std::vector<std::uint8_t> e(c.dentro.size(), 0);
  std::array<int, 8> d;
  std::array<double, 8> w;
  for (int i : c.orden)
    for (int k = 0, n = rec(i, d, w); k < n; k++) e[d[k]]++;
  std::vector<double> a(c.dentro.size(), 0);
  std::vector<int> pila;
  for (int i : c.orden) {
    a[i] = 1;
    if (!e[i]) pila.push_back(i);
  }
  while (!pila.empty()) {
    int i = pila.back();
    pila.pop_back();
    for (int k = 0, n = rec(i, d, w); k < n; k++) {
      a[d[k]] += a[i] * w[k];
      if (--e[d[k]] == 0) pila.push_back(d[k]);
    }
  }
  return a;
}
static std::vector<double> dinf(const Cuenca& c) {  // Tarboton (1997): la faceta más empinada de ocho
  const Malla& m = *c.m;
  static const int E1[8] = {0, 6, 6, 4, 4, 2, 2, 0}, E2[8] = {7, 7, 5, 5, 3, 3, 1, 1};  // vecinas en cruz y en diagonal
  return reparte(c, [&](int i, std::array<int, 8>& d, std::array<double, 8>& w) {
    if (i == c.salida) return 0;
    const double z = c.relleno[i], D = m.celda;
    double mejor = 0, r = 0;
    int f = -1;
    auto en = [&](int k) { return i + DX[k] + DY[k] * m.nx; };
    for (int k = 0; k < 8; k++) {
      int a = en(E1[k]), b = en(E2[k]);
      if (!c.dentro[a] && !c.dentro[b]) continue;
      double z1 = c.dentro[a] ? c.relleno[a] : z + 1e3, z2 = c.dentro[b] ? c.relleno[b] : z + 1e3;
      double s1 = (z - z1) / D, s2 = (z1 - z2) / D, g = std::atan2(s2, s1), s = std::hypot(s1, s2);
      if (g < 0) g = 0, s = s1;
      if (g > PI / 4) g = PI / 4, s = (z - z2) / (D * std::sqrt(2.0));
      if (s > mejor + 1e-12) mejor = s, r = g, f = k;
    }
    if (f < 0) {
      d[0] = baja(c, i);
      w[0] = 1;
      return 1;
    }
    double q = r / (PI / 4);
    int n = 0;
    if (q < 1 - 1e-9 && c.dentro[en(E1[f])] && c.relleno[en(E1[f])] < z) d[n] = en(E1[f]), w[n++] = 1 - q;
    if (q > 1e-9 && c.dentro[en(E2[f])] && c.relleno[en(E2[f])] < z) d[n] = en(E2[f]), w[n++] = q;
    if (!n) {
      d[0] = baja(c, i);
      w[0] = 1;
      return 1;
    }
    double t = 0;
    for (int k = 0; k < n; k++) t += w[k];
    for (int k = 0; k < n; k++) w[k] /= t;
    return n;
  });
}
static std::vector<double> mfd(const Cuenca& c) {  // Quinn y otros (1991), con el exponente de Freeman (1991)
  const Malla& m = *c.m;
  return reparte(c, [&](int i, std::array<int, 8>& d, std::array<double, 8>& w) {
    if (i == c.salida) return 0;
    int n = 0;
    double t = 0;
    for (int k = 0; k < 8; k++) {
      int j = i + DX[k] + DY[k] * m.nx;
      if (!c.dentro[j]) continue;
      double s = ((double)c.relleno[i] - c.relleno[j]) / PASO[k];
      if (s <= 0) continue;
      d[n] = j;
      t += w[n++] = std::pow(s, 1.1);
    }
    if (!n) {
      d[0] = baja(c, i);
      w[0] = 1;
      return 1;
    }
    for (int k = 0; k < n; k++) w[k] /= t;
    return n;
  });
}
static std::vector<float> factor_ls(const Cuenca& c, const std::vector<float>& s, double largo_max) {
  // L de Desmet y Govers (1996), S de McCool y otros (1987)
  const double D = c.m->celda, D2 = D * D, tope = std::max(D2, largo_max * D);
  return cada(c, [&](int i) {
    double t = std::isnan(s[i]) ? 0 : s[i], q = std::sin(std::atan(t));
    double b = q / .0896 / (3 * std::pow(q, .8) + .56), e = b / (1 + b);
    double gx, gy, x = 1;
    if (pendiente_en(*c.m, i, gx, gy) && std::hypot(gx, gy) > 0) x = (std::fabs(gx) + std::fabs(gy)) / std::hypot(gx, gy);
    double A = std::min(tope, (c.acum[i] - 1) * D2);
    double L = (std::pow(A + D2, e + 1) - std::pow(A, e + 1)) / (std::pow(D, e + 2) * std::pow(x, e) * std::pow(22.13, e));
    return L * (t < .09 ? 10.8 * q + .03 : 16.8 * q - .5);
  });
}
// Horas hasta la salida: velocidad de Maidment y otros (1996), proporcional a la raíz de pendiente por área,
// y todo ajustado para que la celda más lejana tarde el tiempo de concentración.
static std::vector<float> tiempos(const Cuenca& c, const std::vector<float>& s, double tc) {
  const double D = c.m->celda;
  double med = 0;
  std::vector<float> v(c.m->z.size(), 0);
  for (int i : c.orden) {
    double q = std::max(.001, std::isnan(s[i]) ? .001 : (double)s[i]);
    v[i] = std::sqrt(q * c.acum[i]);
    med += v[i] / c.orden.size();
  }
  std::vector<float> t(c.m->z.size(), NAN);
  double mx = 0;
  t[c.salida] = 0;
  for (int i : c.orden) {
    if (i == c.salida) continue;
    double u = std::clamp(.1 * v[i] / med, .02, 2.0);
    t[i] = t[baja(c, i)] + (float)(PASO[(int)c.dir[i]] * D / u / 3600);
    mx = std::max<double>(mx, t[i]);
  }
  if (tc > 0 && mx > 0)
    for (int i : c.orden) t[i] *= tc / mx;
  return t;
}
static json datos_tc(const Cuenca& c) {
  return {{"area", c.area},
          {"longitud", c.cauce_km},
          {"desnivel", std::max(.1, c.desnivel)},
          {"altura_media", std::max(.1, c.zmed - c.m->z[c.salida])},
          {"pendiente_cuenca", std::max(.01, c.pendiente)}};
}
static double tc_de(const Cuenca& c, const json& par) {
  if (par.contains("tc") && par["tc"].is_number()) return par["tc"];
  json r = Registro::uno().ejecuta("hid.tc", datos_tc(c));
  double m = NaN;
  for (auto& v : r["valores"])
    if ((v["id"] == "mediana_validas" || (v["id"] == "mediana" && std::isnan(m))) && v["v"].is_number()) m = v["v"];
  return m;
}
static std::vector<float> por_subcuenca(const Cuenca& c, int& n, std::vector<int>& boca) {
  std::vector<float> v(c.m->z.size(), NAN);
  std::vector<int> t(c.m->z.size(), -1);
  n = c.red.size();
  boca.assign(n, -1);
  for (int k = 0; k < n; k++) {
    auto& q = c.red[k].celdas;
    size_t u = q.back() == c.salida ? q.size() : q.size() - 1;
    for (size_t j = 0; j < u; j++) t[q[j]] = k;
    boca[k] = q[std::max<size_t>(1, u) - 1];
  }
  for (int i : c.orden) {
    int k = t[i] >= 0 ? t[i] : i == c.salida ? 0 : t[baja(c, i)];
    t[i] = k;
    v[i] = k;
  }
  return v;
}
static std::vector<float> pfafstetter(const Cuenca& c, int nivel, std::vector<std::string>& nombres) {
  const Malla& m = *c.m;
  const int n = m.z.size();
  std::vector<int> cod(n, 0);
  // Una pasada por unidad: el curso principal sigue siempre la mayor área; las cuatro mayores afluentes son pares.
  std::vector<std::pair<int, int>> bocas{{c.salida, 0}};
  for (int L = 0; L < nivel; L++) {
    std::vector<int> sub(n, -1);
    std::vector<std::pair<int, int>> sig;
    for (auto& [b, padre] : bocas) {
      auto arriba = [&](int i, int& mayor, std::vector<int>& otras) {
        mayor = -1;
        otras.clear();
        for (int d = 0; d < 8; d++) {
          int j = i + DX[d] + DY[d] * m.nx;
          if (j < 0 || j >= n || !c.dentro[j] || c.dir[j] != (d + 4) % 8 || cod[j] != cod[b]) continue;
          if (mayor < 0 || c.acum[j] > c.acum[mayor]) {
            if (mayor >= 0) otras.push_back(mayor);
            mayor = j;
          } else
            otras.push_back(j);
        }
      };
      std::vector<int> eje, o;
      std::vector<std::array<int, 3>> afl;  // área, posición en el eje, celda
      for (int i = b; i >= 0;) {
        eje.push_back(i);
        int g;
        arriba(i, g, o);
        for (int j : o) afl.push_back({(int)c.acum[j], (int)eje.size() - 1, j});
        i = g;
      }
      std::sort(afl.begin(), afl.end(), [](auto& x, auto& y) { return x[0] > y[0]; });
      if (afl.size() > 4) afl.resize(4);
      std::sort(afl.begin(), afl.end(), [](auto& x, auto& y) { return x[1] < y[1]; });
      size_t k = 0;
      int inter = 1;
      for (size_t p = 0; p < eje.size(); p++) {
        sub[eje[p]] = inter;
        if (inter % 2 && (p == 0 || sub[eje[p - 1]] != inter)) sig.push_back({eje[p], 0});
        while (k < afl.size() && afl[k][1] == (int)p) {
          sub[afl[k][2]] = 2 * ((int)k + 1);
          sig.push_back({afl[k][2], 0});
          k++;
          inter = 2 * (int)k + 1;
        }
      }
    }
    for (int i : c.orden) {
      if (sub[i] < 0) sub[i] = sub[baja(c, i)];
      // aún se compara con el código anterior: se cambia al final
    }
    for (int i : c.orden) cod[i] = cod[i] * 10 + sub[i];
    bocas = sig;
  }
  std::map<int, int> ix;
  for (int i : c.orden) ix.emplace(cod[i], 0);
  int k = 0;
  nombres.clear();
  for (auto& [q, w] : ix) {
    w = k++;
    nombres.push_back(std::to_string(q));
  }
  std::vector<float> v(n, NAN);
  for (int i : c.orden) v[i] = ix[cod[i]];
  return v;
}
static std::string corto(double v) {
  char b[32];
  std::snprintf(b, sizeof b, "%.4g", v);
  return b;
}

Producto producto(const Cuenca& c, const std::string& id, const json& par, const Contexto& ctx) {
  Producto p;
  p.id = id;
  for (auto& q : productos())
    if (q.id == id) p.nombre = q.nombre;
  if (p.nombre.empty()) throw Error("no_existe", "No existe ese mapa: " + id);
  const Malla& m = *c.m;
  const double k = m.celda * m.celda / 1e6;
  const size_t N = m.z.size();
  auto num = [&](const char* q, double si) { return par.contains(q) && par[q].is_number() ? par[q].get<double>() : si; };
  auto clasifica = [&](const std::vector<float>& v, const Vec& cortes) {
    std::vector<float> o(N, NAN);
    for (int i : c.orden)
      if (!std::isnan(v[i])) o[i] = std::upper_bound(cortes.begin(), cortes.end(), (double)v[i]) - cortes.begin();
    return o;
  };
  auto areas = [&](const std::string& que) {  // área de cada clase
    Vec a(p.clases.size(), 0);
    for (int i : c.orden)
      if (!std::isnan(p.v[i])) a[(int)p.v[i]] += k;
    p.columnas = {{"clase", que, ""}, {"area", "Área", "km²"}, {"parte", "Parte de la cuenca", "%"}};
    for (size_t i = 0; i < a.size(); i++) p.tabla.push_back({(double)i, a[i], 100 * a[i] / c.area});
  };
  if (id == "altitud") {
    p.unidad = "m";
    p.rampa = "altitud";
    p.v = cada(c, [&](int i) { return m.z[i]; });
    p.v0 = c.zmin;
    p.v1 = c.zmax;
  } else if (id == "bandas") {
    int n = std::clamp((int)num("bandas", 10), 2, 20);
    double h = (c.zmax - c.zmin) / n;
    p.rampa = "clases";
    Vec q;
    for (int i = 1; i < n; i++) q.push_back(c.zmin + i * h);
    p.v = clasifica(m.z, q);
    static const std::uint32_t B[7] = {0x5f9a6c, 0x9dbb78, 0xd5d791, 0xe9c987, 0xcf9a66, 0xa87a5e, 0xd9d4d2};
    for (int i = 0; i < n; i++) {
      double t = n > 1 ? 6.0 * i / (n - 1) : 0;
      int a = std::min(5, (int)t);
      double f = t - a;
      auto ca = [&](int s) { return (std::uint32_t)((1 - f) * (B[a] >> s & 255) + f * (B[a + 1] >> s & 255)) << s; };
      p.clases.push_back({corto(std::round(c.zmin + i * h)) + " a " + corto(std::round(c.zmin + (i + 1) * h)) + " m",
                          ca(16) | ca(8) | ca(0)});
    }
    areas("Banda");
  } else if (id == "pendiente") {
    p.unidad = "%";
    p.rampa = "pendiente";
    p.v = pendientes(c);
    for (auto& q : p.v) q *= 100;
    limites(p, 0, .98);
    p.v0 = 0;
  } else if (id == "clases_pendiente") {
    p.rampa = "clases";
    auto s = pendientes(c);
    for (auto& q : s) q *= 100;
    p.v = clasifica(s, {2, 4, 8, 15, 25, 50, 75});
    p.clases = {{"Plano, 0 a 2 %", 0x2f8056},           {"Suave, 2 a 4 %", 0x74aa5c},
                {"Moderado, 4 a 8 %", 0xb9d06a},        {"Inclinado, 8 a 15 %", 0xf0e07a},
                {"Fuerte, 15 a 25 %", 0xf0b454},        {"Empinado, 25 a 50 %", 0xe37d3c},
                {"Muy empinado, 50 a 75 %", 0xc4452f}, {"Escarpado, más de 75 %", 0x8a1c26}};
    areas("Pendiente");
  } else if (id == "orientacion") {
    p.rampa = "clases";
    std::vector<float> a = cada(c, [&](int i) {
      double x, y;
      if (!pendiente_en(m, i, x, y)) return NaN;
      if (std::hypot(x, y) < .01) return 8.0;
      double g = std::atan2(-x, -y) * 180 / PI;  // hacia abajo, desde el norte y a la derecha
      return (double)((int)std::floor((g + 360 + 22.5) / 45) % 8);
    });
    p.v = a;
    p.clases = {{"Norte", 0xd64541},   {"Noreste", 0xe9a03b}, {"Este", 0xe6d64c},  {"Sureste", 0x78b854}, {"Sur", 0x349882},
                {"Suroeste", 0x3a84be}, {"Oeste", 0x545cb2},   {"Noroeste", 0xa254a0}, {"Plano", 0xb8c0be}};
    areas("Orientación");
  } else if (id == "curvatura_perfil" || id == "curvatura_planta") {  // Zevenbergen y Thorne (1987)
    p.unidad = "1/100 m";
    p.rampa = "divergente";
    bool pf = id == "curvatura_perfil";
    const double D = m.celda;
    p.v = cada(c, [&](int i) {
      int x = i % m.nx, y = i / m.nx;
      if (x < 1 || y < 1 || x >= m.nx - 1 || y >= m.ny - 1) return NaN;
      const float *a = &m.z[i - m.nx], *b = &m.z[i], *e = &m.z[i + m.nx];
      double d = ((b[-1] + b[1]) / 2.0 - b[0]) / (D * D), f = ((a[0] + e[0]) / 2.0 - b[0]) / (D * D),
             g = (-a[-1] + a[1] + e[-1] - e[1]) / (4 * D * D), h = (-b[-1] + b[1]) / (2 * D), j = (a[0] - e[0]) / (2 * D),
             q = h * h + j * j;
      if (q < 1e-12) return 0.0;
      return pf ? -200 * (d * h * h + f * j * j + g * h * j) / q : 200 * (d * j * j + f * h * h - g * h * j) / q;
    });
    limites(p, .02, .98);
    p.v1 = std::max(std::fabs(p.v0), std::fabs(p.v1));
    p.v0 = -p.v1;
  } else if (id == "subcuencas") {
    Cuenca q = c;
    const auto largo = largos(c);
    double u = num("area_minima", 0);
    if (u <= 0) {  // entre 15 y 40 subcuencas, según el tamaño
      u = c.area / 25;
      traza_red(q, u);
      for (int j = 0; j < 6 && q.red.size() > 40; j++) traza_red(q, u *= 1.4);
      for (int j = 0; j < 6 && q.red.size() < 12; j++) traza_red(q, u /= 1.4);
    } else
      traza_red(q, u);
    int n;
    std::vector<int> b;
    p.v = por_subcuenca(q, n, b);
    p.rampa = "clases";
    // Entre dos uniones muy cercanas queda un pedazo de ladera diminuto: pasa a la subcuenca de aguas abajo
    std::vector<int> cuantas(n, 0), va(n);
    for (int i : c.orden) cuantas[(int)p.v[i]]++;
    for (int i = 0; i < n; i++) va[i] = cuantas[i] >= .0025 * c.orden.size() || b[i] == c.salida ? i : (int)p.v[baja(c, b[i])];
    auto raiz = [&](int i) {
      for (int w = 0; va[i] != i && w < n; w++) i = va[i];
      return i;
    };
    Vec extra(n, 0);  // el río del pedazo se suma al tramo que lo recibe
    std::vector<int> or_;
    for (int i = 0; i < n; i++) {
      if (const int w = raiz(i); w == i)
        or_.push_back(i);
      else
        for (size_t j = 0; j + 1 < q.red[i].celdas.size(); j++) extra[w] += largo[q.red[i].celdas[j]] - largo[q.red[i].celdas[j + 1]];
    }
    std::vector<int> ra(n);
    for (int i = 0; i < n; i++) ra[i] = raiz(i);
    for (auto& w : p.v)
      if (!std::isnan(w)) w = ra[(int)w];
    const int n0 = n;
    n = or_.size();
    std::sort(or_.begin(), or_.end(), [&](int x, int y) { return largo[b[x]] < largo[b[y]]; });
    std::vector<int> nu(n0);
    for (int i = 0; i < n; i++) nu[or_[i]] = i;
    for (auto& w : p.v)
      if (!std::isnan(w)) w = nu[(int)w];
    for (int i = 0; i < n; i++) p.clases.push_back({"Subcuenca " + std::to_string(i + 1), TONOS[(i * 5) % 12]});
    auto s = pendientes(c);
    std::vector<Vec> t(n, Vec(5, 0));  // celdas, altura, pendiente, mínima, máxima
    for (auto& w : t) w[3] = INF, w[4] = -INF;
    for (int i : c.orden) {
      auto& w = t[(int)p.v[i]];
      w[0]++;
      w[1] += m.z[i];
      w[2] += std::isnan(s[i]) ? 0 : s[i];
      w[3] = std::min<double>(w[3], m.z[i]);
      w[4] = std::max<double>(w[4], m.z[i]);
    }
    p.columnas = {{"clase", "Subcuenca", ""},           {"area", "Área", "km²"},           {"parte", "Parte de la cuenca", "%"},
                  {"zmed", "Altitud media", "m"},       {"zmin", "Altitud mínima", "m"},    {"zmax", "Altitud máxima", "m"},
                  {"pendiente", "Pendiente media", "%"}, {"rio", "Largo del tramo", "km"}, {"recibe", "Área que recibe", "km²"},
                  {"dist", "Distancia hasta la salida", "km"}};
    for (int i = 0; i < n; i++) {
      auto& w = t[i];
      auto& r = q.red[or_[i]];
      double L = extra[or_[i]];
      for (size_t j = 0; j + 1 < r.celdas.size(); j++) L += largo[r.celdas[j]] - largo[r.celdas[j + 1]];
      p.tabla.push_back({(double)i, w[0] * k, 100 * w[0] * k / c.area, w[1] / w[0], w[3], w[4], 100 * w[2] / w[0], L / 1000,
                         q.acum[b[or_[i]]] * k, largo[b[or_[i]]] / 1000});
      p.salidas.push_back(b[or_[i]]);
    }
  } else if (id == "embalse") {
    // Nivel al que se moja cada celda: el mayor terreno del camino más bajo desde la presa. Así no se llenan hoyos sueltos
    const double alto = num("altura", 0), z0 = m.z[c.salida], dz = num("paso", 0) > 0 ? num("paso", 0) : std::max(.5, std::ceil(alto / 20 * 2) / 2);
    if (!(alto > 0)) throw Error("falta_dato", "Escriba la altura de la presa, en metros.", "altura");
    if (alto > c.zmax - z0) throw Error("dato", "La presa pasa la cota más alta de la cuenca. Lo más alto posible son " + cifra(c.zmax - z0, 4) + " m.", "altura");
    if (alto / dz > 1000) throw Error("dato", "El paso es demasiado pequeño para esa altura.", "paso");
    std::vector<float> ni(m.z.size(), NAN);
    using Q = std::pair<float, int>;
    std::priority_queue<Q, std::vector<Q>, std::greater<Q>> cola;
    ni[c.salida] = m.z[c.salida], cola.push({m.z[c.salida], c.salida});
    std::vector<Q> mojadas;  // nivel y celda, de menor a mayor
    while (!cola.empty()) {
      const auto [h, i] = cola.top();
      cola.pop();
      if (h > z0 + alto) break;
      mojadas.push_back({h, i});
      for (int d = 0; d < 8; d++) {
        const int x = i % m.nx + DX[d], y = i / m.nx + DY[d];
        if (x < 0 || y < 0 || x >= m.nx || y >= m.ny) continue;
        const int j = m.i(x, y);
        if (!c.dentro[j] || !std::isnan(ni[j])) continue;
        ni[j] = std::max(h, m.z[j]), cola.push({ni[j], j});
      }
    }
    p.unidad = "m";
    p.v.assign(m.z.size(), NAN);
    for (auto& [h, i] : mojadas)
      if (h < z0 + alto) p.v[i] = (float)(z0 + alto - m.z[i]);
    p.v0 = 0, p.v1 = alto;
    p.columnas = {{"cota", "Cota", "m"}, {"altura", "Altura sobre el río", "m"}, {"area", "Espejo de agua", "ha"}, {"volumen", "Volumen", "hm³"}};
    size_t n = 0;
    double sz = 0;  // alturas de lo mojado, sobre la salida
    for (int s = 0; s <= (int)std::ceil(alto / dz - 1e-9); s++) {
      const double h = std::min(alto, s * dz);
      while (n < mojadas.size() && mojadas[n].first < z0 + h) sz += m.z[mojadas[n].second] - z0, n++;
      p.tabla.push_back({z0 + h, h, n * k * 100, (n * h - sz) * k});
    }
    const auto& f = p.tabla.back();
    p.resumen = {{"Cota del río en la presa", "m", z0}, {"Cota del agua", "m", f[0]}, {"Espejo de agua", "ha", f[2]}, {"Volumen", "hm³", f[3]}, {"Área que drena", "km²", c.area}};
  } else if (id == "pfafstetter") {
    std::vector<std::string> n;
    p.v = pfafstetter(c, std::clamp((int)num("nivel", 1), 1, 3), n);
    p.rampa = "clases";
    for (size_t i = 0; i < n.size(); i++) p.clases.push_back({"Unidad " + n[i], TONOS[(i * 5) % 12]});
    areas("Unidad");
  } else if (id == "distancia") {
    p.unidad = "km";
    const auto largo = largos(c);
    p.v = cada(c, [&](int i) { return largo[i] / 1000; });
    limites(p, 0, 1);
  } else if (id == "isocronas") {
    p.unidad = "h";
    double tc = tc_de(c, par);
    p.v = tiempos(c, pendientes(c), tc);
    p.v0 = 0;
    p.v1 = tc;
    int n = 20;
    Vec a(n, 0);
    for (int i : c.orden) a[std::min(n - 1, (int)(n * p.v[i] / tc))] += k;
    p.columnas = {{"t", "Tiempo", "h"}, {"area", "Área que aporta", "km²"}, {"suma", "Área acumulada", "%"}};
    double s = 0;
    for (int i = 0; i < n; i++) p.tabla.push_back({tc * (i + 1) / n, a[i], 100 * (s += a[i]) / c.area});
  } else if (id == "hand") {
    p.unidad = "m";
    p.v.assign(N, NAN);
    std::vector<float> b(N, 0);
    for (int i : c.orden) {
      b[i] = c.strahler[i] || i == c.salida ? c.relleno[i] : b[baja(c, i)];
      p.v[i] = c.relleno[i] - b[i];
    }
    limites(p, 0, .97);
    p.v0 = 0;
  } else if (id == "area_d8" || id == "area_dinf" || id == "area_mfd") {
    p.unidad = "km²";
    p.logaritmica = true;
    if (id == "area_d8")
      p.v = cada(c, [&](int i) { return c.acum[i] * k; });
    else {
      auto a = id == "area_dinf" ? dinf(c) : mfd(c);
      p.v = cada(c, [&](int i) { return a[i] * k; });
    }
    p.v0 = k;
    p.v1 = c.area;
  } else if (id == "humedad" || id == "potencia") {
    auto a = mfd(c);
    auto s = pendientes(c);
    bool h = id == "humedad";
    p.unidad = h ? "" : "m";
    p.rampa = h ? "azul" : "calor";
    p.logaritmica = !h;
    p.v = cada(c, [&](int i) {
      double t = std::max(.001, std::isnan(s[i]) ? .001 : (double)s[i]), e = a[i] * m.celda;
      return h ? std::log(e / t) : e * t;
    });
    limites(p, .02, .99);
  } else if (id == "ls" || id == "rusle") {
    p.v = factor_ls(c, pendientes(c), num("largo_max", 300));
    p.rampa = "calor";
    if (id == "rusle") {
      p.unidad = "t/ha·año";
      std::map<std::string, std::vector<float>> R;
      for (auto* q : {"r", "k", "c", "p"}) {
        std::string f = std::string(q) + "_archivo";
        if (par.contains(f) && par[f].is_string() && !par[f].get<std::string>().empty()) R[q] = raster_sobre(m, par[f]);
        else if (!par.contains(q) || !par[q].is_number())
          throw Error("falta", std::string("Falta el factor ") + (char)std::toupper(q[0]) + " de RUSLE.", q);
      }
      auto f = [&](const char* q, int i) { return R.count(q) ? (double)R[q][i] : par[q].get<double>(); };
      for (int i : c.orden) p.v[i] *= f("r", i) * f("k", i) * f("c", i) * f("p", i);
      Vec cor{5, 10, 25, 50, 100, 200}, a(7, 0);
      double t = 0, n = 0;
      for (int i : c.orden)
        if (!std::isnan(p.v[i])) {
          a[std::upper_bound(cor.begin(), cor.end(), (double)p.v[i]) - cor.begin()] += k;
          t += p.v[i];
          n++;
        }
      p.columnas = {{"desde", "Desde", "t/ha·año"}, {"area", "Área", "km²"}, {"parte", "Parte de la cuenca", "%"}};
      for (int i = 0; i < 7; i++) p.tabla.push_back({i ? cor[i - 1] : 0, a[i], 100 * a[i] / c.area});
      p.resumen = {{"Media de la cuenca", "t/ha·año", t / n}, {"Total de la cuenca", "t/año", t * k * 100}};
    }
    limites(p, 0, .97);
    p.v0 = 0;
  } else if (id == "lluvia_anual" || id == "etr_anual" || id == "escorrentia_anual") {
    // Cada dato es un número en una altitud, con su gradiente, o un ráster
    const double zm = [&] {
      double s = 0;
      for (int i : c.orden) s += m.z[i];
      return s / c.orden.size();
    }();
    auto trae = [&](const char* q, const char* z, double gr, const char* falta) {
      const std::string f = std::string(q) + "_archivo";
      if (par.contains(f) && par[f].is_string() && !par[f].get<std::string>().empty()) return raster_sobre(m, par[f]);
      if (!par.contains(q) || !par[q].is_number()) throw Error("falta", falta, q);
      const double v0 = par[q], z0 = num(z, zm);
      return cada(c, [&](int i) { return v0 + gr * (m.z[i] - z0); });
    };
    auto P = trae("p", "zp", num("gp", 0) / 100, "Falta la lluvia anual.");
    for (auto& w : P) w = std::max(0.f, w);
    std::vector<float> E;
    const bool pide = id != "lluvia_anual";
    if (pide && par.contains("etr_archivo") && par["etr_archivo"].is_string())
      E = raster_sobre(m, par["etr_archivo"]);
    else if (pide) {
      auto T = trae("t", "zt", num("gt", -6.5) / 1000, "Falta la temperatura media del año.");
      E = cada(c, [&](int i) {  // Turc (1954)
        const double t = T[i], L = std::max(1.0, 300 + 25 * t + .05 * t * t * t), q = P[i] / L;
        return q > .316 ? P[i] / std::sqrt(.9 + q * q) : (double)P[i];
      });
    }
    p.unidad = "mm/año";
    p.rampa = id == "etr_anual" ? "verde" : "azul";
    p.v = id == "lluvia_anual" ? P : id == "etr_anual" ? E : cada(c, [&](int i) { return (double)P[i] - E[i]; });
    for (size_t i = 0; i < N; i++)
      if (!c.dentro[i]) p.v[i] = NAN;
    const int n = 10;
    std::vector<Vec> t(n, Vec(4, 0));  // celdas, P, E, Q
    Vec s(4, 0);
    for (int i : c.orden) {
      const double e = pide ? E[i] : 0;
      if (std::isnan(P[i]) || std::isnan(e)) continue;
      const int b = std::clamp((int)(n * (m.z[i] - c.zmin) / std::max(1e-9, (double)c.zmax - c.zmin)), 0, n - 1);
      for (auto* w : {&t[b], &s}) (*w)[0]++, (*w)[1] += P[i], (*w)[2] += e, (*w)[3] += P[i] - e;
    }
    if (!s[0]) throw Error("dato", "Los mapas no cubren la cuenca.");
    p.columnas = {{"z", "Altitud", "m"}, {"area", "Área", "km²"}, {"p", "Lluvia", "mm"}};
    if (pide) p.columnas.push_back({"e", "ETR", "mm"}), p.columnas.push_back({"q", "Escurre", "mm"});
    for (int b = 0; b < n; b++) {
      if (!t[b][0]) continue;
      Vec f{c.zmin + (b + .5) * (c.zmax - c.zmin) / n, t[b][0] * k, t[b][1] / t[b][0]};
      if (pide) f.push_back(t[b][2] / t[b][0]), f.push_back(t[b][3] / t[b][0]);
      p.tabla.push_back(f);
    }
    p.resumen = {{"Lluvia media", "mm/año", s[1] / s[0]}};
    if (pide) {
      p.resumen.push_back({"ETR media", "mm/año", s[2] / s[0]});
      p.resumen.push_back({"Escorrentía media", "mm/año", s[3] / s[0]});
      p.resumen.push_back({"Caudal medio", "m³/s", s[3] * k * 1e6 * 1e-3 / (365.25 * 86400)});
    }
    if (s[0] < .99 * c.orden.size()) p.resumen.push_back({"Parte de la cuenca con dato", "%", 100 * s[0] / c.orden.size()});
    limites(p, .005, .995);
  } else if (id == "propio") {
    if (!par.contains("archivo_archivo")) throw Error("falta", "Elija el ráster.", "archivo");
    const double f = num("factor", 1);
    auto R = raster_sobre(m, par["archivo_archivo"]);
    p.v = cada(c, [&](int i) { return R[i] * f; });
    double s = 0, n = 0, a = INF, b = -INF;
    for (int i : c.orden)
      if (!std::isnan(p.v[i])) s += p.v[i], n++, a = std::min<double>(a, p.v[i]), b = std::max<double>(b, p.v[i]);
    if (!n) throw Error("dato", "El ráster no cubre la cuenca.");
    p.rampa = a < 0 && b > 0 ? "divergente" : "azul";
    p.resumen = {{"Media de la cuenca", "", s / n}, {"Mínimo", "", a}, {"Máximo", "", b}, {"Parte de la cuenca con dato", "%", 100 * n / c.orden.size()}};
    limites(p, .005, .995);
    if (p.rampa == "divergente") p.v1 = std::max(std::fabs(p.v0), std::fabs(p.v1)), p.v0 = -p.v1;
  }
  ctx.informa(1);
  return p;
}

Cuenca parte(const Cuenca& c, const Producto& sub, int k, const Contexto& ctx) {
  if (k < 0 || k >= (int)sub.salidas.size()) throw Error("dato", "Esa subcuenca no existe.");
  Flujo f;
  f.dir = c.dir, f.acum = c.acum;
  std::vector<int> cortes;
  for (int i = 0; i < (int)sub.salidas.size(); i++)
    if (i != k) cortes.push_back(sub.salidas[i]);
  return delimita(*c.m, f, sub.salidas[k], std::min(c.umbral, sub.tabla[k][1] / 30), ctx, cortes);
}

// Cauces según Horton (1945): en cada unión el afluente mayor conserva el número del cauce de abajo
static std::vector<Vec> horton(const Cuenca& c) {
  const Malla& m = *c.m;
  std::vector<std::uint8_t> h(m.z.size(), 0);
  std::vector<Vec> t(c.grado + 1, Vec(2, 0));  // cauces, longitud
  if (!c.strahler[c.salida]) return {};
  const auto largo = largos(c);
  h[c.salida] = c.strahler[c.salida];
  t[h[c.salida]][0]++;
  for (int i : c.orden) {
    if (!h[i]) continue;
    int mejor = -1;
    std::vector<int> v;
    const int x = i % m.nx, y = i / m.nx;
    for (int dy = -1; dy <= 1; dy++)
      for (int dx = -1; dx <= 1; dx++) {
        if ((!dx && !dy) || x + dx < 0 || y + dy < 0 || x + dx >= m.nx || y + dy >= m.ny) continue;
        const int j = i + dy * m.nx + dx;
        if (!c.strahler[j] || c.dir[j] < 0 || baja(c, j) != i) continue;
        v.push_back(j);
        if (mejor < 0 || c.strahler[j] > c.strahler[mejor] || (c.strahler[j] == c.strahler[mejor] && c.acum[j] > c.acum[mejor])) mejor = j;
      }
    for (int j : v) {
      h[j] = j == mejor ? h[i] : c.strahler[j];
      if (j != mejor) t[h[j]][0]++;
      t[h[j]][1] += (largo[j] - largo[i]) / 1000;
    }
  }
  return t;
}
json morfologia(const Cuenca& c, const json& par, const Contexto& ctx) {
  const Malla& m = *c.m;
  const double k = m.celda * m.celda / 1e6;
  const auto& R = Registro::uno();
  Resultado r;
  auto trae = [&](const json& q, std::initializer_list<const char*> ids) {
    for (auto* id : ids)
      for (auto& v : q["valores"])
        if (v["id"] == id && v["v"].is_number()) r.da(v["id"], v["nombre"], v["unidad"], v["v"]);
  };
  std::vector<Vec> tr;
  for (auto& o : c.ordenes) tr.push_back({o[1], o[2]});
  double rect = 0;
  // Forma
  r.da("area", "Área", "km²", c.area);
  r.da("perimetro", "Perímetro, contorno suavizado", "km", c.perimetro_suave);
  r.da("perimetro_celdas", "Perímetro, borde de las celdas", "km", c.perimetro_celdas);
  json fo = R.ejecuta("hid.forma", {{"area", c.area}, {"perimetro", c.perimetro_suave}, {"largo", c.cauce_km}});
  r.da("ancho", "Ancho medio", "km", c.area / c.cauce_km);
  trae(fo, {"kc", "rc", "kf", "re", "rect_l", "rect_b"});
  r.da("kc_celdas", "Índice de compacidad con el borde de las celdas", "", .28209479177387814 * c.perimetro_celdas / std::sqrt(c.area));
  r.avisa("nota", "La compacidad, la circularidad y el rectángulo equivalente usan el contorno suavizado. Diga cuál usó al comparar con otro estudio.");
  for (auto& v : fo["valores"])
    if (v["id"] == "rect_l" && v["v"].is_number()) rect = v["v"];
  // Relieve
  const double H = c.zmax - c.zmin;
  r.da("zmin", "Altitud mínima", "m", c.zmin);
  r.da("zmed", "Altitud media", "m", c.zmed);
  r.da("zmediana", "Altitud mediana", "m", c.zmediana);
  r.da("zmax", "Altitud máxima", "m", c.zmax);
  r.da("relieve", "Desnivel total", "m", H);
  r.da("pendiente", "Pendiente media", "%", c.pendiente);
  r.da("integral", "Integral hipsométrica", "", (c.zmed - c.zmin) / H);
  r.da("rel", "Relación de relieve", "", H / 1000 / c.cauce_km);
  r.da("melton", "Índice de Melton", "", H / 1000 / std::sqrt(c.area));
  r.da("masividad", "Coeficiente de masividad", "m/km²", c.zmed / c.area);
  r.da("orografico", "Coeficiente orográfico", "m²/km²", std::pow(c.zmed - c.zmin, 2) / c.area);
  r.da("rugosidad", "Número de rugosidad", "", H / 1000 * c.dd);
  if (rect > 0) r.da("pendiente_global", "Índice de pendiente global", "m/km", (c.hipsometrica[38][1] - c.hipsometrica[2][1]) / rect);
  ctx.informa(.2);
  // Cauce y red
  r.da("cauce", "Longitud del cauce principal", "km", c.cauce_km);
  json pf = R.ejecuta("hid.cauce", {{"perfil", c.perfil}});
  trae(pf, {"simple", "compensada", "s1085", "taylor"});
  const int a = c.cauce.back(), b = c.salida;
  r.da("sinuosidad", "Sinuosidad del cauce", "", c.cauce_km * 1000 / std::hypot(m.x(a) - m.x(b), m.y(a) - m.y(b)));
  r.da("lc", "Distancia hasta frente al centroide", "km", c.lc_km);
  json red;
  if (!tr.empty()) {
    json re = red = R.ejecuta("hid.red", {{"area", c.area}, {"ordenes", tr}});
    trae(re, {"orden", "dd", "fc", "ct", "rb", "es"});
    r.da("mantenimiento", "Constante de mantenimiento", "km²/km", 1 / c.dd);
    r.da("textura", "Textura de drenaje", "1/km", [&] {
      double n = 0;
      for (auto& q : tr) n += q[0];
      return n / c.perimetro_suave;
    }());
  }
  double tc = tc_de(c, par);
  r.da("tc", "Tiempo de concentración", "h", tc);
  ctx.informa(.3);
  if (c.toca_borde)
    r.avisa("grave", "La cuenca toca el borde del terreno: falta terreno y las medidas salen menores.");
  r.avisa("nota", "La red cambia con el área mínima para dibujar un río: aquí es de " + corto(c.umbral) + " km².");
  // Tablas y gráficos
  const int nb = 20;
  Vec h(nb, 0);
  for (int i : c.orden) h[std::clamp((int)(nb * (m.z[i] - c.zmin) / H), 0, nb - 1)] += k;
  auto& T1 = r.tabla("hipsometrica", "Curva hipsométrica", {{"sobre", "Área por encima", "%"}, {"z", "Altitud", "m"}});
  T1.filas = c.hipsometrica;
  auto& T2 = r.tabla("franjas", "Área por franja de altitud",
                     {{"z", "Altitud media de la franja", "m"}, {"area", "Área", "km²"}, {"parte", "Parte de la cuenca", "%"}, {"suma", "Área por debajo", "%"}});
  double s = 0;
  for (int i = 0; i < nb; i++)
    T2.filas.push_back({c.zmin + (i + .5) * H / nb, h[i], 100 * h[i] / c.area, 100 * (s += h[i]) / c.area});
  auto& T3 = r.tabla("perfil", "Perfil del cauce",
                     {{"s", "Distancia desde la salida", "km"}, {"z", "Cota", "m"}, {"g", "Pendiente del tramo", "%"}});
  for (size_t i = 0; i < c.perfil.size(); i++) {
    size_t u = i < 8 ? 0 : i - 8, w = std::min(c.perfil.size() - 1, i + 8);
    T3.filas.push_back({c.perfil[i][0] / 1000, c.perfil[i][1],
                        100 * (c.perfil[w][1] - c.perfil[u][1]) / std::max(1.0, c.perfil[w][0] - c.perfil[u][0])});
  }
  auto pon_clases = [&](const char* id, const char* t, const char* col) {
    Producto p = producto(c, id, par);
    auto& Q = r.tabla(id, t, {{"clase", col, ""}, {"area", "Área", "km²"}, {"parte", "Parte de la cuenca", "%"}});
    Q.filas = p.tabla;
    for (auto& q : p.clases) Q.rotulos.push_back(q.first);
  };
  pon_clases("clases_pendiente", "Clases de pendiente", "Clase");
  ctx.informa(.6);
  pon_clases("orientacion", "Orientación de las laderas", "Hacia");
  auto& T5 = r.tabla("ordenes", "Cauces por orden de Strahler",
                     {{"o", "Orden", ""}, {"n", "Cauces", ""}, {"l", "Longitud total", "km"}, {"lm", "Longitud media", "km"}});
  for (auto& o : c.ordenes) T5.filas.push_back({o[0], o[1], o[2], o[1] ? o[2] / o[1] : 0});
  Producto iso = producto(c, "isocronas", {{"tc", tc}});
  auto& T6 = r.tabla("tiempo_area", "Área que aporta en cada tiempo", iso.columnas);
  T6.filas = iso.tabla;
  auto& T7 = r.tabla("horton", "Cauces por orden de Horton", {{"o", "Orden", ""}, {"n", "Cauces", ""}, {"l", "Longitud total", "km"}, {"lm", "Longitud media", "km"}});
  {
    const auto H2 = horton(c);
    for (size_t o = 1; o < H2.size(); o++) T7.filas.push_back({(double)o, H2[o][0], H2[o][1], H2[o][0] ? H2[o][1] / H2[o][0] : 0});
  }
  // Lo que piden otros métodos: índice topográfico para TOPMODEL, zonas para ModClark y subcuencas
  {
    const Producto w = producto(c, "humedad", par);
    double a = INF, b = -INF;
    std::vector<float> o;
    for (int i : c.orden)
      if (!std::isnan(w.v[i])) o.push_back(w.v[i]);
    auto q = [&](double f) {
      auto it = o.begin() + (size_t)(f * (o.size() - 1));
      std::nth_element(o.begin(), it, o.end());
      return (double)*it;
    };
    auto& T8 = r.tabla("topografico", "Índice topográfico", {{"i", "ln(a/tan β)", ""}, {"a", "Parte del área", "%"}});
    if (o.size() > 50) {
      a = q(.002), b = q(.998);
      Vec n(16, 0);
      for (float x : o) n[std::clamp((int)(16 * (x - a) / std::max(1e-9, b - a)), 0, 15)]++;
      for (int i = 0; i < 16; i++) T8.filas.push_back({a + (i + .5) * (b - a) / 16, 100 * n[i] / o.size()});
    }
    auto& T9 = r.tabla("distancias", "Área por distancia a la salida", {{"a", "Área", "km²"}, {"l", "Distancia media", "km"}});
    double L = 0;
    const auto largo = largos(c);
    for (int i : c.orden) L = std::max<double>(L, largo[i]);
    std::vector<Vec> z(20, Vec(2, 0));
    for (int i : c.orden) {
      auto& e = z[std::min(19, (int)(20 * largo[i] / std::max(1.0, L)))];
      e[0]++, e[1] += largo[i];
    }
    for (auto& e : z)
      if (e[0]) T9.filas.push_back({e[0] * k, e[1] / e[0] / 1000});
    auto& T10 = r.tabla("partes", "Subcuencas principales", {{"a", "Área", "km²"}, {"l", "Distancia por el río hasta la salida", "km"}});
    try {
      const Producto s = producto(c, "subcuencas", {{"area_minima", c.area / 9}});
      if (s.tabla.size() > 1)
        for (auto& f : s.tabla) T10.filas.push_back({f[1], f.back()});
    } catch (const Error&) {  // una cuenca sin afluentes de ese tamaño
    }
  }
  r.graficos.push_back({"Curva hipsométrica", "hipsometrica", "sobre", "lineal", {{"z", "area"}}});
  r.graficos.push_back({"Área por altitud", "franjas", "z", "lineal", {{"area", "barras"}, {"suma", "linea2"}}});
  r.graficos.push_back({"Perfil del cauce", "perfil", "s", "lineal", {{"z", "area"}, {"g", "linea2"}}});
  r.graficos.push_back({"Clases de pendiente", "clases_pendiente", "clase", "clases", {{"parte", "barras"}}});
  r.graficos.push_back({"Orientación de las laderas", "orientacion", "clase", "rosa", {{"parte", "rosa"}}});
  r.graficos.push_back({"Cauces por orden", "ordenes", "o", "clases", {{"n", "barras"}, {"l", "linea2"}}});
  r.graficos.push_back({"Área que aporta en cada tiempo", "tiempo_area", "t", "lineal", {{"area", "barras"}, {"suma", "linea2"}}});
  r.paso("Relieve", "Pendiente y orientación de Horn (1981)");
  r.paso("Red", "Orden de Strahler (1957) y de Horton (1945) sobre la red D8");
  r.paso("Tiempo–área", "Velocidad de Maidment y otros (1996), ajustada al tiempo de concentración");
  json o{{"metodo", "geo.morfologia"},
         {"nombre", "Morfología de la cuenca"},
         {"version_metodo", "1.0"},
         {"version_motor", VERSION},
         {"estado", c.toca_borde ? "no_adoptar" : "calculado"}};
  json q = resultado_json(r);
  for (auto& [w, v] : q.items()) o[w] = v;
  // Los cálculos del registro que hay detrás, para verlos paso a paso; sin sus tablas, que ya están arriba
  o["calculos"] = json::array();
  auto guarda = [&](json x) {
    x["tablas"] = json::array(), x["graficos"] = json::array();
    for (auto& [n, v] : x["entradas"].items())
      if (v.is_array() && v.size() > 12) v = std::to_string(v.size()) + " filas";
    o["calculos"].push_back(x);
  };
  guarda(fo);
  guarda(pf);
  if (!red.is_null()) guarda(red);
  try {
    guarda(R.ejecuta("hid.tc", datos_tc(c)));
  } catch (const Error&) {  // sin los datos que pide, queda solo el valor
  }
  ctx.informa(1);
  return o;
}

Interpolado interpola_estaciones(const Cuenca& c, const std::vector<Vec>& E0, const std::string& met, const json& par,
                                 const Contexto& ctx) {
  const Malla& m = *c.m;
  std::vector<Vec> E;
  for (auto& e : E0) {
    if (e.size() < 3 || std::isnan(e[0] + e[1] + e[2])) throw Error("dato", "Cada estación necesita X, Y y valor.");
    E.push_back(e);
    if (E.back().size() < 4 || std::isnan(E.back()[3])) {
      E.back().resize(4);
      int i = m.celda_en(e[0], e[1]);
      E.back()[3] = i >= 0 && !std::isnan(m.z[i]) ? m.z[i] : NaN;
    }
  }
  const int n = E.size();
  if (n < 2) throw Error("dato", "Hacen falta al menos dos estaciones.");
  if ((met == "kriging" || met == "spline") && n < 4) throw Error("dato", "Este método necesita al menos cuatro estaciones.");
  Interpolado S;
  const double pot = par.value("potencia", 2.0);
  auto idw = [pot](const std::vector<Vec>& P, double x, double y) {
    double a = 0, b = 0;
    for (auto& e : P) {
      double d = std::hypot(e[0] - x, e[1] - y);
      if (d < 1) return e[2];
      double w = std::pow(d, -pot);
      a += w * e[2];
      b += w;
    }
    return a / b;
  };
  using Fun = std::function<double(double, double, double)>;
  double dmax = 0;
  for (auto& a : E)
    for (auto& b : E) dmax = std::max(dmax, std::hypot(a[0] - b[0], a[1] - b[1]));
  if (dmax <= 0) throw Error("dato", "Las estaciones están todas en el mismo punto.");
  // Variograma esférico por mínimos cuadrados ponderados sobre los pares (Cressie, 1985)
  double pepita = 0, meseta = 1, alcance = dmax / 2;
  if (met == "kriging") {
    const int nl = std::min(8, std::max(3, n / 2));
    Vec g(nl, 0), hh(nl, 0), nn(nl, 0);
    double lim = dmax * .6;
    for (int i = 0; i < n; i++)
      for (int j = i + 1; j < n; j++) {
        double d = std::hypot(E[i][0] - E[j][0], E[i][1] - E[j][1]);
        int q = (int)(nl * d / lim);
        if (q >= nl) continue;
        g[q] += .5 * std::pow(E[i][2] - E[j][2], 2);
        hh[q] += d;
        nn[q]++;
      }
    Vec v;
    for (auto& e : E) v.push_back(e[2]);
    double var = std::pow(desviacion(v), 2);
    if (var <= 0) throw Error("dato", "Todas las estaciones tienen el mismo valor: no hay nada que interpolar.");
    auto esf = [](double h, double p, double s, double a) {
      return h >= a ? p + s : p + s * (1.5 * h / a - .5 * std::pow(h / a, 3));
    };
    auto f = [&](const Vec& x) {
      double p = std::exp(x[0]), s = std::exp(x[1]), a = std::exp(x[2]), t = 0;
      if (a > 3 * dmax) return 1e9 * a / dmax;
      for (int q = 0; q < nl; q++)
        if (nn[q]) {
          double e = esf(hh[q] / nn[q], p, s, a);
          t += nn[q] * std::pow(g[q] / nn[q] / e - 1, 2);
        }
      return t;
    };
    Vec x = simplex(f, {std::log(.1 * var), std::log(.9 * var), std::log(dmax / 2)}, {1, .5, .5});
    pepita = std::exp(x[0]);
    meseta = std::exp(x[1]);
    alcance = std::exp(x[2]);
    json exp = json::array();
    for (int q = 0; q < nl; q++)
      if (nn[q]) exp.push_back({hh[q] / nn[q] / 1000, g[q] / nn[q], esf(hh[q] / nn[q], pepita, meseta, alcance), nn[q]});
    S.detalle["variograma"] = {{"pepita", pepita}, {"meseta", pepita + meseta}, {"alcance_km", alcance / 1000}, {"pares", exp}};
  }
  auto resuelve = [](std::vector<Vec> A, Vec b) {  // Gauss con pivote
    const int k = b.size();
    for (int i = 0; i < k; i++) {
      int p = i;
      for (int j = i + 1; j < k; j++)
        if (std::fabs(A[j][i]) > std::fabs(A[p][i])) p = j;
      if (std::fabs(A[p][i]) < 1e-14) throw Error("dato", "Hay estaciones repetidas en el mismo punto.");
      std::swap(A[i], A[p]);
      std::swap(b[i], b[p]);
      for (int j = i + 1; j < k; j++) {
        double q = A[j][i] / A[i][i];
        if (!q) continue;
        for (int l = i; l < k; l++) A[j][l] -= q * A[i][l];
        b[j] -= q * b[i];
      }
    }
    for (int i = k; i-- > 0;) {
      for (int j = i + 1; j < k; j++) b[i] -= A[i][j] * b[j];
      b[i] /= A[i][i];
    }
    return b;
  };
  auto arma = [&](const std::vector<Vec>& P) -> Fun {
    const int k = P.size();
    if (met == "idw") return [=](double x, double y, double) { return idw(P, x, y); };
    if (met == "altitud") {
      Vec z, v;
      for (auto& e : P) {
        if (std::isnan(e[3])) throw Error("falta", "Falta la altitud de una estación que está fuera del terreno.");
        z.push_back(e[3]);
        v.push_back(e[2]);
      }
      if (desviacion(z) <= 0) throw Error("dato", "Todas las estaciones están a la misma altitud.");
      Recta q = recta(z, v);
      std::vector<Vec> D = P;
      for (auto& e : D) e[2] -= q.a + q.b * e[3];
      return [=](double x, double y, double h) { return q.a + q.b * h + idw(D, x, y); };
    }
    const bool kr = met == "kriging";
    const double L = dmax, p0 = pepita, s0 = meseta, a0 = alcance;
    auto nu = [=](double d) {
      if (kr) return d <= 0 ? 0.0 : d >= a0 ? p0 + s0 : p0 + s0 * (1.5 * d / a0 - .5 * std::pow(d / a0, 3));
      d /= L;
      return d <= 0 ? 0.0 : d * d * std::log(d);  // placa delgada
    };
    const int ex = kr ? 1 : 3;
    std::vector<Vec> A(k + ex, Vec(k + ex, 0));
    Vec b(k + ex, 0);
    for (int i = 0; i < k; i++) {
      for (int j = 0; j < k; j++) A[i][j] = nu(std::hypot(P[i][0] - P[j][0], P[i][1] - P[j][1]));
      A[i][k] = A[k][i] = 1;
      if (!kr) {
        A[i][k + 1] = A[k + 1][i] = (P[i][0] - P[0][0]) / L;
        A[i][k + 2] = A[k + 2][i] = (P[i][1] - P[0][1]) / L;
      }
      b[i] = P[i][2];
    }
    // En forma dual: los mismos pesos sirven para todas las celdas
    Vec w = resuelve(A, b);
    double x0 = P[0][0], y0 = P[0][1];
    return [=](double x, double y, double) {
      double t = w[k];
      for (int i = 0; i < k; i++) t += w[i] * nu(std::hypot(P[i][0] - x, P[i][1] - y));
      if (!kr) t += w[k + 1] * (x - x0) / L + w[k + 2] * (y - y0) / L;
      return t;
    };
  };
  // Error dejando una estación fuera cada vez
  const int minimo = met == "kriging" || met == "spline" ? 5 : 3;
  if (n >= minimo) {
    double e2 = 0, ea = 0;
    json fila = json::array();
    for (int i = 0; i < n; i++) {
      auto P = E;
      P.erase(P.begin() + i);
      double q = arma(P)(E[i][0], E[i][1], E[i][3]), d = q - E[i][2];
      e2 += d * d / n;
      ea += std::fabs(d) / n;
      fila.push_back({E[i][2], q});
    }
    S.detalle["error_medio"] = ea;
    S.detalle["error_cuadratico"] = std::sqrt(e2);
    S.detalle["comprobacion"] = fila;
  }
  Fun f = arma(E);
  if (met == "altitud") {
    Vec z, v;
    for (auto& e : E) z.push_back(e[3]), v.push_back(e[2]);
    Recta q = recta(z, v);
    S.detalle["gradiente"] = {{"por_100_m", 100 * q.b}, {"a", q.a}, {"r2", q.r2}, {"estaciones", n}};
  }
  Producto& p = S.mapa;
  p.id = "interpolado";
  p.nombre = "Valor interpolado";
  p.v.assign(m.z.size(), NAN);
  // Una lluvia no baja de cero al llevarla a otra altitud; una temperatura sí
  bool neg = par.value("admite_negativos", false);
  for (auto& q : E) neg |= q[2] < 0;
  std::atomic<int> hecho{0};
  en_paralelo(m.ny, [&](int y0, int y1) {
    for (int i = y0 * m.nx; i < y1 * m.nx; i++)
      if (c.dentro[i]) {
        double q = f(m.x(i), m.y(i), m.z[i]);
        p.v[i] = (float)(neg ? q : std::max(0.0, q));
      }
    hecho += y1 - y0;
  });
  double s = 0;
  for (int i : c.orden) s += p.v[i];
  S.detalle["media"] = s / c.orden.size();
  limites(p, 0, 1);
  ctx.informa(1);
  return S;
}
}  // namespace ys
