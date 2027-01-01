// YakuSheds · Hidrología superficial: métodos inscritos.
#include "../core/registro.h"
#include "../meteorology/tormenta.h"
#include "hidro.h"
namespace ys {
static const Fuente CHOW{"Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.", ""};
static const Fuente NEH{"NRCS. National Engineering Handbook, Part 630 Hydrology. USDA.", ""};
static const Fuente TEMEZ{
    "Témez, J. R. (1991). Extended and improved rational method. Version of the Highways Administration of Spain. "
    "Proc. XXIV IAHR Congress, Madrid, A, 33-40.",
    ""};
static const double KM2_MM = 1 / 3.6;  // 1 mm/h sobre 1 km² en m³/s
static bool nan_en(const Vec& f) {
  for (double v : f)
    if (std::isnan(v)) return true;
  return false;
}
static std::vector<Vec> completa(const Datos& d, const std::string& k, size_t minimo) {
  auto t = d.tabla(k);
  for (size_t i = 0; i < t.size(); i++)
    if (nan_en(t[i])) throw Error("falta_dato", "La fila " + std::to_string(i + 1) + " tiene una celda vacía.", k);
  if (t.size() < minimo) throw Error("pocos_datos", "Hacen falta al menos " + std::to_string(minimo) + " filas.", k);
  return t;
}

// ---------- Forma y relieve de la cuenca
static Resultado forma(const Datos& d, Contexto&) {
  Resultado r;
  double A = d.num("area"), P = d.num("perimetro"), L = d.num("largo"), k = P / (2 * std::sqrt(PI * A));
  if (k < 1)
    throw Error("dato", "El perímetro es menor que el de un círculo de la misma área. Revise los datos.", "perimetro");
  r.da("kc", "Índice de compacidad", "", k);
  r.da("rc", "Circularidad", "", 4 * PI * A / (P * P));
  r.da("kf", "Factor de forma", "", A / (L * L));
  r.da("re", "Elongación", "", 2 * std::sqrt(A / PI) / L);
  auto c = [](double v) { return cifra(v, 4); };
  r.paso("Índice de compacidad", "Kc = P/(2·√(π·A))", "Kc = " + c(P) + "/(2·√(π·" + c(A) + ")) = " + c(k));
  r.paso("Circularidad", "Rc = 4·π·A/P^2", "Rc = 4·π·" + c(A) + "/" + c(P) + "^2 = " + c(4 * PI * A / (P * P)));
  r.paso("Factor de forma", "Kf = A/L^2", "Kf = " + c(A) + "/" + c(L) + "^2 = " + c(A / (L * L)));
  r.paso("Elongación", "Re = 2·√(A/π)/L", "Re = 2·√(" + c(A) + "/π)/" + c(L) + " = " + c(2 * std::sqrt(A / PI) / L));
  double q = P * P / 16 - A;
  if (q >= 0) {
    r.paso("Rectángulo equivalente", "Lr, B = P/4 ± √(P^2/16 − A)", "Lr = " + c(P / 4 + std::sqrt(q)) + " km;  B = " + c(P / 4 - std::sqrt(q)) + " km");
    r.da("rect_l", "Rectángulo equivalente, lado mayor", "km", P / 4 + std::sqrt(q));
    r.da("rect_b", "Rectángulo equivalente, lado menor", "km", P / 4 - std::sqrt(q));
  } else
    r.avisa("nota", "La cuenca es tan redonda que no tiene rectángulo equivalente.");
  r.avisa("nota", "El perímetro depende del tamaño de celda del terreno: compare solo cuencas medidas igual.");
  return r;
}
static Resultado hipsometria(const Datos& d, Contexto&) {
  Resultado r;
  auto b = completa(d, "franjas", 3);
  double A = 0, m = 0;
  Vec z{b[0][0]}, a{0};
  for (auto& f : b) {
    if (std::fabs(f[0] - z.back()) > 1e-6 || f[1] <= f[0])
      throw Error("dato", "Las franjas deben ir seguidas y de abajo hacia arriba.", "franjas");
    A += f[2];
    m += (f[0] + f[1]) / 2 * f[2];
    z.push_back(f[1]);
    a.push_back(A);
  }
  m /= A;
  r.da("media", "Altitud media", "m", m);
  r.da("mediana", "Altitud mediana", "m", interpola(A / 2, a, z));
  r.da("integral", "Integral hipsométrica", "", (m - z[0]) / (z.back() - z[0]));
  r.da("area", "Área", "km²", A);
  r.paso("Altitud media", "z_m = Σ(zᵢ·Aᵢ)/ΣAᵢ", "z_m = " + cifra(m) + " m, con " + std::to_string(b.size()) + " franjas");
  r.paso("Integral hipsométrica", "HI = (z_m − z_mín)/(z_máx − z_mín)", "HI = (" + cifra(m) + " − " + cifra(z[0]) + ")/(" + cifra(z.back()) + " − " + cifra(z[0]) + ") = " + cifra((m - z[0]) / (z.back() - z[0]), 4));
  auto& T = r.tabla("curva", "Curva hipsométrica", {{"sobre", "Área por encima", "%"}, {"z", "Altitud", "m"}});
  for (size_t i = z.size(); i-- > 0;) T.filas.push_back({100 * (1 - a[i] / A), z[i]});
  r.graficos.push_back({"Curva hipsométrica", "curva", "sobre", "lineal", {{"z", "linea"}}});
  return r;
}
static Resultado cauce(const Datos& d, Contexto&) {
  Resultado r;
  auto p = completa(d, "perfil", 3);
  Vec s, z;
  for (auto& f : p) {
    if (!s.empty() && f[0] <= s.back()) throw Error("dato", "Las distancias deben crecer desde la salida.", "perfil");
    s.push_back(f[0]);
    z.push_back(f[1]);
  }
  double L = s.back() - s[0], q = 0;
  bool plano = false;
  for (size_t i = 1; i < s.size(); i++) {
    double g = (z[i] - z[i - 1]) / (s[i] - s[i - 1]);
    if (g <= 0)
      plano = true;
    else
      q += (s[i] - s[i - 1]) / std::sqrt(g);
  }
  Vec dz;
  for (double v : z) dz.push_back(v - z[0]);
  r.da("longitud", "Longitud", "km", L / 1000);
  r.da("desnivel", "Desnivel", "m", z.back() - z[0]);
  r.da("simple", "Pendiente entre extremos", "%", 100 * (z.back() - z[0]) / L);
  r.da("compensada", "Pendiente de áreas iguales", "%", 200 * trapecio(dz, s) / (L * L));
  r.da("s1085", "Pendiente entre 10 y 85 %", "%",
       100 * (interpola(s[0] + .85 * L, s, z) - interpola(s[0] + .1 * L, s, z)) / (.75 * L));
  {
    const double z1 = interpola(s[0] + .1 * L, s, z), z2 = interpola(s[0] + .85 * L, s, z);
    r.paso("Pendiente entre extremos", "S = (z_2 − z_1)/L", "S = (" + cifra(z.back()) + " − " + cifra(z[0]) + ")/" + cifra(L) + " = " + cifra(100 * (z.back() - z[0]) / L, 4) + " %");
    r.paso("Pendiente entre 10 y 85 %", "S = (z_85 − z_10)/(0.75·L)", "S = (" + cifra(z2) + " − " + cifra(z1) + ")/(0.75·" + cifra(L) + ") = " + cifra(100 * (z2 - z1) / (.75 * L), 4) + " %");
    r.paso("Pendiente de áreas iguales", "S = 2·A_p/L^2", "A_p, área bajo el perfil = " + cifra(trapecio(dz, s), 5) + " m²;  S = " + cifra(200 * trapecio(dz, s) / (L * L), 4) + " %");
    if (!plano) r.paso("Taylor y Schwarz", "S = (L/Σ(lᵢ/√Sᵢ))^2", "S = (" + cifra(L) + "/" + cifra(q) + ")^2 = " + cifra(100 * std::pow(L / q, 2), 4) + " %");
  }
  if (plano)
    r.avisa("aviso", "Hay tramos planos o que suben hacia la salida: la pendiente de Taylor y Schwarz no se calcula.");
  else
    r.da("taylor", "Pendiente de Taylor y Schwarz", "%", 100 * std::pow(L / q, 2));
  auto& T = r.tabla("perfil", "Perfil", {{"s", "Distancia", "m"}, {"z", "Cota", "m"}});
  for (size_t i = 0; i < s.size(); i++) T.filas.push_back({s[i], z[i]});
  r.graficos.push_back({"Perfil del cauce", "perfil", "s", "lineal", {{"z", "linea"}}});
  return r;
}
static Resultado red(const Datos& d, Contexto&) {
  Resultado r;
  auto t = completa(d, "ordenes", 1);
  double A = d.num("area"), N = 0, L = 0, R = 0;
  for (size_t i = 0; i < t.size(); i++) {
    N += t[i][0];
    L += t[i][1];
    if (i + 1 < t.size()) {
      if (t[i + 1][0] < 1) throw Error("dato", "Cada orden necesita al menos un cauce.", "ordenes");
      R += t[i][0] / t[i + 1][0] / (t.size() - 1);
    }
  }
  r.da("dd", "Densidad de drenaje", "km/km²", L / A);
  r.da("fc", "Frecuencia de cauces", "1/km²", N / A);
  r.da("ct", "Coeficiente de torrencialidad", "1/km²", t[0][0] / A);
  if (t.size() > 1) r.da("rb", "Razón de bifurcación media", "", R);
  r.da("orden", "Orden de la cuenca", "", t.size());
  r.da("es", "Extensión media del escurrimiento", "m", 1000 * A / (4 * L));
  r.paso("Densidad de drenaje", "Dd = ΣL/A", "Dd = " + cifra(L) + "/" + cifra(A) + " = " + cifra(L / A, 4) + " km/km²");
  r.paso("Frecuencia de cauces", "F = ΣN/A", "F = " + cifra(N) + "/" + cifra(A) + " = " + cifra(N / A, 4) + " por km²");
  if (t.size() > 1) r.paso("Razón de bifurcación", "Rb = N_u/N_(u+1), media de todos los órdenes", "Rb = " + cifra(R, 4));
  r.paso("Extensión media del escurrimiento", "Es = A/(4·ΣL)", "Es = " + cifra(1000 * A / (4 * L), 4) + " m");
  r.avisa("nota", "Estos valores cambian con la escala del plano o el umbral de la red: indíquelo siempre.");
  return r;
}

// ---------- Tiempo de concentración
static Resultado tiempo_concentracion(const Datos& d, Contexto&) {
  Resultado r;
  double A = d.num("area"), L = d.num("longitud"), H = d.num("desnivel"), S = H / (1000 * L), ft = 3.280839895,
         mi = 1.609344;
  std::vector<Tc> v;
  v.push_back({"kirpich", "Kirpich (1940)", 0.0078 * std::pow(L * 1000 * ft, .77) * std::pow(S, -.385) / 60,
               A <= .45 && S >= .03 && S <= .1, "A hasta 0.45 km², pendiente de 3 a 10 %"});
  v.push_back({"california", "California (1955)", std::pow(11.9 * std::pow(L / mi, 3) / (H * ft), .385), A <= 25,
               "cuencas pequeñas de montaña"});
  v.push_back(
      {"temez", "Témez (1978)", .3 * std::pow(L / std::pow(S, .25), .76), A >= 1 && A <= 3000, "A de 1 a 3000 km²"});
  v.push_back({"bransby", "Bransby-Williams (1922)", 14.6 * L * std::pow(A, -.1) * std::pow(S, -.2) / 60, A <= 130,
               "rurales, A hasta 130 km². Referencial"});
  if (d.tiene("altura_media"))
    v.push_back({"giandotti", "Giandotti (1934)",
                 (4 * std::sqrt(A) + 1.5 * L) / (.8 * std::sqrt(d.num("altura_media"))), A >= 170 && A <= 70000,
                 "A de 170 a 70 000 km²"});
  if (d.tiene("pendiente_cuenca") && d.tiene("nc"))
    v.push_back({"scs", "Retardo del SCS (1972)",
                 std::pow(L * 1000 * ft, .8) * std::pow(1000 / d.num("nc") - 9, .7) /
                     (1900 * std::sqrt(d.num("pendiente_cuenca"))) / .6,
                 A <= 50, "rurales, A hasta 50 km²"});
  if (d.tiene("c_faa"))
    v.push_back({"faa", "FAA (1970)", 1.8 * (1.1 - d.num("c_faa")) * std::sqrt(L * 1000 * ft) / std::cbrt(100 * S) / 60,
                 A <= .5, "urbanas y aeropuertos, A hasta 0.5 km²"});
  v.push_back({"pasini", "Pasini (1914)", .108 * std::cbrt(A * L) / std::sqrt(S), A >= 40, "rurales, A desde 40 km². Referencial"});
  v.push_back({"ventura", "Ventura (1905)", .1272 * std::sqrt(A / S), A >= 10, "rurales, A desde 10 km². Referencial"});
  v.push_back(
      {"pilgrim", "Pilgrim y McDermott (1982)", .76 * std::pow(A, .38), A >= .1 && A <= 250, "A de 0.1 a 250 km². Referencial"});
  {
    auto c = [](double x) { return cifra(x, 4); };
    const std::string cS = c(S), cL = c(L), cA = c(A);
    r.paso("Pendiente del cauce", "S = H/(1000·L)", "S = " + c(H) + "/(1000·" + cL + ") = " + cS);
    for (auto& x : v) {
      const std::string n = x.nombre, t = c(x.h) + " h";
      if (x.id == "kirpich") r.paso(n, "tc = 0.0078·L^0.77·S^(−0.385), L en pies, tc en minutos", "tc = 0.0078·" + c(L * 1000 * ft) + "^0.77·" + cS + "^(−0.385) = " + c(60 * x.h) + " min = " + t);
      if (x.id == "california") r.paso(n, "tc = (11.9·L^3/H)^0.385, L en millas, H en pies", "tc = (11.9·" + c(L / mi) + "^3/" + c(H * ft) + ")^0.385 = " + t);
      if (x.id == "temez") r.paso(n, "tc = 0.3·(L/S^0.25)^0.76", "tc = 0.3·(" + cL + "/" + cS + "^0.25)^0.76 = " + t);
      if (x.id == "bransby") r.paso(n, "tc = 14.6·L/(A^0.1·S^0.2), en minutos", "tc = 14.6·" + cL + "/(" + cA + "^0.1·" + cS + "^0.2) = " + c(60 * x.h) + " min = " + t);
      if (x.id == "giandotti") r.paso(n, "tc = (4·√A + 1.5·L)/(0.8·√Hm)", "tc = (4·√" + cA + " + 1.5·" + cL + ")/(0.8·√" + c(d.num("altura_media")) + ") = " + t);
      if (x.id == "scs") r.paso(n, "tc = L^0.8·(1000/NC − 9)^0.7/(0.6·1900·√Y), L en pies, Y en %", "tc = " + c(L * 1000 * ft) + "^0.8·(1000/" + c(d.num("nc")) + " − 9)^0.7/(0.6·1900·√" + c(d.num("pendiente_cuenca")) + ") = " + t);
      if (x.id == "faa") r.paso(n, "tc = 1.8·(1.1 − C)·√L/(100·S)^(1/3), L en pies, tc en minutos", "tc = 1.8·(1.1 − " + c(d.num("c_faa")) + ")·√" + c(L * 1000 * ft) + "/(" + c(100 * S) + ")^(1/3) = " + c(60 * x.h) + " min = " + t);
      if (x.id == "pasini") r.paso(n, "tc = 0.108·(A·L)^(1/3)/√S", "tc = 0.108·(" + cA + "·" + cL + ")^(1/3)/√" + cS + " = " + t);
      if (x.id == "ventura") r.paso(n, "tc = 0.1272·√(A/S)", "tc = 0.1272·√(" + cA + "/" + cS + ") = " + t);
      if (x.id == "pilgrim") r.paso(n, "tc = 0.76·A^0.38", "tc = 0.76·" + cA + "^0.38 = " + t);
    }
  }
  auto& T =
      r.tabla("metodos", "Comparación",
              {{"h", "Tiempo", "h"}, {"min", "Tiempo", "min"}, {"vale", "Dentro de su intervalo (1 sí, 0 no)", ""}});
  Vec todos, val;
  for (auto& x : v) {
    T.filas.push_back({x.h, 60 * x.h, x.vale ? 1.0 : 0.0});
    T.rotulos.push_back(x.nombre + ": " + x.intervalo);
    todos.push_back(x.h);
    if (x.vale) val.push_back(x.h);
    r.da(x.id, x.nombre, "h", x.h);
  }
  auto& G = r.tabla("comparacion", "Tiempo de cada fórmula", {{"i", "Fórmula", ""}, {"h", "Tiempo", "h"}});
  for (size_t i = 0; i < v.size(); i++) {
    G.filas.push_back({(double)i, v[i].h});
    G.rotulos.push_back(v[i].nombre.substr(0, v[i].nombre.find(" (")) + (v[i].vale ? "" : " *"));
  }
  r.graficos.push_back({"Tiempo de concentración. Con *, fuera de su intervalo", "comparacion", "i", "clases", {{"h", "barras"}}});
  r.da("mediana", "Mediana de todas", "h", cuantil(todos, .5));
  r.principal = val.empty() ? "mediana" : "mediana_validas";
  if (!val.empty()) r.da("mediana_validas", "Mediana de las que valen para esta cuenca", "h", cuantil(val, .5));
  double q = *std::max_element(todos.begin(), todos.end()) / *std::min_element(todos.begin(), todos.end());
  r.da("razon", "Mayor entre menor", "", q);
  r.avisa(q > 2 ? "aviso" : "nota",
          "La fórmula más lenta da " + cifra(q, 3) + " veces la más rápida. Elija una con su razón o use una medida.");
  if (val.empty()) r.avisa("grave", "Ninguna fórmula vale para esta cuenca según su intervalo de origen.");
  return r;
}

// ---------- Pérdidas
double retencion_nc(double nc) { return 25400 / nc - 254; }
double lamina_nc(double P, double nc, double l) {
  double S = retencion_nc(nc), Ia = l * S;
  return P <= Ia ? 0 : (P - Ia) * (P - Ia) / (P - Ia + S);
}
double nc_humedad(double nc, const std::string& c) {
  return c == "seca" ? 4.2 * nc / (10 - .058 * nc) : c == "humeda" ? 23 * nc / (10 + .13 * nc) : nc;
}
static Resultado numero_curva(const Datos& d, Contexto&) {
  Resultado r;
  double P = d.num("lluvia"), l = d.num("lambda"), A = 0, Q = 0, N = 0;
  std::string h = d.op("humedad");
  auto z = d.op("cubierta") == "zonas" ? completa(d, "zonas", 1) : std::vector<Vec>{{1, d.num("nc")}};
  for (auto& f : z) {
    if (f[0] <= 0 || f[1] < 30 || f[1] > 100)
      throw Error("fuera_de_intervalo", "Cada zona necesita un área mayor que cero y un número de curva de 30 a 100.",
                  "zonas");
    double c = nc_humedad(f[1], h);
    A += f[0];
    N += f[0] * c;
    Q += f[0] * lamina_nc(P, c, l);
  }
  N /= A;
  Q /= A;
  r.da("q", "Escorrentía", "mm", Q);
  r.da("nc", "Número de curva usado", "", N);
  r.da("s", "Retención máxima S", "mm", retencion_nc(N));
  r.da("ia", "Pérdida inicial", "mm", l * retencion_nc(N));
  r.da("coeficiente", "Coeficiente de escorrentía", "", Q / P);
  if (z.size() > 1) {
    r.da("q_nc_medio", "Escorrentía con el número de curva medio", "mm", lamina_nc(P, N, l));
    r.avisa("nota",
            "Se calcula cada zona por separado y se promedia la escorrentía. Con el número de curva medio saldría otro "
            "valor.");
  }
  if (Q == 0) r.avisa("aviso", "La lluvia no pasa de la pérdida inicial: no escurre nada.");
  if (std::fabs(l - .2) > 1e-9) r.avisa("aviso", "Los números de curva de las tablas valen para λ = 0.20.", "lambda");
  r.paso("Retención", "S = 25400/NC − 254", "S = " + cifra(retencion_nc(N)) + " mm");
  r.paso("Escorrentía", "Q = (P − λS)² / (P − λS + S)", "Q = " + cifra(Q) + " mm");
  return r;
}
static Resultado intervalos(const Vec& P, const Vec& F, double dt) {
  Resultado r;
  double a = 0, b = 0;
  auto& T = r.tabla("intervalos", "Infiltración por intervalo",
                    {{"t", "Tiempo", "h"}, {"p", "Lluvia", "mm"}, {"f", "Se infiltra", "mm"}, {"pe", "Escurre", "mm"}});
  for (size_t i = 0; i < P.size(); i++) {
    T.filas.push_back({(i + 1) * dt, P[i], F[i], P[i] - F[i]});
    a += P[i];
    b += F[i];
  }
  r.da("lluvia", "Lluvia total", "mm", a);
  r.da("infiltra", "Se infiltra", "mm", b);
  r.da("escurre", "Escurre", "mm", a - b);
  r.graficos.push_back({"Lluvia e infiltración", "intervalos", "t", "lineal", {{"p", "barras"}, {"f", "linea"}}});
  return r;
}
static Vec lluvias(const Datos& d) {
  Vec p = d.lista("lluvias");
  if (nan_en(p)) throw Error("falta_dato", "Hay un intervalo sin lluvia. Ponga 0 si no llovió.", "lluvias");
  return p;
}
static Resultado horton(const Datos& d, Contexto&) {
  double f0 = d.num("f0"), fc = d.num("fc"), k = d.num("k"), dt = d.num("dt") / 60, tp = 0;
  if (f0 <= fc) throw Error("dato", "La capacidad inicial debe ser mayor que la final.", "f0");
  Vec P = lluvias(d), F;
  auto C = [&](double t) { return fc * t + (f0 - fc) / k * (1 - std::exp(-k * t)); };
  for (double p : P) {
    double i = p / dt, a = C(tp), q = dt;
    if (i > fc && i < f0) {
      double ti = -std::log((i - fc) / (f0 - fc)) / k;
      if (ti > tp) {
        double t = (C(ti) - a) / i;
        if (t >= dt)
          q = 0;
        else {
          tp = ti;
          q = dt - t;
        }
      }
    } else if (i <= fc)
      q = 0;
    if (q > 0) {
      tp += q;
      F.push_back(C(tp) - a);
    } else {
      double b = a + p;
      F.push_back(p);
      double hi = std::max(1.0, tp + 1);
      while (C(hi) < b) hi *= 2;
      if (p > 0) tp = raiz([&](double t) { return C(t) - b; }, tp, hi, 1e-14);
    }
  }
  Resultado r = intervalos(P, F, dt);
  r.da("f_final", "Capacidad al final", "mm/h", fc + (f0 - fc) * std::exp(-k * tp));
  r.paso("Capacidad", "f = fc + (f₀ − fc)·e^(−k·tp), con tp = tiempo equivalente al agua ya infiltrada");
  return r;
}
static Resultado green_ampt(const Datos& d, Contexto&) {
  double K = d.num("K"), B = d.num("psi") * d.num("dtheta"), dt = d.num("dt") / 60, F = 0;
  Vec P = lluvias(d), I;
  for (double p : P) {
    double i = p / dt, a = F, t = 0;
    if (i <= K)
      F += p;
    else {
      double Fp = K * B / (i - K);
      bool ok = false;
      if (F < Fp) {
        double tp = (Fp - F) / i;
        if (tp >= dt) {
          F += p;
          ok = true;
        } else {
          F = Fp;
          t = tp;
        }
      }
      if (!ok) {
        double Fa = F;
        F = raiz([&](double x) { return x - Fa - B * std::log((x + B) / (Fa + B)) - K * (dt - t); }, Fa,
                 Fa + K * (dt - t) + B * 60 + i * dt, 1e-13);
      }
    }
    I.push_back(F - a);
  }
  Resultado r = intervalos(P, I, dt);
  r.da("f_final", "Capacidad al final", "mm/h", F > 0 ? K * (1 + B / F) : INF);
  r.paso("Capacidad", "f = K·(1 + ψΔθ/F)");
  return r;
}
static Resultado philip(const Datos& d, Contexto&) {
  Resultado r;
  double t = d.num("tiempo");
  std::string m = d.op("ecuacion");
  std::function<double(double)> F, f;
  if (m == "philip") {
    double S = d.num("sorptividad"), A = d.num("A");
    F = [=](double x) { return S * std::sqrt(x) + A * x; };
    f = [=](double x) { return S / 2 / std::sqrt(x) + A; };
  } else {
    double k = d.num("k_kost"), a = d.num("a_kost"), f0 = d.num("f0_kost");
    F = [=](double x) { return k * std::pow(x, a) + f0 * x; };
    f = [=](double x) { return a * k * std::pow(x, a - 1) + f0; };
  }
  r.da("F", "Infiltración acumulada", "mm", F(t));
  r.da("f", "Capacidad", "mm/h", f(t));
  auto& T = r.tabla("curva", "Infiltración en el tiempo",
                    {{"t", "Tiempo", "h"}, {"F", "Acumulada", "mm"}, {"f", "Capacidad", "mm/h"}});
  for (int i = 1; i <= 40; i++) {
    double x = t * i / 40;
    T.filas.push_back({x, F(x), f(x)});
  }
  r.graficos.push_back({"Infiltración", "curva", "t", "lineal", {{"F", "linea"}, {"f", "linea"}}});
  r.avisa("nota", "Vale para suelo encharcado desde el principio.");
  return r;
}
static Resultado indice_phi(const Datos& d, Contexto&) {
  Vec P = lluvias(d);
  double dt = d.num("dt") / 60, e = d.num("escorrentia"), tot = suma(P),
         mx = *std::max_element(P.begin(), P.end()) / dt;
  if (e >= tot) throw Error("dato", "La escorrentía no puede ser igual o mayor que la lluvia.", "escorrentia");
  double f = raiz(
      [&](double q) {
        double s = 0;
        for (double p : P) s += std::max(0.0, p - q * dt);
        return s - e;
      },
      0, mx);
  Vec I;
  for (double p : P) I.push_back(std::min(p, f * dt));
  Resultado r = intervalos(P, I, dt);
  r.valores.insert(r.valores.begin(), {"phi", "Índice φ", "mm/h", f});
  r.paso("Índice φ", "Σ máx(Pᵢ − φ·Δt, 0) = Q");
  return r;
}

// ---------- Caudal máximo
static Resultado racional(const Datos& d, Contexto&) {
  Resultado r;
  auto z = completa(d, "zonas", 1);
  double A = 0, CA = 0;
  for (auto& f : z) {
    if (f[0] <= 0 || f[1] <= 0 || f[1] > 1)
      throw Error("fuera_de_intervalo", "Cada zona necesita un área mayor que cero y un coeficiente de 0 a 1.",
                  "zonas");
    A += f[0];
    CA += f[0] * f[1];
  }
  r.da("q", "Caudal máximo", "m³/s", CA * d.num("intensidad") * KM2_MM);
  r.da("c", "Coeficiente medio", "", CA / A);
  r.da("area", "Área", "km²", A);
  if (A > 1)
    r.avisa(A > 5 ? "grave" : "aviso", "El método racional es para cuencas de hasta 1 km². Use un hidrograma unitario.",
            "zonas");
  r.paso("Coeficiente medio", "C = Σ(Cᵢ·Aᵢ)/ΣAᵢ", "C = " + cifra(CA) + "/" + cifra(A) + " = " + cifra(CA / A, 4));
  r.paso("Caudal", "Q = C·I·A/3.6", "Q = " + cifra(CA / A, 4) + "·" + cifra(d.num("intensidad")) + "·" + cifra(A) + "/3.6 = " + cifra(CA * d.num("intensidad") * KM2_MM) + " m³/s");
  return r;
}
static Resultado fuller(const Datos& d, Contexto&) {
  Resultado r;
  double qd = d.num("caudal_dia"), A = d.num("area");
  double k = 1 + 2.66 / std::pow(A, 0.3);
  r.da("q", "Caudal máximo instantáneo", "m³/s", qd * k);
  r.da("razon", "Instantáneo entre medio del día", "", k);
  if (A < 10) r.avisa("aviso", "En cuencas de menos de 10 km² la razón crece mucho y la fórmula exagera.", "area");
  r.paso("Fuller", "Q = Qd·(1 + 2.66/A^0.3)", "Q = " + cifra(qd * k) + " m³/s");
  return r;
}
static double ka_temez(double A) { return A > 1 ? 1 - std::log10(A) / 15 : 1; }
static Resultado temez(const Datos& d, Contexto&) {
  Resultado r;
  double A = d.num("area"), L = d.num("longitud"), S = d.num("pendiente") / 100, P = d.num("lluvia"), nc = d.num("nc"),
         k = d.num("torrencialidad"), t = .3 * std::pow(L / std::pow(S, .25), .76),
         K = 1 + std::pow(t, 1.25) / (std::pow(t, 1.25) + 14), ka = ka_temez(A), Pd = ka * P, P0 = 5000 / nc - 50,
         I = Pd / 24 * std::pow(k, (std::pow(28, .1) - std::pow(t, .1)) / (std::pow(28, .1) - 1)),
         C = Pd > P0 ? (Pd - P0) * (Pd + 23 * P0) / std::pow(Pd + 11 * P0, 2) : 0;
  r.da("q", "Caudal máximo", "m³/s", C * I * A * K / 3.6);
  r.da("c", "Coeficiente de escorrentía", "", C);
  r.da("i", "Intensidad", "mm/h", I);
  r.da("tc", "Tiempo de concentración", "h", t);
  r.da("k", "Coeficiente de uniformidad", "", K);
  r.da("ka", "Reducción por área", "", ka);
  r.da("p0", "Umbral de escorrentía", "mm", P0);
  if (C == 0) r.avisa("aviso", "La lluvia no pasa del umbral: no escurre nada.");
  if (t < .25 || t > 24 || A > 3000)
    r.avisa("aviso", "Fuera del intervalo del método: tiempo de 0.25 a 24 h y área hasta 3000 km².");
  r.avisa("aviso", "La torrencialidad (I₁/Id) sale de mapas de España. En el Perú debe venir de un pluviógrafo.",
          "torrencialidad");
  {
    auto c = [](double v) { return cifra(v, 4); };
    r.paso("Tiempo de concentración", "t = 0.3·(L/S^0.25)^0.76", "t = 0.3·(" + c(L) + "/" + c(S) + "^0.25)^0.76 = " + c(t) + " h");
    r.paso("Uniformidad de la lluvia", "K = 1 + t^1.25/(t^1.25 + 14)", "K = " + c(K));
    r.paso("Reducción por área", "K_A = 1 − log(A)/15", "K_A = " + c(ka) + ";  P_d = " + c(ka) + "·" + c(P) + " = " + c(Pd) + " mm");
    r.paso("Intensidad", "I = (P_d/24)·(I_1/I_d)^((28^0.1 − t^0.1)/(28^0.1 − 1))", "I = (" + c(Pd) + "/24)·" + c(k) + "^((28^0.1 − " + c(t) + "^0.1)/(28^0.1 − 1)) = " + c(I) + " mm/h");
    r.paso("Umbral de escorrentía", "P_0 = 5000/NC − 50", "P_0 = 5000/" + c(nc) + " − 50 = " + c(P0) + " mm");
    r.paso("Coeficiente de escorrentía", "C = (P_d − P_0)·(P_d + 23·P_0)/(P_d + 11·P_0)^2", "C = " + c(C));
    r.paso("Caudal", "Q = C·I·A·K/3.6", "Q = " + c(C) + "·" + c(I) + "·" + c(A) + "·" + c(K) + "/3.6 = " + c(C * I * A * K / 3.6) + " m³/s");
  }
  return r;
}

// ---------- Hidrogramas unitarios
static const Vec HX = [] {
  Vec v;
  for (int i = 0; i <= 20; i++) v.push_back(i / 10.0);
  for (int i = 1; i <= 10; i++) v.push_back(2 + i / 5.0);
  v.push_back(4.5);
  v.push_back(5);
  return v;
}();
static const Vec HY{0,   .03, .1,  .19, .31,  .47,  .66,  .82,  .93,  .99, 1,    .99,  .93,  .86,  .78,  .68, .56,
                    .46, .39, .33, .28, .207, .147, .107, .077, .055, .04, .029, .021, .015, .011, .005, 0};
Vec hu_scs(double A, double D, double tc) {
  double Tp = D / 2 + .6 * tc;
  Vec u;
  for (int j = 1; j <= (int)(5 * Tp / D) + 1; j++) u.push_back(interpola(j * D / Tp, HX, HY));
  double s = suma(u);
  for (double& v : u) v *= A * KM2_MM / D / s;
  return u;
}
Vec convolucion(const Vec& u, const Vec& p) {
  Vec q(u.size() + p.size() - 1, 0);
  for (size_t i = 0; i < p.size(); i++)
    if (p[i] != 0)
      for (size_t j = 0; j < u.size(); j++) q[i + j] += p[i] * u[j];
  return q;
}
static void tabla_hu(Resultado& r, const Vec& u, double D, double A) {
  auto& T = r.tabla("hu", "Hidrograma unitario", {{"t", "Tiempo", "h"}, {"u", "Caudal por mm", "m³/s/mm"}});
  T.filas.push_back({0, 0});
  double m = 0, s = 0;
  int k = 0;
  for (size_t i = 0; i < u.size(); i++) {
    T.filas.push_back({(i + 1) * D, u[i]});
    s += u[i];
    if (u[i] > m) {
      m = u[i];
      k = i + 1;
    }
  }
  r.da("u_max", "Punta en la malla de tiempo", "m³/s/mm", m);
  r.da("t_max", "Hora de la punta en la malla", "h", k * D);
  r.da("volumen", "Lámina del hidrograma", "mm", s * D / (A * KM2_MM));
  r.graficos.push_back({"Hidrograma unitario", "hu", "t", "lineal", {{"u", "linea"}}});
}
static Resultado hu_scs_m(const Datos& d, Contexto&) {
  Resultado r;
  double A = d.num("area"), tc = d.num("tc"), D = d.num("dt") / 60, Tp = D / 2 + .6 * tc;
  r.da("qp", "Caudal de punta", "m³/s/mm", .208 * A / Tp);
  r.da("tp", "Tiempo a la punta", "h", Tp);
  tabla_hu(r, hu_scs(A, D, tc), D, A);
  if (D > .25 * Tp)
    r.avisa("aviso", "El intervalo es largo para esta cuenca: use " + cifra(60 * .2 * Tp, 2) + " minutos o menos.",
            "dt");
  r.paso("Tiempo a la punta", "Tp = D/2 + 0.6·Tc", "Tp = " + cifra(Tp) + " h");
  r.paso("Caudal de punta", "qp = 0.208·A/Tp");
  return r;
}
static Resultado hu_snyder(const Datos& d, Contexto&) {
  Resultado r;
  double A = d.num("area"), D = d.num("dt") / 60,
         tp = .75 * d.num("ct") * std::pow(d.num("longitud") * d.num("centroide"), .3), tr = tp / 5.5,
         tl = std::fabs(D - tr) < 1e-9 ? tp : tp - (tr - D) / 4, q = 2.75 * d.num("cp") / tl,
         w50 = 2.14 * std::pow(q, -1.08), w75 = 1.22 * std::pow(q, -1.08), T = D / 2 + tl, up = q * A / 10;
  Vec x{0, T - w50 / 3, T - w75 / 3, T, T + 2 * w75 / 3, T + 2 * w50 / 3},
      y{0, .5 * up, .75 * up, up, .75 * up, .5 * up};
  for (size_t i = 1; i < x.size(); i++)
    if (x[i] <= x[i - 1])
      throw Error("sin_solucion",
                  "Con estos coeficientes el hidrograma no tiene forma válida: la subida sale negativa.", "cp");
  double tb = x.back() + 2 * (A * KM2_MM - trapecio(y, x)) / y.back();
  if (tb <= x.back())
    throw Error("sin_solucion", "Con estos coeficientes el hidrograma ya pasa de 1 mm antes de terminar.", "cp");
  x.push_back(tb);
  y.push_back(0);
  r.da("retardo", "Retardo de la cuenca", "h", tp);
  r.da("tr", "Duración patrón", "h", tr);
  r.da("tl", "Retardo ajustado", "h", tl);
  r.da("qp", "Caudal de punta", "m³/s/mm", up);
  r.da("w50", "Ancho al 50 %", "h", w50);
  r.da("w75", "Ancho al 75 %", "h", w75);
  r.da("tb", "Tiempo base", "h", tb);
  Vec u;
  for (int j = 1; j <= (int)(tb / D) + 1; j++) u.push_back(j * D >= tb ? 0 : interpola(j * D, x, y));
  double s = suma(u);
  for (double& v : u) v *= A * KM2_MM / D / s;
  tabla_hu(r, u, D, A);
  r.paso("Retardo", "t_p = 0.75·C_t·(L·L_c)^0.3", "t_p = 0.75·" + cifra(d.num("ct")) + "·(" + cifra(d.num("longitud")) + "·" + cifra(d.num("centroide")) + ")^0.3 = " + cifra(tp, 4) + " h");
  r.paso("Duración patrón", "t_r = t_p/5.5;  t_L = t_p − (t_r − D)/4", "t_r = " + cifra(tr, 4) + " h;  t_L = " + cifra(tl, 4) + " h");
  r.paso("Caudal de punta", "q_p = 2.75·C_p·A/t_L, por cada cm de lluvia", "q_p = 2.75·" + cifra(d.num("cp")) + "·" + cifra(A) + "/" + cifra(tl, 4) + " = " + cifra(10 * up, 4) + " m³/s por cm");
  r.paso("Anchos", "W_50 = 2.14·q^(−1.08);  W_75 = 1.22·q^(−1.08)", "W_50 = " + cifra(w50, 4) + " h;  W_75 = " + cifra(w75, 4) + " h");
  r.avisa("aviso", "Ct y Cp son regionales: deben salir de crecidas medidas en la zona.", "ct");
  return r;
}
// Hidrograma unitario de duración D desde la curva S: u(t) = [S(t) − S(t − D)]/D
static Vec de_curva_S(const std::function<double(double)>& S, double D, double A) {
  Vec u;
  double m = 0;
  for (int j = 1; j < 20000; j++) {
    double v = (S(j * D) - S((j - 1) * D)) / D * A * KM2_MM;
    u.push_back(v);
    m = std::max(m, v);
    if (S(j * D) > .99999 && v < 1e-6 * m) break;
  }
  return u;
}
static Resultado hu_clark(const Datos& d, Contexto&) {
  Resultado r;
  double A = d.num("area"), tc = d.num("tc"), R = d.num("R"), D = d.num("dt") / 60;
  Vec ct{0}, ca{0};
  if (d.tiene("curva")) {  // curva tiempo-área propia, por ejemplo la de la cuenca delimitada
    for (auto& f : d.tabla("curva")) {
      if (f[0] <= 0 && f[1] <= 0) continue;
      if (!(f[0] > ct.back() && f[1] >= ca.back())) throw Error("dato", "En la curva tiempo-área los dos valores deben crecer fila a fila.", "curva");
      ct.push_back(f[0]), ca.push_back(f[1]);
    }
    if (ct.size() < 3) throw Error("pocos_datos", "La curva tiempo-área necesita al menos dos filas.", "curva");
    for (double& x : ct) x /= ct.back();
    for (double& x : ca) x /= ca.back();
  }
  auto a = [&](double t) {
    double x = t / tc;
    if (ct.size() > 1) return interpola(x, ct, ca);
    return x <= 0 ? 0 : x >= 1 ? 1 : x <= .5 ? 1.414213562 * std::pow(x, 1.5) : 1 - 1.414213562 * std::pow(1 - x, 1.5);
  };
  const int K = 200;
  double h = D / K, e = std::exp(-h / R), g = R / h * (1 - e), s = 0;
  Vec S{0};
  for (int j = 0; j < 20000 && s < .999995; j++) {
    for (int i = 0; i < K; i++) {
      double t = j * D + i * h, i0 = a(t), i1 = a(t + h);
      s = s * e + i0 * (g - e) + i1 * (1 - g);
    }
    S.push_back(s);
  }
  Vec u;
  for (size_t j = 1; j < S.size(); j++) u.push_back((S[j] - S[j - 1]) / D * A * KM2_MM);
  tabla_hu(r, u, D, A);
  if (ct.size() > 1) r.paso("Tiempo-área", "curva dada, llevada a t/Tc y A/ΣA");
  else r.paso("Tiempo-área", "A(t)/A = 1.414·(t/Tc)^1.5 hasta Tc/2, y simétrica después");
  r.paso("Almacenamiento", "Embalse lineal: R·dO/dt = I − O, resuelto de forma exacta en 200 pasos por intervalo");
  return r;
}
static Resultado hu_nash(const Datos& d, Contexto&) {
  Resultado r;
  double A = d.num("area"), n = d.num("n"), k = d.num("k"), D = d.num("dt") / 60;
  r.da("t_iuh", "Punta del hidrograma instantáneo", "h", (n - 1) * k);
  r.da("retardo", "Retardo n·k", "h", n * k);
  tabla_hu(r, de_curva_S([&](double t) { return gamma_cdf(t, n, k); }, D, A), D, A);
  r.paso("Hidrograma instantáneo", "u(t) = (t/k)ⁿ⁻¹·e^(−t/k) / (k·Γ(n))");
  return r;
}
static Resultado convolucion_m(const Datos& d, Contexto&) {
  Resultado r;
  double D = d.num("dt") / 60, qb = d.num("base");
  Vec p = d.lista("exceso"), u = d.lista("hu"), q = convolucion(u, p);
  auto& T = r.tabla("hidrograma", "Hidrograma", {{"t", "Tiempo", "h"}, {"q", "Caudal", "m³/s"}});
  double m = 0, v = 0;
  int k = 0;
  for (size_t i = 0; i < q.size(); i++) {
    v += q[i] * D * 3600;
    if (q[i] > m) {
      m = q[i];
      k = i + 1;
    }
    T.filas.push_back({(i + 1) * D, q[i] + qb});
  }
  r.da("q", "Caudal máximo", "m³/s", m + qb);
  r.da("t", "Hora del máximo", "h", k * D);
  r.da("v", "Volumen directo", "m³", v);
  r.graficos.push_back({"Hidrograma", "hidrograma", "t", "lineal", {{"q", "linea"}}});
  return r;
}

// ---------- Crecida de diseño completa
static Resultado crecida(const Datos& d, Contexto&) {
  Resultado r;
  double A = d.num("area"), tc = d.num("tc"), nc = d.num("nc"), l = d.num("lambda"), Du = d.num("duracion"),
         dm = d.num("dt"), D = dm / 60, qb = d.num("base"), ka = d.op("reduccion") == "temez" ? ka_temez(A) : 1;
  auto P = completa(d, "lluvias", 1);
  std::sort(P.begin(), P.end());
  Vec u = hu_scs(A, D, tc);
  double Tp = D / 2 + .6 * tc;
  auto& C = r.tabla("resumen", "Crecida por periodo de retorno",
                    {{"T", "Periodo", "años"},
                     {"p", "Lluvia", "mm"},
                     {"pe", "Escorrentía", "mm"},
                     {"q", "Caudal máximo", "m³/s"},
                     {"t", "Hora del máximo", "h"},
                     {"v", "Volumen", "m³"},
                     {"esp", "Caudal específico", "m³/s/km²"}});
  Vec Q, B, E;
  std::vector<Vec> todos;
  std::vector<std::string> sin;
  for (auto& f : P) {
    B = hietograma(d.op("forma"), f[1] * ka, Du, dm, d.num("exponente", .25));
    E.clear();
    double ac = 0, pe = 0;
    for (double b : B) {
      ac += b;
      double q = lamina_nc(ac, nc, l);
      E.push_back(q - pe);
      pe = q;
    }
    Q = convolucion(u, E);
    todos.push_back(Q);
    size_t k = std::max_element(Q.begin(), Q.end()) - Q.begin();
    C.filas.push_back({f[0], f[1] * ka, pe, Q[k] + qb, pe > 0 ? (k + 1) * D : NaN, pe * A * 1000, (Q[k] + qb) / A});
    r.da("Q" + cifra(f[0]), "Caudal para " + cifra(f[0]) + " años", "m³/s", Q[k] + qb);
    if (pe == 0) sin.push_back(cifra(f[0]));
  }
  auto& F = C.filas.back();
  r.principal = "Q" + cifra(F[0]);
  r.da("volumen", "Volumen, periodo mayor", "m³", F[5]);
  r.da("hora", "Hora del máximo, periodo mayor", "h", F[4]);
  r.da("tp", "Tiempo a la punta del hidrograma unitario", "h", Tp);
  r.da("s", "Retención S", "mm", retencion_nc(nc));
  if (ka < 1) r.da("ka", "Reducción por área", "", ka);
  auto& H = r.tabla("hidrograma", "Hidrograma, periodo mayor",
                    {{"t", "Tiempo", "h"}, {"p", "Lluvia", "mm"}, {"pe", "Escurre", "mm"}, {"q", "Caudal", "m³/s"}});
  H.filas.push_back({0, 0, 0, qb});
  for (size_t i = 0; i < Q.size(); i++)
    H.filas.push_back({(i + 1) * D, i < B.size() ? B[i] : 0, i < E.size() ? E[i] : 0, Q[i] + qb});
  std::vector<Columna> ct{{"t", "Tiempo", "h"}};
  std::vector<SerieG> st;
  for (auto& f : P) ct.push_back({"q" + cifra(f[0]), cifra(f[0]) + " años", "m³/s"});
  auto& W = r.tabla("todos", "Hidrogramas de todos los periodos", ct);
  for (size_t i = 0; i <= Q.size(); i++) {
    Vec f{i * D};
    for (auto& q : todos) f.push_back((i ? q[i - 1] : 0) + qb);
    W.filas.push_back(f);
  }
  for (size_t i = ct.size(); i-- > 1 && st.size() < 6;) st.push_back({ct[i].id, "linea"});
  const Grafico::Marca pico{F[4], F[3], "Qp = " + cifra(F[3], 4) + " m³/s, tp = " + cifra(F[4], 3) + " h"};
  if (P.size() > 1) r.graficos.push_back({"Hidrogramas por periodo de retorno", "todos", "t", "lineal", st, {pico}, {}, "Caudal"});
  r.graficos.push_back({"Crecida de " + cifra(P.back()[0]) + " años",
                        "hidrograma",
                        "t",
                        "lineal",
                        {{"p", "barras", true}, {"pe", "barras", true}, {"q", "area"}},
                        {pico},
                        {"P = " + cifra(F[1], 4) + " mm", "Escurre = " + cifra(F[2], 4) + " mm", "NC = " + cifra(nc, 3)}});
  r.graficos.push_back({"Caudal por periodo de retorno", "resumen", "T", "log", {{"q", "linea"}, {"q", "puntos"}}});
  if (!sin.empty()) {
    std::string s;
    for (auto& x : sin) s += (s.empty() ? "" : ", ") + x;
    r.avisa("aviso", "Con T = " + s + " años la lluvia no pasa de la pérdida inicial y el caudal es cero.", "nc");
  }
  if (D > .25 * Tp)
    r.avisa("aviso", "El intervalo es largo para esta cuenca: use " + cifra(60 * .2 * Tp, 2) + " minutos o menos.",
            "dt");
  if (Du < tc)
    r.avisa("aviso", "La tormenta dura menos que el tiempo de concentración: no toda la cuenca aporta a la vez.",
            "duracion");
  if (A > 250 && ka == 1)
    r.avisa("aviso",
            "En una cuenca de " + cifra(A, 4) +
                " km² la lluvia no cae igual en todas partes. Use la reducción por área o divida en subcuencas.",
            "reduccion");
  {
    double q1 = 0, q2 = 0;
    auto pico = [&](double n) {
      double ac = 0, pe = 0;
      Vec e;
      for (double b : B) {
        ac += b;
        double q = lamina_nc(ac, n, l);
        e.push_back(q - pe);
        pe = q;
      }
      Vec q = convolucion(u, e);
      return *std::max_element(q.begin(), q.end()) + qb;
    };
    q1 = pico(std::max(30.0, nc - 5));
    q2 = pico(std::min(100.0, nc + 5));
    r.da("q_menos5", "Caudal del periodo mayor con NC − 5", "m³/s", q1);
    r.da("q_mas5", "Caudal del periodo mayor con NC + 5", "m³/s", q2);
    r.avisa("nota", "Con cinco puntos menos o más de número de curva el caudal va de " + cifra(q1, 3) + " a " +
                        cifra(q2, 3) + " m³/s.");
  }
  r.paso("Tormenta", d.op("forma") == "bloques" ? "P(t) = P·(t/D)ⁿ en bloques alternos" : d.op("forma").rfind("huff", 0) == 0 ? "Curva de Huff" : "Curva SCS de 24 h");
  r.paso("Escorrentía", "Q = (P − λS)²/(P − λS + S), con la lluvia acumulada");
  r.paso("Hidrograma unitario", "SCS adimensional, Tp = D/2 + 0.6·Tc", "Tp = " + cifra(Tp) + " h");
  r.paso("Hidrograma", "Convolución de la lluvia que escurre con el hidrograma unitario");
  return r;
}

// ---------- Tránsito
static Resultado muskingum(const Datos& d, Contexto&) {
  Resultado r;
  double K = d.num("K"), X = d.num("X"), t = d.num("dt"), D = K - K * X + t / 2, c0 = (t / 2 - K * X) / D,
         c1 = (t / 2 + K * X) / D, c2 = (K - K * X - t / 2) / D;
  Vec I = d.lista("entrada");
  if (nan_en(I) || I.size() < 3)
    throw Error("falta_dato", "El hidrograma de entrada necesita al menos 3 valores y ningún hueco.", "entrada");
  Vec O{I[0]};
  for (size_t j = 1; j < I.size(); j++) O.push_back(c0 * I[j] + c1 * I[j - 1] + c2 * O[j - 1]);
  auto& T = r.tabla("transito", "Entrada y salida",
                    {{"t", "Tiempo", "h"}, {"i", "Entrada", "m³/s"}, {"o", "Salida", "m³/s"}});
  size_t ki = 0, ko = 0;
  for (size_t j = 0; j < I.size(); j++) {
    T.filas.push_back({j * t, I[j], O[j]});
    if (I[j] > I[ki]) ki = j;
    if (O[j] > O[ko]) ko = j;
  }
  r.da("q", "Punta que sale", "m³/s", O[ko]);
  r.da("atenuacion", "Atenuación de la punta", "%", 100 * (1 - O[ko] / I[ki]));
  r.da("retraso", "Retraso de la punta", "h", ((double)ko - ki) * t);
  r.da("c0", "C₀", "", c0);
  r.da("c1", "C₁", "", c1);
  r.da("c2", "C₂", "", c2);
  if (c0 < 0)
    r.avisa("aviso",
            "C₀ es negativo: la salida puede bajar al llegar la onda. Use Δt de al menos " + cifra(2 * K * X, 3) +
                " h o divida el tramo.",
            "dt");
  if (c2 < 0)
    r.avisa("aviso", "C₂ es negativo: la salida puede oscilar. Use Δt de hasta " + cifra(2 * K * (1 - X), 3) + " h.",
            "dt");
  if (ko + 1 == O.size())
    r.avisa("aviso", "La punta de salida cae en el último dato: alargue el hidrograma de entrada.", "entrada");
  r.graficos.push_back({"Tránsito", "transito", "t", "lineal", {{"i", "linea"}, {"o", "linea"}}, {}, {}, "Caudal"});
  r.paso("Muskingum", "O₂ = C₀·I₂ + C₁·I₁ + C₂·O₁");
  return r;
}
static Resultado embalse(const Datos& d, Contexto&) {
  Resultado r;
  auto c = completa(d, "curva", 2);
  Vec h, S, O, F;
  double dt = 3600 * d.num("dt");
  for (auto& f : c) {
    if (!h.empty() && (f[0] <= h.back() || f[1] <= S.back() || f[2] < O.back()))
      throw Error("dato", "Nivel, volumen y caudal de salida deben crecer fila a fila.", "curva");
    h.push_back(f[0]);
    S.push_back(f[1]);
    O.push_back(f[2]);
    F.push_back(2 * f[1] / dt + f[2]);
  }
  double n = d.num("nivel_inicial");
  if (n < h[0] || n > h.back())
    throw Error("fuera_de_intervalo", "El nivel inicial está fuera de la curva.", "nivel_inicial");
  Vec I = d.lista("entrada");
  if (nan_en(I) || I.size() < 3)
    throw Error("falta_dato", "El hidrograma de entrada necesita al menos 3 valores y ningún hueco.", "entrada");
  auto& T = r.tabla("transito", "Tránsito",
                    {{"t", "Tiempo", "h"},
                     {"i", "Entrada", "m³/s"},
                     {"o", "Salida", "m³/s"},
                     {"h", "Nivel", "m"},
                     {"s", "Volumen", "m³"}});
  bool rebasa = false;
  double mo = 0, mh = n, mi = 0;
  for (size_t j = 0; j < I.size(); j++) {
    if (j) {
      double q = I[j] + I[j - 1] + 2 * interpola(n, h, S) / dt - interpola(n, h, O);
      rebasa |= q > F.back();
      n = interpola(q, F, h);
    }
    double o = interpola(n, h, O);
    mo = std::max(mo, o);
    mh = std::max(mh, n);
    mi = std::max(mi, I[j]);
    T.filas.push_back({j * dt / 3600, I[j], o, n, interpola(n, h, S)});
  }
  r.da("q", "Punta que sale", "m³/s", mo);
  r.da("nivel", "Nivel máximo", "m", mh);
  r.da("volumen", "Volumen máximo", "m³", interpola(mh, h, S));
  r.da("atenuacion", "Atenuación de la punta", "%", 100 * (1 - mo / mi));
  if (rebasa)
    r.avisa("grave", "El nivel pasa del último de la curva: complete la curva por arriba. El resultado no vale.",
            "curva");
  r.graficos.push_back({"Tránsito en el embalse", "transito", "t", "lineal", {{"i", "linea"}, {"o", "linea"}}, {}, {}, "Caudal"});
  r.paso("Puls modificado", "2S₂/Δt + O₂ = I₁ + I₂ + 2S₁/Δt − O₁");
  return r;
}
static Resultado cota_volumen(const Datos& d, Contexto&) {
  Resultado r;
  auto c = completa(d, "areas", 2);
  Vec z, a, v{0};
  bool cono = d.op("formula") == "cono";
  for (auto& f : c) {
    if (!z.empty()) {
      if (f[0] <= z.back() || f[1] < a.back()) throw Error("dato", "Cota y área deben crecer fila a fila.", "areas");
      double h = f[0] - z.back(), a0 = a.back() * 1e4, a1 = f[1] * 1e4;
      v.push_back(v.back() + (cono ? h / 3 * (a0 + a1 + std::sqrt(a0 * a1)) : h * (a0 + a1) / 2));
    }
    z.push_back(f[0]);
    a.push_back(f[1]);
  }
  auto& T = r.tabla("curva", "Curva cota, área y volumen",
                    {{"z", "Cota", "m s. n. m."}, {"a", "Área", "ha"}, {"v", "Volumen", "m³"}});
  for (size_t i = 0; i < z.size(); i++) T.filas.push_back({z[i], a[i], v[i]});
  r.da("volumen", "Volumen a la cota mayor", "m³", v.back());
  r.paso("Volumen de cada franja", cono ? "ΔV = h·(A_1 + A_2 + √(A_1·A_2))/3" : "ΔV = h·(A_1 + A_2)/2", "Σ ΔV = " + cifra(v.back(), 5) + " m³, con " + std::to_string(z.size() - 1) + " franjas");
  double q = d.num("cota");
  if (q < z[0] || q > z.back()) throw Error("fuera_de_intervalo", "La cota pedida está fuera de la tabla.", "cota");
  r.da("v_cota", "Volumen a la cota pedida", "m³", interpola(q, z, v));
  r.da("a_cota", "Área a la cota pedida", "ha", interpola(q, z, a));
  r.graficos.push_back({"Cota y volumen", "curva", "v", "lineal", {{"z", "linea"}}});
  return r;
}

// ---------- Régimen de caudales
static Resultado duracion(const Datos& d, Contexto&) {
  Resultado r;
  Vec q;
  int h = 0;
  for (double v : d.lista("caudales"))
    if (std::isnan(v))
      h++;
    else
      q.push_back(v);
  if (q.size() < 12) throw Error("pocos_datos", "Hacen falta al menos 12 caudales.", "caudales");
  if (h) r.avisa("nota", std::to_string(h) + " huecos. No entran en la curva.", "caudales");
  std::sort(q.rbegin(), q.rend());
  const double n = q.size();
  Vec p;
  for (size_t i = 0; i < q.size(); i++) p.push_back(100 * (i + 1) / (n + 1));
  for (double e : d.lista("persistencias")) {
    if (e < p[0] || e > p.back())
      r.avisa("aviso", "Q" + cifra(e) + " queda fuera de lo que cubre la serie.", "persistencias");
    r.da("Q" + cifra(e), "Caudal al " + cifra(e) + " %", "m³/s", interpola(e, p, q));
  }
  r.da("medio", "Caudal medio", "m³/s", media(q));
  auto& T =
      r.tabla("curva", "Curva de duración", {{"p", "Tiempo que se iguala o supera", "%"}, {"q", "Caudal", "m³/s"}});
  size_t s = std::max<size_t>(1, q.size() / 400);
  for (size_t i = 0; i < q.size(); i += s) T.filas.push_back({p[i], q[i]});
  if (T.filas.back()[0] != p.back()) T.filas.push_back({p.back(), q.back()});
  r.graficos.push_back({"Curva de duración", "curva", "p", "semilog", {{"q", "linea"}}});
  return r;
}
static Resultado recesion(const Datos& d, Contexto&) {
  Resultado r;
  Vec t, y;
  for (auto& f : completa(d, "recesion", 3)) {
    if (f[1] <= 0) throw Error("dato", "Los caudales deben ser mayores que cero.", "recesion");
    t.push_back(f[0]);
    y.push_back(std::log(f[1]));
  }
  Recta l = recta(t, y);
  if (l.b >= 0) throw Error("dato", "El caudal no baja: no es una recesión.", "recesion");
  double a = -l.b, q0 = std::exp(l.a);
  r.da("alfa", "Coeficiente α", "1/día", a);
  r.da("q0", "Caudal inicial", "m³/s", q0);
  r.da("volumen", "Volumen por salir desde el inicio", "hm³", 86400 * q0 / a / 1e6);
  r.da("semi", "Días para bajar a la mitad", "días", std::log(2.0) / a);
  r.da("r2", "R² en logaritmos", "", l.r2);
  auto& T = r.tabla("ajuste", "Datos y ajuste", {{"t", "Día", ""}, {"q", "Dato", "m³/s"}, {"e", "Ajuste", "m³/s"}});
  for (size_t i = 0; i < t.size(); i++) T.filas.push_back({t[i], std::exp(y[i]), q0 * std::exp(-a * t[i])});
  r.graficos.push_back({"Recesión", "ajuste", "t", "semilog", {{"q", "puntos"}, {"e", "linea"}}});
  r.paso("Maillet", "Q = Q_0·e^(−α·t)", "Q = " + cifra(q0, 4) + "·e^(−" + cifra(a, 4) + "·t)");
  r.paso("Volumen por salir", "V = 86400·Q_0/α", "V = 86400·" + cifra(q0, 4) + "/" + cifra(a, 4) + " = " + cifra(86400 * q0 / a / 1e6, 4) + " hm³");
  return r;
}
static Resultado caudal_base(const Datos& d, Contexto&) {
  Resultado r;
  Vec q = d.lista("caudales");
  if (nan_en(q))
    throw Error("falta_dato", "El filtro no admite huecos: rellénelos o use un tramo completo.", "caudales");
  double a = d.num("a"), B = d.num("bfi"), b = B * q[0], sb = 0, sq = 0;
  auto& T =
      r.tabla("separacion", "Caudal total y base", {{"t", "Día", ""}, {"q", "Total", "m³/s"}, {"b", "Base", "m³/s"}});
  for (size_t i = 0; i < q.size(); i++) {
    if (i) b = std::min(q[i], ((1 - B) * a * b + (1 - a) * B * q[i]) / (1 - a * B));
    T.filas.push_back({(double)i + 1, q[i], b});
    sb += b;
    sq += q[i];
  }
  r.da("bfi", "Índice de caudal base", "", sb / sq);
  r.da("base", "Caudal base medio", "m³/s", sb / q.size());
  r.graficos.push_back({"Separación del caudal base", "separacion", "t", "lineal", {{"q", "linea"}, {"b", "linea"}}});
  r.paso("Filtro de Eckhardt", "bₜ = [(1 − BFIₘ)·a·bₜ₋₁ + (1 − a)·BFIₘ·Qₜ] / (1 − a·BFIₘ), con bₜ ≤ Qₜ");
  return r;
}

// ---------- Erosión
static Resultado rusle(const Datos& d, Contexto&) {
  Resultado r;
  double L = d.num("longitud"), s = d.num("pendiente") / 100, sn = std::sin(std::atan(s)),
         be = sn / .0896 / (3 * std::pow(sn, .8) + .56), m = be / (1 + be), l = std::pow(L / 22.13, m),
         S = s < .09 ? 10.8 * sn + .03 : 16.8 * sn - .5, A = d.num("R") * d.num("K") * l * S * d.num("C") * d.num("P");
  r.da("A", "Pérdida de suelo", "t/ha/año", A);
  r.da("L", "Factor de longitud", "", l);
  r.da("S", "Factor de inclinación", "", S);
  r.da("LS", "Factor topográfico", "", l * S);
  r.da("m", "Exponente m", "", m);
  if (s > .5)
    r.avisa("aviso", "La ecuación se dedujo con pendientes de hasta 50 %. En ladera andina más inclinada extrapola.",
            "pendiente");
  r.paso("Exponente de la longitud", "m = β/(1 + β), con β = (sen θ/0.0896)/(3·(sen θ)^0.8 + 0.56)", "m = " + cifra(m, 4));
  r.paso("Factor de longitud", "L = (λ/22.13)^m", "L = (" + cifra(L) + "/22.13)^" + cifra(m, 4) + " = " + cifra(l, 4));
  r.paso("Factor de inclinación", s < .09 ? "S = 10.8·sen θ + 0.03" : "S = 16.8·sen θ − 0.5", "S = " + cifra(S, 4));
  r.paso("Pérdida de suelo", "A = R·K·L·S·C·P", "A = " + cifra(d.num("R")) + "·" + cifra(d.num("K")) + "·" + cifra(l, 4) + "·" + cifra(S, 4) + "·" + cifra(d.num("C")) + "·" + cifra(d.num("P")) + " = " + cifra(A, 4) + " t/ha·año");
  return r;
}
static Resultado musle(const Datos& d, Contexto&) {
  Resultado r;
  double V = d.num("volumen"), q = d.num("caudal"), K = d.num("K") / .1317,
         Y = 11.8 * std::pow(V * q, .56) * K * d.num("LS") * d.num("C") * d.num("P");
  r.da("Y", "Sedimento de la crecida", "t", Y);
  r.da("K_us", "K en unidades de Estados Unidos", "", K);
  r.avisa(
      "nota",
      "La constante 11.8 pide K en unidades de Estados Unidos. Aquí K entra en unidades SI y se convierte (÷ 0.1317).");
  r.paso("MUSLE", "Y = 11.8·(V·qp)^0.56·K·LS·C·P");
  return r;
}

void inscribe_hydrology(Registro& R) {
  const std::string M = "Hidrología";
  const auto AREA = numero("area", "Área de la cuenca", "km²", 375.354, 0.001, 200000),
             DT = numero("dt", "Intervalo", "min", 30, 1, 1440).usual();
  const auto NC = numero("nc", "Número de curva (humedad media)", "", 75, 30, 100)
                      .exige_origen()
                      .nota("Cinco puntos cambian el caudal más que casi cualquier otro dato.");
  const auto TC = numero("tc", "Tiempo de concentración", "h", 6.905, 0.05, 500).exige_origen();
  const Vec LL{4, 9, 18, 11, 5, 2};
  R.inscribe({"hid.forma",
              "Forma de la cuenca",
              M,
              "Morfometría",
              "Compacidad, circularidad, factor de forma, elongación y rectángulo equivalente.",
              "Kc = 0.2821·P/√A;  Kf = A/L²;  Re = 2√(A/π)/L",
              {AREA, numero("perimetro", "Perímetro", "km", 109.48, 0.01, 20000),
               numero("largo", "Largo de la cuenca", "km", 29.5, 0.01, 5000)},
              {"El perímetro se midió sobre un contorno suavizado."},
              {"El perímetro crece al afinar la celda del terreno."},
              {{"Gravelius, H. (1914). Flusskunde. Göschen, Berlín.", ""},
               {"Horton, R. E. (1932). Drainage-basin characteristics. Trans. Am. Geophys. Union, 13, 350-361.", ""},
               CHOW}},
             forma);
  R.inscribe(
      {"hid.hipsometria",
       "Curva hipsométrica",
       M,
       "Morfometría",
       "Altitud media, mediana e integral hipsométrica desde franjas de altitud.",
       "z̄ = Σ z̄ᵢ·Aᵢ/ΣAᵢ;  HI = (z̄ − zmín)/(zmáx − zmín)",
       {tabla("franjas", "Franjas de altitud", {{"z1", "Desde", "m"}, {"z2", "Hasta", "m"}, {"a", "Área", "km²"}},
              {{2600, 3000, 22},
               {3000, 3400, 48},
               {3400, 3800, 71},
               {3800, 4200, 96},
               {4200, 4600, 104},
               {4600, 5000, 34}})},
       {"El área se reparte igual dentro de cada franja."},
       {"Use al menos 6 franjas."},
       {{"Strahler, A. N. (1952). Hypsometric (area-altitude) analysis of erosional topography. Geol. Soc. Am. Bull., "
         "63, 1117-1142.",
         ""}}},
      hipsometria);
  R.inscribe(
      {"hid.cauce",
       "Pendiente del cauce principal",
       M,
       "Morfometría",
       "Cuatro formas de medir la pendiente a partir del perfil.",
       "Taylor y Schwarz: S = [L/Σ(lᵢ/√Sᵢ)]²",
       {tabla("perfil", "Perfil desde la salida", {{"s", "Distancia", "m"}, {"z", "Cota", "m"}},
              {{0, 2620}, {5000, 2780}, {11000, 3040}, {18000, 3420}, {26000, 3890}, {33000, 4310}, {38000, 4680}})},
       {"El perfil va desde la salida hacia arriba."},
       {"Un tramo plano impide usar Taylor y Schwarz."},
       {{"Taylor, A. B. y Schwarz, H. E. (1952). Unit-hydrograph lag and peak flow related to basin characteristics. "
         "Trans. Am. Geophys. Union, 33, 235-246.",
         ""}}},
      cauce);
  R.inscribe({"hid.red",
              "Red de drenaje",
              M,
              "Morfometría",
              "Densidad, frecuencia, torrencialidad y bifurcación.",
              "Dd = ΣL/A;  F = ΣN/A;  Rb = Nᵤ/Nᵤ₊₁",
              {numero("area", "Área de la cuenca", "km²", 80, 0.001, 200000),
               tabla("ordenes", "Cauces por orden de Strahler, desde el orden 1",
                     {{"n", "Cauces", ""}, {"l", "Longitud", "km"}}, {{64, 40}, {15, 22}, {4, 11}, {1, 8}})},
              {"Orden de Strahler."},
              {"Depende de la escala del plano o del umbral de la red."},
              {{"Horton, R. E. (1945). Erosional development of streams and their drainage basins. Geol. Soc. Am. "
                "Bull., 56, 275-370.",
                ""},
               {"Strahler, A. N. (1957). Quantitative analysis of watershed geomorphology. Trans. Am. Geophys. Union, "
                "38, 913-920.",
                ""}}},
             red);
  R.inscribe(
      {"hid.tc",
       "Tiempo de concentración: diez fórmulas",
       M,
       "Tiempo de concentración",
       "Compara las fórmulas sobre los mismos datos y marca las que valen para la cuenca.",
       "Kirpich: 0.0078·L^0.77·S^−0.385 (pies, min);  Témez: 0.3(L/S^0.25)^0.76;  Giandotti: (4√A + 1.5L)/(0.8√Hm)",
       {AREA, numero("longitud", "Longitud del cauce principal", "km", 45.47, 0.01, 7000),
        numero("desnivel", "Desnivel del cauce", "m", 2250, 0.1, 7000),
        numero("altura_media", "Altitud media menos altitud de la salida", "m", 1650, 1, 6500)
            .puede_faltar()
            .nota("Para Giandotti."),
        numero("pendiente_cuenca", "Pendiente media de la cuenca", "%", 47, 0.1, 200)
            .puede_faltar()
            .nota("Para el retardo del SCS."),
        numero("nc", "Número de curva", "", 75, 30, 100).puede_faltar().exige_origen().nota("Para el retardo del SCS."),
        numero("c_faa", "Coeficiente de escorrentía", "", 0.4, 0.01, 1).puede_faltar().nota("Para la FAA.")},
       {"El cauce se midió hasta la divisoria."},
       {"Los intervalos son los de las cuencas con que se dedujo cada fórmula y son orientativos.",
        "La mediana no es una medida: solo resume las fórmulas.",
        "Referencial: Bransby-Williams, Pasini, Ventura y Pilgrim y McDermott se programaron sin tener a la vista su publicación original. Cotéjelas antes de adoptarlas."},
       {CHOW,
        {"Kirpich, Z. P. (1940). Time of concentration of small agricultural watersheds. Civil Engineering, 10, 362.",
         ""},
        {"Témez, J. R. (1978). Cálculo hidrometeorológico de caudales máximos en pequeñas cuencas naturales. MOPU, "
         "Madrid.",
         ""},
        {"Giandotti, M. (1934). Previsione delle piene e delle magre dei corsi d'acqua. Istituto Poligrafico dello "
         "Stato, Roma.",
         ""},
        {"Pilgrim, D. H. y McDermott, G. E. (1982). Design floods for small rural catchments in eastern New South "
         "Wales. Civil Eng. Trans., Inst. Eng. Aust., CE24, 226-234.",
         ""},
        {"Ravazzani, G., Boscarello, L., Cislaghi, A. y Mancini, M. (2019). Review of time-of-concentration equations and a new proposal in Italy. J. Hydrol. Eng., 24(10).", "10.1061/(ASCE)HE.1943-5584.0001818"},
        NEH}},
      tiempo_concentracion);
  R.inscribe(
      {"hid.numero_curva",
       "Escorrentía por número de curva",
       M,
       "Pérdidas",
       "Lámina que escurre de una lluvia, con una o varias zonas de suelo.",
       "Q = (P − λS)²/(P − λS + S);  S = 25400/NC − 254",
       {numero("lluvia", "Lluvia", "mm", 60, 0, 2000),
        opcion("cubierta", "Suelo y cubierta", {{"una", "Un número de curva"}, {"zonas", "Varias zonas"}}),
        numero("nc", "Número de curva (humedad media)", "", 75, 30, 100).exige_origen().si("cubierta=una"),
        tabla("zonas", "Zonas", {{"a", "Área", "km²"}, {"nc", "Número de curva", ""}}, {{12, 68}, {30, 79}, {8, 91}})
            .exige_origen()
            .si("cubierta=zonas"),
        opcion("humedad", "Humedad anterior",
               {{"media", "Media (II)"}, {"seca", "Seca (I)"}, {"humeda", "Húmeda (III)"}}),
        numero("lambda", "Pérdida inicial λ", "", 0.2, 0, 0.5).usual()},
       {"La lluvia cae igual en toda la zona."},
       {"Es un método de evento: no lleva cuenta de la humedad entre tormentas.",
        "Las tablas de número de curva valen para λ = 0.20."},
       {NEH, CHOW}},
      numero_curva);
  R.inscribe({"hid.horton",
              "Infiltración de Horton",
              M,
              "Pérdidas",
              "Infiltración con lluvia variable. La capacidad baja según el agua que ya entró.",
              "f = fc + (f₀ − fc)·e^(−k·t)",
              {lista("lluvias", "Lluvia por intervalo", "mm", LL, 0, 1000), DT,
               numero("f0", "Capacidad inicial f₀", "mm/h", 45, 0.1, 1000).exige_origen(),
               numero("fc", "Capacidad final fc", "mm/h", 6, 0, 500).exige_origen(),
               numero("k", "Constante k", "1/h", 2.5, 0.01, 60).exige_origen()},
              {"La capacidad no se recupera entre lluvias."},
              {"Pide medidas de infiltración en el lugar."},
              {{"Horton, R. E. (1933). The role of infiltration in the hydrologic cycle. Trans. Am. Geophys. Union, "
                "14, 446-460.",
                ""},
               CHOW}},
             horton);
  R.inscribe({"hid.green_ampt",
              "Infiltración de Green y Ampt",
              M,
              "Pérdidas",
              "Infiltración con lluvia variable según las propiedades del suelo.",
              "f = K(1 + ψΔθ/F)",
              {lista("lluvias", "Lluvia por intervalo", "mm", LL, 0, 1000), DT,
               numero("K", "Conductividad hidráulica efectiva", "mm/h", 6.5, 0.01, 1000).exige_origen(),
               numero("psi", "Succión en el frente", "mm", 166.8, 1, 2000).exige_origen(),
               numero("dtheta", "Humedad por llenar Δθ", "", 0.34, 0.001, 0.6).exige_origen()},
              {"El suelo es uniforme y el agua baja como un pistón."},
              {"No ve suelos en capas ni la nieve."},
              {{"Green, W. H. y Ampt, G. A. (1911). Studies on soil physics. J. Agric. Sci., 4, 1-24.", ""},
               {"Mein, R. G. y Larson, C. L. (1973). Modeling infiltration during a steady rain. Water Resour. Res., "
                "9, 384-394.",
                ""},
               CHOW}},
             green_ampt);
  R.inscribe({"hid.infiltracion_simple",
              "Infiltración de Philip y de Kostiakov-Lewis",
              M,
              "Pérdidas",
              "Infiltración acumulada y capacidad con el suelo encharcado.",
              "Philip: F = S√t + A·t;  Kostiakov-Lewis: F = k·tᵃ + f₀·t",
              {opcion("ecuacion", "Ecuación", {{"philip", "Philip"}, {"kostiakov", "Kostiakov-Lewis"}}),
               numero("tiempo", "Tiempo", "h", 1.7, 0.001, 1000),
               numero("sorptividad", "Sorptividad S", "mm/h^0.5", 25, 0, 1000).exige_origen().si("ecuacion=philip"),
               numero("A", "Constante A", "mm/h", 4, 0, 500).exige_origen().si("ecuacion=philip"),
               numero("k_kost", "Constante k", "mm/hᵃ", 28, 0.001, 2000).exige_origen().si("ecuacion=kostiakov"),
               numero("a_kost", "Exponente a", "", 0.55, 0.01, 1).exige_origen().si("ecuacion=kostiakov"),
               numero("f0_kost", "Infiltración básica f₀", "mm/h", 3, 0, 500).si("ecuacion=kostiakov")},
              {"Suelo encharcado desde el inicio."},
              {"No sirve si la lluvia es menor que la capacidad."},
              {{"Philip, J. R. (1957). The theory of infiltration: 4. Soil Science, 84, 257-264.", ""},
               {"Kostiakov, A. N. (1932). On the dynamics of the coefficient of water percolation in soils. Trans. 6th "
                "Comm. Int. Soc. Soil Sci., Part A, 17-21.",
                ""},
               CHOW}},
             philip);
  R.inscribe({"hid.indice_phi",
              "Índice φ",
              M,
              "Pérdidas",
              "Pérdida constante que iguala la lluvia que escurre con la escorrentía medida.",
              "Σ máx(Pᵢ − φΔt, 0) = Q",
              {lista("lluvias", "Lluvia por intervalo", "mm", LL, 0, 1000), DT,
               numero("escorrentia", "Escorrentía medida", "mm", 18, 0.001, 2000)},
              {"La pérdida es constante en toda la tormenta."},
              {"Describe una tormenta ya medida: no sirve para predecir otra."},
              {CHOW}},
             indice_phi);
  R.inscribe({"hid.racional",
              "Método racional",
              M,
              "Caudal máximo",
              "Caudal máximo de una cuenca pequeña.",
              "Q = C·I·A/3.6",
              {tabla("zonas", "Zonas", {{"a", "Área", "km²"}, {"c", "Coeficiente C", ""}}, {{0.3, 0.45}, {0.2, 0.7}})
                   .exige_origen(),
               numero("intensidad", "Intensidad para el tiempo de concentración", "mm/h", 48, 0.1, 500)},
              {"La lluvia dura al menos el tiempo de concentración."},
              {"Hasta 1 km²; con más de 5 km² el resultado se marca como no adoptar.", "No da hidrograma ni volumen."},
              {CHOW}},
             racional);
  R.inscribe({"hid.fuller",
              "Caudal instantáneo desde el medio de un día: Fuller",
              M,
              "Caudal máximo",
              "Pasa del caudal máximo medio de un día al instantáneo cuando solo hay aforos diarios.",
              "Q = Qd·(1 + 2.66/A^0.3)",
              {numero("caudal_dia", "Caudal máximo medio de un día", "m³/s", 46.1, 0, 100000), AREA},
              {"La cuenca se parece a las de Estados Unidos con que se dedujo."},
              {"Es una fórmula de 1914 sin calibrar en el Perú: compárela con registros horarios si los hay."},
              {{"Fuller, W. E. (1914). Flood flows. Trans. ASCE, 77, 564-617.", ""}, CHOW}},
             fuller);
  R.inscribe({"hid.temez",
              "Racional modificado de Témez",
              M,
              "Caudal máximo",
              "Caudal máximo en cuencas de hasta 3000 km² desde la lluvia de un día.",
              "Q = C·I·A·K/3.6;  K = 1 + t^1.25/(t^1.25 + 14)",
              {numero("area", "Área de la cuenca", "km²", 60, 0.01, 3000),
               numero("longitud", "Longitud del cauce principal", "km", 14, 0.05, 500),
               numero("pendiente", "Pendiente del cauce", "%", 4, 0.01, 100),
               numero("lluvia", "Lluvia máxima de un día", "mm", 80, 0.1, 2000), NC,
               numero("torrencialidad", "Torrencialidad I₁/Id", "", 11, 5, 15).exige_origen()},
              {"Tiempo de concentración entre 0.25 y 24 h."},
              {"La torrencialidad y la corrección del umbral se calibraron en España. Aquí no se aplica el corrector "
               "regional del umbral."},
              {TEMEZ}},
             temez);
  R.inscribe({"hid.hu_scs",
              "Hidrograma unitario del SCS",
              M,
              "Hidrogramas",
              "Hidrograma unitario adimensional del SCS.",
              "Tp = D/2 + 0.6Tc;  qp = 0.208A/Tp",
              {AREA, TC, DT},
              {"La forma adimensional vale para la cuenca."},
              {"El factor de punta 484 es alto para cuencas planas y bajo para muy empinadas."},
              {NEH, CHOW}},
             hu_scs_m);
  R.inscribe(
      {"hid.hu_snyder",
       "Hidrograma unitario de Snyder",
       M,
       "Hidrogramas",
       "Hidrograma unitario sintético con coeficientes regionales.",
       "tp = 0.75·Ct(L·Lc)^0.3;  qp = 2.75·Cp·A/tp (por cm)",
       {AREA, numero("longitud", "Longitud del cauce principal", "km", 45.47, 0.05, 7000),
        numero("centroide", "Distancia de la salida al punto frente al centroide", "km", 17.507, 0.01, 5000),
        numero("ct", "Coeficiente Ct", "", 1.5, 0.1, 10).exige_origen(),
        numero("cp", "Coeficiente Cp", "", 0.6, 0.05, 1).exige_origen(), DT},
       {"Forma de siete puntos con anchos al 50 y 75 %."},
       {"Ct y Cp cambian de una región a otra.", "El tramo final de la bajada se ajusta para que el volumen sea 1 mm."},
       {{"Snyder, F. F. (1938). Synthetic unit-graphs. Trans. Am. Geophys. Union, 19, 447-454.", ""}, CHOW}},
      hu_snyder);
  R.inscribe({"hid.hu_clark",
              "Hidrograma unitario de Clark",
              M,
              "Hidrogramas",
              "Combina la curva tiempo-área con un embalse lineal.",
              "R·dO/dt = I − O",
              {AREA, TC, numero("R", "Coeficiente de almacenamiento R", "h", 5, 0.05, 500).exige_origen(), DT,
               [] { auto e = tabla("curva", "Curva tiempo-área propia (opcional)", {{"t", "Tiempo", "cualquier unidad"}, {"a", "Área acumulada", "cualquier unidad"}}, {}); e.ejemplo = nullptr; e.puede_faltar(); e.nota("Vacía: curva de una cuenca elíptica."); return e; }()},
              {"Sin curva propia, la de una cuenca elíptica."},
              {"Tc y R salen de crecidas medidas."},
              {{"Clark, C. O. (1945). Storage and the unit hydrograph. Trans. ASCE, 110, 1419-1446.", ""}, CHOW}},
             hu_clark);
  R.inscribe(
      {"hid.hu_nash",
       "Hidrograma unitario de Nash",
       M,
       "Hidrogramas",
       "Cascada de n embalses lineales iguales.",
       "u(t) = (t/k)ⁿ⁻¹·e^(−t/k)/(k·Γ(n))",
       {AREA, numero("n", "Embalses n", "", 3, 1, 50).exige_origen(),
        numero("k", "Constante k", "h", 2.2, 0.01, 200).exige_origen(), DT},
       {"Los embalses son iguales y lineales."},
       {"n y k salen de crecidas medidas."},
       {{"Nash, J. E. (1957). The form of the instantaneous unit hydrograph. IASH Publ. 45, 114-121.", ""}, CHOW}},
      hu_nash);
  R.inscribe({"hid.convolucion",
              "Convolución",
              M,
              "Hidrogramas",
              "Hidrograma de una tormenta a partir de la lluvia que escurre y de un hidrograma unitario.",
              "Qₙ = Σ Pₘ·Uₙ₋ₘ₊₁",
              {lista("exceso", "Lluvia que escurre por intervalo", "mm", {5, 12, 8}, 0, 1000),
               lista("hu", "Hidrograma unitario", "m³/s/mm", {0.8, 2.1, 3.0, 1.9, 1.0, 0.4}, 0, 1e6), DT,
               numero("base", "Caudal base", "m³/s", 2, 0, 1e5).usual()},
              {"La cuenca responde de forma lineal."},
              {"El intervalo debe ser la duración del hidrograma unitario."},
              {CHOW}},
             convolucion_m);
  R.inscribe({"hid.crecida",
              "Crecida de diseño",
              M,
              "Hidrogramas",
              "Encadena tormenta, pérdidas, hidrograma unitario y convolución para varios periodos de retorno.",
              "P(t) → Q = (P − λS)²/(P − λS + S) → hidrograma unitario SCS → convolución",
              {AREA,
               tabla("lluvias", "Lluvia de diseño", {{"T", "Periodo", "años"}, {"p", "Lluvia", "mm"}},
                     {{2, 16.856},
                      {5, 20.352},
                      {10, 22.667},
                      {25, 25.592},
                      {50, 27.762},
                      {100, 29.916},
                      {200, 32.062},
                      {500, 34.893}}),
               opcion("forma", "Reparto de la tormenta",
                      {{"bloques", "Bloques alternos"},
                       {"scs_i", "SCS tipo I"},
                       {"scs_ia", "SCS tipo IA"},
                       {"scs_ii", "SCS tipo II"},
                       {"scs_iii", "SCS tipo III"},
                       {"huff_1", "Huff, primer cuarto"},
                       {"huff_2", "Huff, segundo cuarto"},
                       {"huff_3", "Huff, tercer cuarto"},
                       {"huff_4", "Huff, último cuarto"}}),
               numero("exponente", "Exponente n de la curva lámina-duración", "", 0.25, 0.05, 0.95)
                   .usual()
                   .si("forma=bloques"),
               numero("duracion", "Duración de la tormenta", "h", 24, 0.5, 72).usual(), DT, NC,
               numero("lambda", "Pérdida inicial λ", "", 0.2, 0, 0.5).usual(), TC,
               opcion("reduccion", "Reducción de la lluvia por área",
                      {{"ninguna", "Ninguna"}, {"temez", "Témez: 1 − log A/15"}}),
               numero("base", "Caudal base", "m³/s", 0, 0, 1e5).usual()},
              {"El periodo de la crecida es el de la lluvia.", "La cuenca es un solo elemento."},
              {"Compare siempre con caudales medidos o con otro método.",
               "El número de curva manda en el resultado: se da también con cinco puntos menos y más."},
              {NEH, CHOW}},
             crecida);
  R.inscribe(
      {"hid.muskingum",
       "Tránsito de Muskingum",
       M,
       "Tránsito",
       "Traslada una onda de crecida por un tramo de río.",
       "O₂ = C₀I₂ + C₁I₁ + C₂O₁",
       {lista("entrada", "Hidrograma de entrada", "m³/s",
              {22, 23, 35, 71, 103, 111, 109, 100, 86, 71, 59, 47, 39, 32, 28, 24, 22}, 0, 1e6),
        numero("dt", "Intervalo", "h", 6, 0.01, 240).usual(),
        numero("K", "Tiempo de viaje K", "h", 12, 0.01, 1000).exige_origen(),
        numero("X", "Factor de peso X", "", 0.2, 0, 0.5).exige_origen()},
       {"La relación entre almacenamiento y caudal es lineal."},
       {"No ve remansos ni desbordes.", "Pide 2KX ≤ Δt ≤ 2K(1 − X)."},
       {{"McCarthy, G. T. (1938). The unit hydrograph and flood routing. U. S. Army Corps of Engineers.", ""}, CHOW}},
      muskingum);
  R.inscribe(
      {"hid.embalse",
       "Tránsito en embalse (Puls modificado)",
       M,
       "Embalses",
       "Traslada una crecida por un embalse de superficie horizontal.",
       "2S₂/Δt + O₂ = I₁ + I₂ + 2S₁/Δt − O₁",
       {tabla("curva", "Nivel, volumen y salida",
              {{"h", "Nivel", "m"}, {"s", "Volumen", "m³"}, {"o", "Salida", "m³/s"}},
              {{0, 0, 0},
               {0.5, 25000, 3},
               {1, 52000, 8.5},
               {1.5, 82000, 15.6},
               {2, 115000, 24},
               {2.5, 151000, 33.5},
               {3, 190000, 44}}),
        lista("entrada", "Hidrograma de entrada", "m³/s", {0, 4, 12, 25, 34, 30, 22, 15, 9, 5, 2, 0, 0, 0}, 0, 1e6),
        numero("dt", "Intervalo", "h", 0.5, 0.01, 48).usual(),
        numero("nivel_inicial", "Nivel inicial", "m", 0, -500, 9000)},
       {"La superficie del agua es horizontal."},
       {"No vale para embalses largos y estrechos."},
       {{"Puls, L. G. (1928). Construction of flood routing curves. House Document 185, U. S. 70th Congress.", ""},
        CHOW}},
      embalse);
  R.inscribe({"hid.cota_volumen",
              "Curva cota, área y volumen",
              M,
              "Embalses",
              "Volumen de un vaso a partir del área por cota.",
              "ΔV = h(A₁ + A₂)/2, o h(A₁ + A₂ + √(A₁A₂))/3",
              {tabla("areas", "Área por cota", {{"z", "Cota", "m s. n. m."}, {"a", "Área", "ha"}},
                     {{4210, 0}, {4212, 1.4}, {4214, 3.9}, {4216, 7.2}, {4218, 11.8}, {4220, 17.5}}),
               opcion("formula", "Fórmula", {{"cono", "Tronco de cono"}, {"trapecio", "Áreas medias"}}),
               numero("cota", "Cota pedida", "m s. n. m.", 4217, -430, 9000)},
              {"Las curvas de nivel son buenas bajo el agua."},
              {"Un terreno de 30 m no ve el fondo de un vaso pequeño: use topografía."},
              {CHOW}},
             cota_volumen);
  Vec q;
  for (int i = 0; i < 365; i++)
    q.push_back(std::round(1000 * (4 + 9 * std::exp(-std::pow((i - 60) / 45.0, 2)) +
                                   1.5 * std::pow(std::sin(i * .7), 2) * std::exp(-std::pow((i - 60) / 60.0, 2)))) /
                1000);
  R.inscribe({"hid.duracion",
              "Curva de duración",
              M,
              "Régimen",
              "Caudal que se iguala o supera un porcentaje del tiempo.",
              "p = m/(n + 1)",
              {lista("caudales", "Caudales", "m³/s", q, 0, 1e6),
               lista("persistencias", "Persistencias", "%", {50, 75, 90, 95}, 0.1, 99.9).usual()},
              {"La serie representa el régimen."},
              {"Los caudales diarios y mensuales dan curvas distintas."},
              {{"Vogel, R. M. y Fennessey, N. M. (1994). Flow-duration curves I. J. Water Resour. Plan. Manage., 120, "
                "485-504.",
                ""}}},
             duracion);
  R.inscribe({"hid.recesion",
              "Recesión de Maillet",
              M,
              "Régimen",
              "Coeficiente de agotamiento y volumen que queda por salir.",
              "Q = Q₀·e^(−αt)",
              {tabla("recesion", "Caudales sin lluvia", {{"t", "Día", ""}, {"q", "Caudal", "m³/s"}},
                     {{0, 8.2}, {10, 6.9}, {20, 5.7}, {30, 4.8}, {45, 3.7}, {60, 2.8}})},
              {"El acuífero se vacía como un embalse lineal."},
              {"Use solo días sin lluvia ni deshielo."},
              {{"Maillet, E. (1905). Essais d'hydraulique souterraine et fluviale. Hermann, París.", ""}}},
             recesion);
  R.inscribe({"hid.caudal_base",
              "Separación del caudal base (Eckhardt)",
              M,
              "Régimen",
              "Separa el caudal base de una serie diaria con un filtro.",
              "bₜ = [(1 − BFIₘ)a·bₜ₋₁ + (1 − a)BFIₘ·Qₜ]/(1 − a·BFIₘ)",
              {lista("caudales", "Caudales diarios", "m³/s", q, 0, 1e6),
               numero("a", "Constante de recesión a", "", 0.98, 0.5, 0.99999).exige_origen(),
               numero("bfi", "BFI máximo", "", 0.8, 0.01, 0.99).exige_origen()},
              {"El acuífero responde como un embalse lineal."},
              {"BFI máximo: 0.80 en ríos permanentes de medio poroso, 0.50 en ríos que se secan, 0.25 en roca dura. "
               "Compruébelo con trazadores."},
              {{"Eckhardt, K. (2005). How to construct recursive digital filters for baseflow separation. Hydrol. "
                "Process., 19, 507-515.",
                "10.1002/hyp.5675"}}},
             caudal_base);
  R.inscribe(
      {"hid.rusle",
       "Pérdida de suelo: RUSLE",
       M,
       "Erosión",
       "Pérdida media anual de suelo en una ladera.",
       "A = R·K·LS·C·P;  L = (λ/22.13)ᵐ",
       {numero("R", "Erosividad R", "MJ·mm/(ha·h·año)", 1200, 0, 30000).exige_origen(),
        numero("K", "Erodabilidad K", "t·ha·h/(ha·MJ·mm)", 0.035, 0, 0.1).exige_origen(),
        numero("longitud", "Longitud de la ladera", "m", 60, 1, 1000),
        numero("pendiente", "Pendiente de la ladera", "%", 18, 0, 200),
        numero("C", "Factor C", "", 0.15, 0, 1).exige_origen(), numero("P", "Factor P", "", 1, 0, 1)},
       {"Erosión laminar y en surcos."},
       {"No incluye cárcavas, deslizamientos ni depósito.", "Ladera de más de 50 % o de más de 300 m: extrapola."},
       {{"Renard, K. G. y otros (1997). Predicting soil erosion by water (RUSLE). USDA Agriculture Handbook 703.", ""},
        {"McCool, D. K. y otros (1987). Revised slope steepness factor for the USLE. Trans. ASAE, 30, 1387-1396.",
         ""}}},
      rusle);
  R.inscribe({"hid.musle",
              "Sedimento de una crecida: MUSLE",
              M,
              "Erosión",
              "Sedimento que sale de la cuenca en una crecida.",
              "Y = 11.8(V·qp)^0.56·K·LS·C·P",
              {numero("volumen", "Volumen de escorrentía", "m³", 647906, 0, 1e10),
               numero("caudal", "Caudal máximo", "m³/s", 15.43, 0, 1e5),
               numero("K", "Erodabilidad K", "t·ha·h/(ha·MJ·mm)", 0.035, 0, 0.1).exige_origen(),
               numero("LS", "Factor topográfico LS", "", 4.2, 0, 100),
               numero("C", "Factor C", "", 0.15, 0, 1).exige_origen(), numero("P", "Factor P", "", 1, 0, 1)},
              {"La crecida es de una sola tormenta."},
              {"Se dedujo en cuencas pequeñas de Texas y Nebraska: calíbrela con sedimento medido."},
              {{"Williams, J. R. (1975). Sediment-yield prediction with universal equation using runoff energy factor. "
                "USDA-ARS-S-40, 244-252.",
                ""}}},
             musle);
}
}  // namespace ys
