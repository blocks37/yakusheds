// YakuSheds · Pluviógrafo, curvas IDF del registro, altura-área-duración, evaporación de espejos de agua y riego.
#include "../core/apoyo.h"
#include "../data/fechas.h"
#include "../statistics/distribuciones.h"
#include "eto.h"
namespace ys {
namespace {
const std::string M = "Meteorología";
const Fuente FAO56{"Allen, R. G., Pereira, L. S., Raes, D. y Smith, M. (1998). Crop evapotranspiration. FAO Irrigation and Drainage Paper 56.", ""};
const Fuente FAO33{"Doorenbos, J. y Pruitt, W. O. (1977). Las necesidades de agua de los cultivos. Estudio FAO Riego y Drenaje 24.", ""};
const int DIAS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

// ---------- Pluviograma
Resultado pluviograma(const Datos& d, Contexto&) {
  Resultado r;
  Vec t, a;
  const bool acum = d.op("dato") == "acumulada";
  for (auto& f : filas(d, "registro", 2)) {
    if (!t.empty() && f[0] <= t.back()) throw Error("dato", "El tiempo debe crecer fila a fila.", "registro");
    if (f[1] < 0) throw Error("dato", "Hay una lluvia negativa.", "registro");
    if (acum && !a.empty() && f[1] < a.back() - 1e-9) throw Error("dato", "La lluvia acumulada baja en el minuto " + cifra(f[0]) + ". Si el pluviógrafo volvió a cero, sume lo anterior.", "registro");
    t.push_back(f[0]), a.push_back(acum ? f[1] : f[1] + (a.empty() ? 0 : a.back()));
  }
  if (!acum || a[0] > 0) {  // la primera lectura trae lluvia caída antes de ella
    const double p = acum ? a[0] : a[0];
    if (p > 0) t.insert(t.begin(), t[0] - (t[1] - t[0])), a.insert(a.begin(), 0);
  }
  auto A = [&](double x) { return interpola(x, t, a); };
  auto& I = r.tabla("registro", "Intensidad de cada tramo", {{"t", "Hasta", "min"}, {"a", "Lluvia acumulada", "mm"}, {"p", "Lluvia", "mm"}, {"i", "Intensidad", "mm/h"}});
  double im = 0;
  for (size_t i = 1; i < t.size(); i++) {
    const double p = a[i] - a[i - 1], q = 60 * p / (t[i] - t[i - 1]);
    I.filas.push_back({t[i], a[i], p, q}), im = std::max(im, q);
  }
  const double dt = d.num("dt"), T0 = t.front(), T1 = t.back();
  const int n = (int)std::ceil((T1 - T0) / dt - 1e-9);
  if (n > 20000) throw Error("dato", "El intervalo es muy pequeño para la duración del registro.", "dt");
  auto& H = r.tabla("hietograma", "Hietograma", {{"t", "Hasta", "min"}, {"p", "Lluvia", "mm"}, {"i", "Intensidad", "mm/h"}});
  for (int i = 1; i <= n; i++) {
    const double p = A(T0 + i * dt) - A(T0 + (i - 1) * dt);
    H.filas.push_back({i * dt, p, 60 * p / dt});
  }
  // Lluvia máxima por duración. La acumulada es una quebrada: el máximo empieza o acaba en uno de sus quiebres
  auto& D = r.tabla("maximas", "Lluvia máxima por duración", {{"d", "Duración", "min"}, {"p", "Lluvia", "mm"}, {"i", "Intensidad", "mm/h"}, {"t", "Empieza", "min"}});
  for (double q : llena(d, "duraciones", 1)) {
    if (q > T1 - T0 + 1e-9) {
      r.avisa("nota", "La tormenta dura menos de " + cifra(q) + " min: esa duración no se calcula.", "duraciones");
      continue;
    }
    double mx = -1, en = 0;
    for (double x : t)
      for (double s : {x, x - q})
        if (s >= T0 - 1e-9 && s + q <= T1 + 1e-9)
          if (const double p = A(s + q) - A(s); p > mx + 1e-12) mx = p, en = s;
    D.filas.push_back({q, mx, 60 * mx / q, en});
  }
  r.da("total", "Lluvia total", "mm", a.back());
  r.da("duracion", "Duración", "min", T1 - T0);
  r.da("i_media", "Intensidad media", "mm/h", 60 * a.back() / (T1 - T0));
  r.da("i_max", "Intensidad mayor del registro", "mm/h", im);
  if (!D.filas.empty()) r.da("p1", "Lluvia máxima en " + cifra(D.filas[0][0]) + " min", "mm", D.filas[0][1]);
  r.paso("Intensidad", "i = ΔP/Δt");
  r.paso("Máxima por duración", "P(d) = máx[A(t + d) − A(t)], con la lluvia pareja dentro de cada tramo");
  r.graficos.push_back({"Hietograma", "hietograma", "t", "lineal", {{"p", "barras"}}, {}, {}, "Lluvia"});
  r.graficos.push_back({"Lluvia acumulada", "registro", "t", "lineal", {{"a", "linea"}}, {}, {}, "Lluvia"});
  if (D.filas.size() > 1) r.graficos.push_back({"Intensidad máxima por duración", "maximas", "d", "log", {{"i", "linea"}}, {}, {}, "Intensidad"});
  return r;
}
// ---------- Curvas altura-área-duración
Resultado altura_area(const Datos& d, Contexto&) {
  Resultado r;
  const Vec A = llena(d, "areas", 1);
  const size_t ne = A.size();
  for (double a : A)
    if (!(a > 0)) throw Error("dato", "Las áreas deben ser mayores que cero.", "areas");
  std::map<double, Vec> P;
  for (auto& f : filas(d, "lluvias", 1)) {
    const int e = (int)std::lround(f[1]);
    if (e < 1 || e > (int)ne) throw Error("dato", "La estación " + cifra(f[1]) + " no tiene área. Hay " + std::to_string(ne) + " áreas.", "lluvias");
    auto& v = P[f[0]];
    v.resize(ne, NaN);
    if (!std::isnan(v[e - 1])) throw Error("dato", "La estación " + std::to_string(e) + " aparece dos veces en la hora " + cifra(f[0]) + ".", "lluvias");
    v[e - 1] = f[2];
  }
  std::vector<Vec> p;
  for (auto& [t, v] : P) {
    for (size_t e = 0; e < ne; e++)
      if (v.size() < ne || std::isnan(v[e])) throw Error("falta_dato", "Falta la lluvia de la estación " + std::to_string(e + 1) + " en la hora " + cifra(t) + ".", "lluvias");
    p.push_back(v);
  }
  const double dt = P.size() > 1 ? std::next(P.begin())->first - P.begin()->first : 1;
  for (auto i = P.begin(); std::next(i) != P.end(); ++i)
    if (std::fabs(std::next(i)->first - i->first - dt) > 1e-6) throw Error("dato", "Las horas deben ir a paso fijo.", "lluvias");
  const double At = suma(A);
  Vec X;  // áreas del eje: las acumuladas de mayor a menor lluvia cambian con la ventana, así que se fija una malla
  for (int i = 1; i <= 20; i++) X.push_back(At * i / 20);
  std::vector<Columna> c{{"a", "Área", "km²"}};
  std::vector<Vec> Y;
  for (double D : llena(d, "duraciones", 1)) {
    const int k = (int)std::lround(D / dt);
    if (k < 1 || std::fabs(k * dt - D) > 1e-6 || k > (int)p.size()) {
      r.avisa("nota", "La duración " + cifra(D) + " h no es múltiplo del intervalo o pasa la de la tormenta.", "duraciones");
      continue;
    }
    Vec mejor(X.size(), 0);
    for (size_t s = 0; s + k <= p.size(); s++) {
      std::vector<std::pair<double, double>> q;
      for (size_t e = 0; e < ne; e++) {
        double l = 0;
        for (int i = 0; i < k; i++) l += p[s + i][e];
        q.push_back({l, A[e]});
      }
      std::sort(q.rbegin(), q.rend());
      for (size_t i = 0; i < X.size(); i++) {  // media sobre las X km² más lluviosas
        double falta = X[i], v = 0;
        for (auto& [l, a] : q) {
          const double u = std::min(a, falta);
          v += l * u, falta -= u;
          if (falta <= 1e-12) break;
        }
        mejor[i] = std::max(mejor[i], v / X[i]);
      }
    }
    c.push_back({"d" + cifra(D), cifra(D) + " h", "mm"});
    Y.push_back(mejor);
  }
  if (Y.empty()) throw Error("dato", "Ninguna duración sirve con ese intervalo.", "duraciones");
  auto& T = r.tabla("curvas", "Lluvia media máxima por área y duración", c);
  for (size_t i = 0; i < X.size(); i++) {
    Vec f{X[i]};
    for (auto& y : Y) f.push_back(y[i]);
    T.filas.push_back(f);
  }
  r.da("maxima", "Lluvia media máxima en toda el área, " + c.back().nombre, "mm", Y.back().back());
  r.da("punto", "Lluvia máxima en el lugar más lluvioso, " + c.back().nombre, "mm", Y.back().front());
  r.da("reduccion", "Reducción del punto al área", "", Y.back().back() / Y.back().front());
  r.da("area", "Área total", "km²", At);
  r.paso("Curva", "Para cada duración y cada ventana se ordenan las áreas de mayor a menor lluvia y se promedia; queda la mayor media");
  Grafico g{"Altura, área y duración", "curvas", "a", "lineal", {}};
  for (size_t i = 1; i < c.size(); i++) g.series.push_back({c[i].id, "linea"});
  g.eje_y = "Lluvia media";
  r.graficos.push_back(g);
  return r;
}
// ---------- Leer una tabla IDF
Resultado leer_idf(const Datos& d, Contexto&) {
  Resultado r;
  std::map<double, std::map<double, double>> G;  // periodo → duración → intensidad
  for (auto& f : filas(d, "idf", 4)) {
    if (!(f[0] > 0 && f[1] > 1 && f[2] > 0)) throw Error("dato", "La tabla pide duración e intensidad mayores que cero y periodo mayor que 1.", "idf");
    G[f[1]][f[0]] = f[2];
  }
  const double D = d.num("duracion"), T = d.num("periodo");
  Vec xt, yt;
  auto red = [](double t) { return -std::log(-std::log(1 - 1 / t)); };  // variable reducida de Gumbel
  bool fuera = false;
  for (auto& [t, c] : G) {
    if (c.size() < 2) throw Error("pocos_datos", "El periodo de " + cifra(t) + " años tiene una sola duración.", "idf");
    Vec x, y;
    for (auto& [q, i] : c) x.push_back(std::log(q)), y.push_back(std::log(i));
    if (std::log(D) < x.front() - 1e-12 || std::log(D) > x.back() + 1e-12) fuera = true;
    xt.push_back(red(t)), yt.push_back(std::exp(interpola(std::log(D), x, y)));
  }
  if (fuera) throw Error("fuera_de_intervalo", "La duración queda fuera de la tabla.", "duracion");
  if (T < G.begin()->first - 1e-9 || T > G.rbegin()->first + 1e-9) throw Error("fuera_de_intervalo", "El periodo queda fuera de la tabla (" + cifra(G.begin()->first) + " a " + cifra(G.rbegin()->first) + " años).", "periodo");
  const double i = xt.size() > 1 ? interpola(red(T), xt, yt) : yt[0];
  r.da("i", "Intensidad", "mm/h", i);
  r.da("p", "Lluvia en esa duración", "mm", i * D / 60);
  auto& C = r.tabla("lectura", "Intensidad a esa duración en cada periodo", {{"t", "Periodo", "años"}, {"i", "Intensidad", "mm/h"}});
  size_t k = 0;
  for (auto& [t, c] : G) C.filas.push_back({t, yt[k++]});
  r.paso("Entre duraciones", "Recta en logaritmos de duración e intensidad");
  r.paso("Entre periodos", "Recta en la variable reducida de Gumbel, y = −ln(−ln(1 − 1/T))", "i = " + cifra(i, 4) + " mm/h");
  if (xt.size() > 1) r.graficos.push_back({"Intensidad según el periodo", "lectura", "t", "gumbel", {{"i", "linea"}}, {}, {}, "Intensidad"});
  return r;
}
// ---------- IDF desde las máximas del pluviógrafo: Koutsoyiannis, Kozonis y Manetas (1998)
Resultado idf_pluviografo(const Datos& d, Contexto&) {
  Resultado r;
  const bool lam = d.op("dato") == "lamina";
  std::map<double, Vec> G;
  for (auto& f : filas(d, "maximas", 12)) {
    if (!(f[1] > 0 && f[2] > 0)) throw Error("dato", "La duración y la lluvia deben ser mayores que cero.", "maximas");
    G[f[1]].push_back(lam ? 60 * f[2] / f[1] : f[2]);
  }
  if (G.size() < 3) throw Error("pocos_datos", "Hacen falta al menos 3 duraciones.", "maximas");
  Vec D;
  size_t N = 0;
  for (auto& [q, v] : G) {
    if (v.size() < 4) throw Error("pocos_datos", "La duración de " + cifra(q) + " min tiene menos de 4 años.", "maximas");
    D.push_back(q / 60), N += v.size();
  }
  // Kruskal-Wallis de i·(d + θ)^η: cuanto más bajo, más iguales son las muestras de todas las duraciones
  auto KW = [&](double th, double et) {
    Vec y;
    std::vector<size_t> n;
    size_t k = 0;
    for (auto& [q, v] : G) {
      const double b = std::pow(D[k++] + th, et);
      for (double i : v) y.push_back(i * b);
      n.push_back(v.size());
    }
    const Vec R = rangos(y);
    double s = 0;
    size_t a = 0;
    for (size_t m : n) {
      double z = 0;
      for (size_t i = 0; i < m; i++) z += R[a + i];
      a += m;
      s += m * std::pow(z / m - (N + 1) / 2., 2);
    }
    return 12 * s / (N * (N + 1.));
  };
  // El estadístico va a saltos, con muchas hondonadas: malla fina y dos afinados alrededor de las mejores
  struct Q { double k, th, et; };
  std::vector<Q> L;
  for (double et = .05; et <= 1.0001; et += .01)
    for (int i = 0; i <= 60; i++) {
      const double th = i ? .002 * std::pow(1.13, i) : 0;
      L.push_back({KW(th, et), th, et});
    }
  auto menor = [](const Q& a, const Q& b) { return std::tie(a.k, a.th, a.et) < std::tie(b.k, b.th, b.et); };
  for (auto [n, ft, fe] : {std::tuple{12, .012, .001}, {8, .0015, .0001}}) {
    std::partial_sort(L.begin(), L.begin() + n, L.end(), menor);
    L.resize(n);
    for (int s = 0; s < n; s++) {
      const Q c = L[s];
      for (int i = -10; i <= 10; i++)
        for (int j = -10; j <= 10; j++)
          if (const double et = c.et + j * fe, th = std::max(0.0, c.th * (1 + i * ft)); et > 0 && et <= 1) L.push_back({KW(th, et), th, et});
    }
  }
  const double kmin = std::min_element(L.begin(), L.end(), menor)->k;
  // Muchos pares empatan en el mínimo: se toma el centro de los que empatan
  double th = 0, et = 0;
  int m = 0;
  for (auto& q : L)
    if (q.k <= kmin + 1e-9) th += q.th, et += q.et, m++;
  th /= m, et /= m;
  if (KW(th, et) > kmin + 1e-9) {
    const Q q = *std::min_element(L.begin(), L.end(), menor);
    th = q.th, et = q.et;
  }
  Vec y;
  size_t k = 0;
  for (auto& [q, v] : G) {
    const double b = std::pow(D[k++] + th, et);
    for (double i : v) y.push_back(i * b);
  }
  const Distribucion& gu = distribucion("gumbel");
  const Vec p = gu.ajusta("momentos_l", y);
  const Vec T = llena(d, "periodos", 1);
  std::vector<Columna> c{{"d", "Duración", "min"}};
  for (double t : T) c.push_back({"T" + cifra(t), "T = " + cifra(t) + " años", "mm/h"});
  auto& I = r.tabla("idf", "Intensidad por duración y periodo", c);
  for (auto& [q, v] : G) {
    Vec f{q};
    for (double t : T) f.push_back(gu.cuantil(1 - 1 / t, p) / std::pow(q / 60 + th, et));
    I.filas.push_back(f);
  }
  auto& S = r.tabla("separadas", "Cada duración por su cuenta", c);
  double e = 0;
  int ne = 0;
  k = 0;
  for (auto& [q, v] : G) {
    const Vec pp = gu.ajusta("momentos_l", v);
    Vec f{q};
    for (size_t i = 0; i < T.size(); i++) {
      f.push_back(gu.cuantil(1 - 1 / T[i], pp));
      if (T[i] >= 2) e += std::pow(I.filas[k][i + 1] / f.back() - 1, 2), ne++;
    }
    k++;
    S.filas.push_back(f);
  }
  const double pv = chi2_sf(kmin, G.size() - 1);
  r.da("theta", "θ", "h", th);
  r.da("eta", "η", "", et);
  r.da("kw", "Estadístico de Kruskal-Wallis", "", kmin);
  r.da("p", "Valor p", "", pv);
  r.da("u", "Gumbel de i·(d + θ)^η: posición", "", p[0]);
  r.da("alfa", "Gumbel de i·(d + θ)^η: escala", "", p[1]);
  if (ne) r.da("diferencia", "Diferencia media con las duraciones por separado", "%", 100 * std::sqrt(e / ne));
  if (pv < .05) r.avisa("aviso", "Las duraciones no se dejan unir con una sola curva. Use cada una por separado.", "maximas");
  if (N / G.size() < 15) r.avisa("aviso", "Hay unos " + std::to_string(N / G.size()) + " años por duración. Con menos de 15, los periodos largos son muy inciertos.", "maximas");
  r.paso("Curva general", "i(d, T) = x(T)/(d + θ)^η, con d en horas", "θ = " + cifra(th, 4) + " h, η = " + cifra(et, 4));
  r.paso("Cómo se hallan θ y η", "Los que dejan iguales las muestras i·(d + θ)^η de todas las duraciones: menor estadístico de Kruskal-Wallis");
  r.paso("x(T)", "Gumbel de todas las muestras juntas, por momentos L");
  Grafico g{"Curvas IDF", "idf", "d", "loglog", {}};
  for (size_t i = 1; i < c.size(); i++) g.series.push_back({c[i].id, "linea"});
  g.eje_y = "Intensidad";
  r.graficos.push_back(g);
  return r;
}

// ---------- Evaporación de un espejo de agua
Resultado evaporacion(const Datos& d, Contexto&) {
  Resultado r;
  const std::string m = d.op("metodo");
  double E;
  if (m == "tanque") {
    E = d.num("tanque") * d.num("kp");
    r.paso("Tanque", "E = Kp·Ep", "E = " + cifra(E, 4) + " mm/día");
  } else if (m == "balance") {
    const double k = 1e4 * d.num("area") / 1000;  // m³ que son 1 mm sobre el espejo
    const double total = d.num("lluvia") + (d.num("entra") - d.num("sale") - d.num("filtra") - d.num("cambio")) / k;
    E = total / d.num("dias");
    r.paso("Balance del agua", "E = P + (Ve − Vs − Vf − ΔV)/A", "E = " + cifra(total, 4) + " mm en " + cifra(d.num("dias"), 4) + " días");
    if (E < 0) r.avisa("grave", "El balance da una evaporación negativa: falta una entrada de agua o algún volumen está mal medido.");
    r.avisa("nota", "Todos los errores de medición quedan en la evaporación. Use periodos de un mes o más.");
  } else {
    const double t = d.num("t"), es = presion_saturacion(t), ea = es * d.num("hr") / 100, u = d.num("u2");
    if (m == "dalton") {
      E = (d.num("a") + d.num("b") * u) * (es - ea);
      r.paso("Dalton", "E = (a + b·u₂)·(es − ea), con presión en kPa", "E = " + cifra(E, 4) + " mm/día");
    } else if (m == "meyer") {  // de la forma original, en pulgadas de mercurio y millas por hora a 25 pies
      const double u9 = u * 3.6 * std::pow(9. / 2, 1. / 7);  // viento a 9 m, km/h, con la ley de la séptima parte
      E = d.num("km") * (es - ea) * 7.50062 * (1 + u9 / 16);
      r.paso("Meyer", "E = Km·(es − ea)·(1 + u₉/16), con presión en mmHg y viento en km/h a 9 m", "E = " + cifra(E, 4) + " mm/día");
    } else {
      const double D = 4098 * es / std::pow(t + 237.3, 2), g = .000665 * 101.3 * std::pow((293 - .0065 * d.num("z")) / 293, 5.26), rs = d.num("rs"), ra = d.num("ra");
      const double rso = (.75 + 2e-5 * d.num("z")) * ra, rn = (1 - .08) * rs - 4.903e-9 * std::pow(t + 273.16, 4) * (.34 - .14 * std::sqrt(ea)) * (1.35 * std::min(1.0, rs / rso) - .35);
      const double Ea = 6.43 * (.5 + .54 * u) * (es - ea) / 2.45;
      if (rs > ra) throw Error("dato", "La radiación solar no puede pasar de la extraterrestre.", "rs");
      E = D / (D + g) * rn / 2.45 + g / (D + g) * Ea;
      r.da("rn", "Radiación neta del agua", "MJ/m²/día", rn);
      r.da("energia", "Parte de la energía", "mm/día", D / (D + g) * rn / 2.45);
      r.da("viento", "Parte del viento", "mm/día", g / (D + g) * Ea);
      r.paso("Penman", "E = Δ/(Δ + γ)·Rn/λ + γ/(Δ + γ)·6.43(0.5 + 0.54u₂)(es − ea)/λ, con albedo 0.08", "E = " + cifra(E, 4) + " mm/día");
    }
  }
  E = std::max(0.0, E);
  const double A = d.num("area"), n = d.num("dias");
  r.valores.insert(r.valores.begin(), {"e", "Evaporación", "mm/día", E});
  r.da("lamina", "En el periodo", "mm", E * n);
  r.da("volumen", "Volumen que se pierde", "m³", E * n * A * 10);
  r.da("caudal", "Equivale a", "L/s", E * A * 1e4 / 86400);
  if (m == "penman") r.avisa("nota", "No cuenta el calor que guarda el agua. En embalses hondos la evaporación se retrasa semanas respecto a la radiación.");
  return r;
}
// ---------- Agua útil del suelo y cada cuánto regar
Resultado agua_util(const Datos& d, Contexto&) {
  Resultado r;
  double a = 0, z = 0;
  auto& T = r.tabla("capas", "Agua por capa", {{"z", "Hasta", "cm"}, {"a", "Agua útil", "mm"}, {"s", "Acumulada", "mm"}});
  for (auto& f : filas(d, "capas", 1)) {
    if (!(f[0] > 0 && f[3] > 0)) throw Error("dato", "El espesor y la densidad deben ser mayores que cero.", "capas");
    if (f[1] <= f[2]) throw Error("dato", "La capacidad de campo debe pasar del punto de marchitez.", "capas");
    const double v = (f[1] - f[2]) / 100 * f[3] * f[0] * 10;  // gravimétrica × densidad relativa × espesor
    a += v, z += f[0];
    T.filas.push_back({z, v, a});
  }
  const double et = d.num("etc"), p0 = d.num("agotamiento"), p = std::clamp(p0 + .04 * (5 - et), .1, .8), af = p * a, ef = d.num("eficiencia") / 100;
  r.da("adt", "Agua útil total", "mm", a);
  r.da("afa", "Agua que el cultivo toma sin esfuerzo", "mm", af);
  r.da("p", "Parte agotable, corregida por la ETc", "", p);
  r.da("intervalo", "Intervalo entre riegos", "días", af / et);
  r.da("neta", "Lámina neta de cada riego", "mm", af);
  r.da("bruta", "Lámina bruta de cada riego", "mm", af / ef);
  r.da("volumen", "Volumen por hectárea y riego", "m³/ha", 10 * af / ef);
  if (p != p0 + .04 * (5 - et)) r.avisa("nota", "La parte agotable se limitó entre 0.1 y 0.8, como pide FAO-56.", "agotamiento");
  r.paso("Agua útil", "ADT = Σ (CC − PMP)/100·Da·z", "ADT = " + cifra(a, 4) + " mm");
  r.paso("Agotamiento", "p = p₀ + 0.04·(5 − ETc)", "p = " + cifra(p, 3));
  r.paso("Intervalo", "N = p·ADT/ETc", "N = " + cifra(af / et, 3) + " días");
  return r;
}
// ---------- Evapotranspiración real anual
Resultado etr_anual(const Datos& d, Contexto&) {
  Resultado r;
  const double P = d.num("lluvia"), t = d.num("temperatura"), L = 300 + 25 * t + .05 * t * t * t, tu = L <= 0 ? 0 : P * P / (L * L) < .1 ? P : P / std::sqrt(.9 + P * P / (L * L));
  const double la = 1 / (.8 + .14 * t), P1 = 1 / (8 * la), P2 = 1 / (2 * la), p = P / 1000, co = 1000 * (p < P1 ? p : p > P2 ? .2 + .035 * t : p - la * p * p);
  auto& T = r.tabla("metodos", "Por método", {{"etr", "ETR", "mm/año"}, {"q", "Escorrentía", "mm/año"}, {"c", "Coeficiente de escorrentía", ""}});
  auto pon = [&](const char* n, double e) { T.filas.push_back({e, P - e, (P - e) / P}), T.rotulos.push_back(n); };
  pon("Turc", tu);
  pon("Coutagne", co);
  r.da("turc", "ETR de Turc", "mm/año", tu);
  r.da("coutagne", "ETR de Coutagne", "mm/año", co);
  if (d.tiene("etp")) {
    const double fi = d.num("etp") / P, bu = P * std::sqrt(fi * std::tanh(1 / fi) * (1 - std::exp(-fi)));
    pon("Budyko", bu);
    r.da("budyko", "ETR de Budyko", "mm/año", bu);
    r.da("aridez", "Índice de aridez ETP/P", "", fi);
  }
  r.da("escorrentia", "Escorrentía con Turc", "mm/año", P - tu);
  if (d.tiene("area")) r.da("caudal", "Caudal medio con Turc", "m³/s", (P - tu) * d.num("area") * 1000 / 31557600);
  if (p < P1) r.avisa("aviso", "Llueve menos de " + cifra(1000 * P1, 4) + " mm: fuera del intervalo de Coutagne, que entonces iguala la ETR a la lluvia.", "lluvia");
  if (P * P / (L * L) < .1) r.avisa("aviso", "En clima tan seco Turc iguala la ETR a la lluvia: dice que no escurre nada. No lo use para el caudal de una cuenca de la costa.", "lluvia");
  r.paso("Turc", "ETR = P/√(0.9 + P²/L²);  L = 300 + 25T + 0.05T³", "L = " + cifra(L, 4) + ";  ETR = " + cifra(tu, 4) + " mm");
  r.paso("Coutagne", "ETR = P − λP²;  λ = 1/(0.8 + 0.14T), con P en metros", "λ = " + cifra(la, 4) + ";  ETR = " + cifra(co, 4) + " mm");
  return r;
}
// ---------- Demanda de riego de varios cultivos
Resultado riego(const Datos& d, Contexto&) {
  Resultado r;
  const auto C = filas(d, "clima", 12);
  if (C.size() != 12) throw Error("dato", "La tabla del clima pide los 12 meses.", "clima");
  const auto K = d.tabla("cultivos");
  const double ef = d.num("conduccion") * d.num("distribucion") * d.num("aplicacion") / 1e6, h = d.num("horas");
  const std::string m = d.op("efectiva");
  auto& T = r.tabla("meses", "Demanda de cada mes", {{"m", "Mes", ""}, {"pe", "Lluvia efectiva", "mm"}, {"a", "Área con cultivo", "ha"}, {"n", "Necesidad neta", "mm"}, {"v", "Volumen en la toma", "miles de m³"}, {"q", "Caudal en la toma", "m³/s"}, {"mr", "Módulo de riego", "L/s/ha"}});
  double tot = 0, qm = 0, area = 0;
  int km = 0;
  std::vector<double> anual(K.size(), 0);
  for (size_t i = 0; i < K.size(); i++) {
    if (std::isnan(K[i][0]) || K[i][0] < 0) throw Error("dato", "El cultivo " + std::to_string(i + 1) + " no tiene área.", "cultivos");
    for (int q = 1; q <= 12; q++)
      if (K[i][q] > 1.6 || K[i][q] < 0) throw Error("dato", "Un Kc va de 0 a 1.6.", "cultivos");
    area += K[i][0];
  }
  for (int i = 0; i < 12; i++) {
    const double et = C[i][0], P = C[i][1], pe = m == "usda" ? (P <= 250 ? P * (125 - .2 * P) / 125 : 125 + .1 * P) : m == "porcentaje" ? P * d.num("parte") / 100 : P;
    double v = 0, a = 0;
    for (size_t k = 0; k < K.size(); k++) {
      const double kc = std::isnan(K[k][i + 1]) ? 0 : K[k][i + 1];
      if (kc <= 0) continue;
      const double n = std::max(0.0, kc * et - pe);
      a += K[k][0], v += 10 * n * K[k][0], anual[k] += n;
    }
    const double b = v / ef, q = b / (DIAS[i] * h * 3600);
    T.filas.push_back({i + 1., pe, a, a > 0 ? v / a / 10 : 0, b / 1000, q, a > 0 ? 1000 * q / a : 0});
    T.rotulos.push_back(MES3[i]);
    tot += b;
    if (q > qm) qm = q, km = i;
  }
  auto& Q = r.tabla("cultivos", "Necesidad neta anual de cada cultivo", {{"a", "Área", "ha"}, {"n", "Necesidad neta", "mm/año"}, {"v", "Volumen en la toma", "miles de m³/año"}});
  for (size_t k = 0; k < K.size(); k++) Q.filas.push_back({K[k][0], anual[k], anual[k] * K[k][0] / 100 / ef}), Q.rotulos.push_back("Cultivo " + std::to_string(k + 1));
  r.da("volumen", "Volumen anual en la toma", "hm³", tot / 1e6);
  r.da("q_max", "Caudal del mes más exigente", "m³/s", qm);
  r.da("mes", "Mes más exigente", "", km + 1);
  r.da("eficiencia", "Eficiencia del sistema", "%", 100 * ef);
  r.da("area", "Área de los cultivos", "ha", area);
  r.paso("Necesidad neta", "Nn = Kc·ETo − Pe, sin bajar de cero");
  r.paso("Volumen en la toma", "V = 10·Σ(Nn·A)/(Ec·Ed·Ea)");
  if (m == "usda") r.paso("Lluvia efectiva", "Pe = P·(125 − 0.2P)/125 hasta 250 mm;  125 + 0.1P por encima");
  if (ef < .25) r.avisa("aviso", "La eficiencia es muy baja: más de las tres cuartas partes del agua se pierde.", "aplicacion");
  r.graficos.push_back({"Caudal en la toma", "meses", "m", "lineal", {{"q", "barras"}}, {}, {}, "Caudal"});
  return r;
}
// ---------- De mensual a anual, con año hidrológico
Resultado anual(const Datos& d, Contexto&) {
  Resultado r;
  const int m0 = d.op("anio") == "calendario" ? 1 : d.ent("mes_inicial");
  const bool sm = d.op("resumen") == "suma";
  std::map<int, Vec> G;
  for (auto& f : d.tabla("meses")) {
    if (std::isnan(f[0])) throw Error("dato", "Hay una fila sin año.", "meses");
    for (int m = 1; m <= 12; m++) {
      const int a = (int)f[0] + (m0 > 1 && m >= m0 ? 1 : 0);  // el año hidrológico lleva el nombre del año en que termina
      auto& v = G[a];
      v.resize(12, NaN);
      if (!std::isnan(f[m])) v[(m - m0 + 12) % 12] = f[m];
    }
  }
  auto& T = r.tabla("anual", "Serie anual", {{"a", "Año", ""}, {"v", sm ? "Total" : "Media", ""}, {"n", "Meses con dato", ""}, {"x", "Mes mayor", ""}, {"i", "Mes menor", ""}});
  Vec X;
  const int pide = d.ent("meses_minimos");
  int fuera = 0;
  for (auto& [a, v] : G) {
    const Vec s = sin_nan(v);
    if (s.empty()) continue;
    if ((int)s.size() < pide) {
      fuera++;
      continue;
    }
    double w = 0, t = 0;  // la media pesa cada mes por sus días
    for (int i = 0; i < 12; i++)
      if (const int m = (m0 - 1 + i) % 12 + 1; !std::isnan(v[i])) {
        const int n = dias_mes(m0 > 1 && m >= m0 ? a - 1 : a, m);
        w += v[i] * n, t += n;
      }
    const double y = sm ? suma(s) * (s.size() < 12 && d.op("completa") == "si" ? 12. / s.size() : 1) : w / t;
    T.filas.push_back({(double)a, y, (double)s.size(), *std::max_element(s.begin(), s.end()), *std::min_element(s.begin(), s.end())});
    X.push_back(y);
  }
  if (X.empty()) throw Error("pocos_datos", "Ningún año tiene " + std::to_string(pide) + " meses con dato.", "meses");
  if (fuera) r.avisa("nota", "Quedaron fuera " + std::to_string(fuera) + " años por falta de meses.", "meses_minimos");
  r.da("media", sm ? "Total anual medio" : "Media de los años", "", media(X));
  r.da("n", "Años que entran", "", X.size());
  if (X.size() > 1) r.da("desviacion", "Desviación", "", desviacion(X)), r.da("cv", "Coeficiente de variación", "", desviacion(X) / media(X));
  r.da("mayor", "Año mayor", "", *std::max_element(X.begin(), X.end()));
  r.da("menor", "Año menor", "", *std::min_element(X.begin(), X.end()));
  r.graficos.push_back({"Serie anual", "anual", "a", "lineal", {{"v", "barras"}}});
  return r;
}
std::vector<Columna> doce(Columna primera) {
  std::vector<Columna> c{primera};
  for (int i = 0; i < 12; i++) c.push_back({"m" + std::to_string(i + 1), MES3[i], ""});
  return c;
}
}  // namespace
void inscribe_lluvias(Registro& R) {
  R.inscribe({"met.pluviograma", "Pluviograma: hietograma y máximas por duración", M, "Intensidad", "Lee una tormenta del pluviógrafo y da sus intensidades, el hietograma y la lluvia máxima de cada duración.", "i = ΔP/Δt;  P(d) = máx[A(t + d) − A(t)]",
              {opcion("dato", "El registro trae", {{"acumulada", "Lluvia acumulada"}, {"tramo", "Lluvia de cada tramo"}}), tabla("registro", "Registro", {{"t", "Minuto", "min"}, {"p", "Lluvia", "mm"}}, {{0, 0}, {10, .8}, {20, 2.1}, {30, 5.6}, {40, 9.9}, {50, 12.4}, {65, 14.1}, {90, 15.6}, {120, 16.4}, {180, 17}}),
               numero("dt", "Intervalo del hietograma", "min", 10, .5, 1440), lista("duraciones", "Duraciones", "min", {10, 20, 30, 60, 120}, .5, 1e5).usual()},
              {"Dentro de cada tramo la lluvia cae pareja."}, {"Los tramos largos esconden los picos cortos."}, {F_CHOW, F_VILLON}}, pluviograma);
  R.inscribe({"met.altura_area", "Curvas de altura, área y duración", M, "Intensidad", "Lluvia media máxima de una tormenta según el área que se mire y la duración.", "P(A, D) = máx Σ Pᵢ·aᵢ/A",
              {lista("areas", "Área que representa cada estación", "km²", {120, 85, 150, 95}, 0, 1e7).nota("En el orden de las estaciones: 1, 2, 3… Las da Polígonos de Thiessen."),
               tabla("lluvias", "Lluvia de la tormenta", {{"t", "Hora", "h"}, {"e", "Estación", ""}, {"p", "Lluvia", "mm"}}, {{1, 1, 2}, {1, 2, 4}, {1, 3, 1}, {1, 4, 0}, {2, 1, 6}, {2, 2, 11}, {2, 3, 4}, {2, 4, 2}, {3, 1, 9}, {3, 2, 7}, {3, 3, 8}, {3, 4, 5}, {4, 1, 3}, {4, 2, 2}, {4, 3, 6}, {4, 4, 7}}),
               lista("duraciones", "Duraciones", "h", {1, 2, 4}, .01, 1000)},
              {"Cada estación representa la lluvia de su polígono."}, {"Con pocas estaciones no se ve el centro de la tormenta."}, {F_CHOW, {"WMO (2009). Manual on Estimation of Probable Maximum Precipitation. WMO-No. 1045.", ""}}}, altura_area);
  R.inscribe({"met.leer_idf", "Leer una tabla IDF", M, "Intensidad", "Intensidad para una duración y un periodo que no están en la tabla.", "ln i en recta con ln d;  i en recta con −ln(−ln(1 − 1/T))",
              {tabla("idf", "Tabla IDF", {{"d", "Duración", "min"}, {"t", "Periodo", "años"}, {"i", "Intensidad", "mm/h"}}, {{10, 2, 32}, {30, 2, 17}, {60, 2, 10.5}, {120, 2, 6.2}, {10, 10, 47}, {30, 10, 25.5}, {60, 10, 15.8}, {120, 10, 9.3}, {10, 50, 61}, {30, 50, 33}, {60, 50, 20.6}, {120, 50, 12.1}}),
               numero("duracion", "Duración", "min", 45, .5, 1e5), numero("periodo", "Periodo de retorno", "años", 25, 1.01, 1e5)},
              {"La tabla cambia suavemente entre sus valores."}, {"No extrapola: la duración y el periodo deben quedar dentro de la tabla."}, {F_CHOW}}, leer_idf);
  std::vector<Vec> ej;
  {  // doce años de máximas inventadas para el ejemplo
    const double D[] = {10, 30, 60, 120, 360}, B[] = {6.1, 10.4, 13.2, 16.1, 21.5}, F[] = {.72, 1.31, .95, .63, 1.58, 1.07, .84, 1.22, .9, .77, 1.15, 1.02};
    for (int a = 0; a < 12; a++)
      for (int k = 0; k < 5; k++) ej.push_back({2001. + a, D[k], std::round(10 * B[k] * (F[a] + .05 * ((a * 7 + k * 3) % 5 - 2))) / 10});
  }
  R.inscribe({"met.idf_pluviografo", "Curvas IDF desde el pluviógrafo", M, "Intensidad", "Ajusta una sola curva IDF a las lluvias máximas de cada año y duración.", "i = x(T)/(d + θ)^η",
              {opcion("dato", "La tabla trae", {{"lamina", "Lluvia máxima en mm"}, {"intensidad", "Intensidad máxima en mm/h"}}), tabla("maximas", "Máximas de cada año", {{"a", "Año", ""}, {"d", "Duración", "min"}, {"p", "Máxima", ""}}, ej), lista("periodos", "Periodos de retorno", "años", {2, 5, 10, 25, 50, 100}, 1.01, 10000).usual()},
              {"La lluvia máxima de todas las duraciones sigue la misma distribución, salvo una escala."}, {"Con menos de 15 o 20 años, los periodos largos son muy inciertos."},
              {{"Koutsoyiannis, D., Kozonis, D. y Manetas, A. (1998). A mathematical framework for studying rainfall intensity-duration-frequency relationships. J. Hydrol., 206, 118-135.", "10.1016/S0022-1694(98)00097-3"}}}, idf_pluviografo);
  R.inscribe({"met.evaporacion", "Evaporación de un espejo de agua", M, "Evapotranspiración", "Agua que pierde una laguna o un embalse, con Penman, Meyer, Dalton, un tanque o el balance del agua.", "E = Kp·Ep;  E = P + (Ve − Vs − Vf − ΔV)/A;  E = (a + b·u₂)(es − ea);  E = Km(es − ea)(1 + u₉/16);  Penman",
              {opcion("metodo", "Método", {{"penman", "Penman"}, {"meyer", "Meyer"}, {"dalton", "Dalton, con mis coeficientes"}, {"tanque", "Tanque"}, {"balance", "Balance del agua"}}), numero("tanque", "Evaporación del tanque", "mm/día", 6.2, 0, 40).si("metodo=tanque"), numero("kp", "Coeficiente del tanque", "", .7, .3, 1.1).usual().si("metodo=tanque"), numero("t", "Temperatura media", "°C", 12, -15, 45).si("metodo=penman|meyer|dalton"),
               numero("hr", "Humedad relativa", "%", 65, 1, 100).si("metodo=penman|meyer|dalton"), numero("u2", "Viento a 2 m", "m/s", 2.4, 0, 40).si("metodo=penman|meyer|dalton"),
               numero("a", "Coeficiente a", "mm/día/kPa", 3.2, 0, 50).si("metodo=dalton"), numero("b", "Coeficiente b", "mm/día/kPa por m/s", 1.7, 0, 50).si("metodo=dalton"),
               numero("lluvia", "Lluvia en el periodo", "mm", 42, 0, 20000).si("metodo=balance"), numero("entra", "Agua que entra", "m³", 310000, 0, 1e12).si("metodo=balance"), numero("sale", "Agua que sale", "m³", 260000, 0, 1e12).si("metodo=balance"), numero("filtra", "Agua que se filtra", "m³", 9000, 0, 1e12).si("metodo=balance"), numero("cambio", "Cambio del volumen guardado", "m³", -5000, -1e12, 1e12).si("metodo=balance").nota("Negativo si el nivel bajó."),
               numero("km", "Km de Meyer", "", .36, .1, 1).usual().si("metodo=meyer").nota("0.36 en lagos hondos; 0.50 en lagunas poco profundas."),
               numero("rs", "Radiación solar", "MJ/m²/día", 20, .1, 45).si("metodo=penman"), numero("ra", "Radiación extraterrestre", "MJ/m²/día", 36, 1, 45).si("metodo=penman"), numero("z", "Altitud", "m", 3900, -400, 6500).si("metodo=penman"), numero("area", "Área del espejo", "ha", 45, .0001, 1e7), numero("dias", "Días", "", 30, .01, 366).usual()},
              {"El agua está a la temperatura del aire."}, {"No cuenta el calor que guarda el agua."}, {{"Penman, H. L. (1948). Natural evaporation from open water, bare soil and grass. Proc. R. Soc. A, 193, 120-145.", "10.1098/rspa.1948.0037"}, {"Shuttleworth, W. J. (1993). Evaporation. En Maidment, D. R. (ed.), Handbook of Hydrology. McGraw-Hill.", ""}, F_VILLON}}, evaporacion);
  R.inscribe({"met.agua_util", "Agua útil del suelo y turno de riego", M, "Riego", "Cuánta agua guarda el suelo para el cultivo y cada cuántos días hay que regar.", "ADT = Σ(CC − PMP)·Da·z;  N = p·ADT/ETc",
              {tabla("capas", "Capas hasta la raíz", {{"z", "Espesor", "cm"}, {"cc", "Capacidad de campo", "% en peso"}, {"pmp", "Punto de marchitez", "% en peso"}, {"da", "Densidad aparente", "g/cm³"}}, {{20, 24, 11, 1.35}, {20, 23, 11.5, 1.4}, {20, 21, 11, 1.45}}), numero("agotamiento", "Parte agotable p₀", "", .5, .1, .8).nota("Tabla 22 de FAO-56: papa 0.35, maíz 0.55, alfalfa 0.55."),
               numero("etc", "ETc del cultivo", "mm/día", 4.6, .1, 20), numero("eficiencia", "Eficiencia de aplicación", "%", 55, 5, 100)},
              {"La raíz explora todas las capas por igual."}, {"Si el análisis da la humedad en volumen, ponga densidad 1."}, {FAO56}}, agua_util);
  R.inscribe({"met.etr_anual", "Evapotranspiración real anual", M, "Evapotranspiración", "ETR y escorrentía de un año medio desde la lluvia y la temperatura: Turc, Coutagne y Budyko.", "ETR = P/√(0.9 + P²/L²);  ETR = P − λP²",
              {numero("lluvia", "Lluvia media anual", "mm", 720, .1, 20000), numero("temperatura", "Temperatura media anual", "°C", 9.5, -5, 35), numero("etp", "ETP anual", "mm", 1150, 1, 5000).puede_faltar(), numero("area", "Área de la cuenca", "km²", 210, .001, 1e7).puede_faltar()},
              {"En un año medio el agua guardada no cambia."}, {"Son promedios de muchas cuencas: el error suele ser del 10 al 20 %."}, {{"Turc, L. (1954). Le bilan d'eau des sols. Annales Agronomiques, 5, 491-595.", ""}, {"Budyko, M. I. (1974). Climate and Life. Academic Press.", ""}, F_VILLON}}, etr_anual);
  std::vector<Vec> cu{{120, 0, 0, .5, .8, 1.15, 1.1, .75, 0, 0, 0, 0, 0}, {80, 1.15, .9, .6, 0, 0, 0, 0, 0, .5, .75, 1, 1.15}, {60, .95, .95, .95, .95, .95, .95, .95, .95, .95, .95, .95, .95}};
  std::vector<Vec> cl;
  const double E0[] = {128, 110, 116, 104, 99, 90, 96, 110, 118, 129, 130, 131}, P0[] = {98, 112, 105, 38, 9, 3, 2, 6, 18, 33, 37, 72};
  for (int i = 0; i < 12; i++) cl.push_back({E0[i], P0[i]});
  auto cc = doce({"a", "Área", "ha"});
  R.inscribe({"met.riego", "Demanda de riego de varios cultivos", M, "Riego", "Caudal y volumen que hay que tomar cada mes para regar varios cultivos.", "V = 10·Σ[(Kc·ETo − Pe)·A]/(Ec·Ed·Ea)",
              {tabla("clima", "Clima de enero a diciembre", {{"e", "ETo", "mm/mes"}, {"p", "Lluvia", "mm/mes"}}, cl), opcion("efectiva", "Lluvia efectiva", {{"usda", "USDA"}, {"porcentaje", "Una parte fija"}, {"dada", "La tabla ya trae la efectiva"}}), numero("parte", "Parte que aprovecha el cultivo", "%", 75, 0, 100).si("efectiva=porcentaje"),
               tabla("cultivos", "Cultivos: área y Kc de cada mes", cc, cu).nota("Deje vacío o en cero el mes sin cultivo."), numero("conduccion", "Eficiencia de conducción", "%", 80, 5, 100), numero("distribucion", "Eficiencia de distribución", "%", 85, 5, 100), numero("aplicacion", "Eficiencia de aplicación", "%", 50, 5, 100), numero("horas", "Horas de riego al día", "h", 24, 1, 24).usual()},
              {"Todo el cultivo está en la misma etapa."}, {"No cuenta el lavado de sales ni el riego de remojo."}, {FAO56, FAO33}}, riego);
  std::vector<Vec> me{{2001, 148, 121, 180, 62, 14, 3, 5, 8, 22, 31, 64, 77}, {2002, 66, 133, 149, 71, 18, 6, 12, 4, 29, 48, 71, 95}, {2003, 82, 117, 126, 44, 9, 1, 2, 7, 15, 20, 36, 102}, {2004, 41, 140, 88, 39, 12, 4, 9, 10, 26, 44, 59, 118}, {2005, 74, 69, 111, 28, 5, 0, 3, 6, 17, 24, 31, 86}};
  R.inscribe({"met.anual", "De mensual a anual", M, "Lluvia", "Suma o promedia una serie mensual por año calendario o hidrológico.", "Xₐ = Σ xₘ  o  Σ xₘ·díasₘ/Σ díasₘ",
              {tabla("meses", "Serie mensual", doce({"a", "Año", ""}), me), opcion("resumen", "Cada año es", {{"suma", "La suma, para lluvia"}, {"media", "La media, para caudal o temperatura"}}), opcion("anio", "Año", {{"hidrologico", "Hidrológico"}, {"calendario", "Calendario"}}), entero("mes_inicial", "Mes en que empieza el año hidrológico", "", 9, 1, 12).usual().si("anio=hidrologico").nota("En el Perú, setiembre."),
               entero("meses_minimos", "Meses con dato que se exigen", "", 12, 1, 12).usual(), opcion("completa", "A los años con huecos", {{"no", "Dejarlos como están"}, {"si", "Subir la suma en proporción"}}).usual().si("resumen=suma")},
              {"El año hidrológico lleva el número del año en que termina."}, {"Completar en proporción falla si el mes que falta es de lluvias."}, {F_WMO}}, anual);
}
}  // namespace ys
