// YakuSheds · Lo que se mide en campo y en gabinete: aforos, curva de gasto, cauces, crecidas observadas y ensayos de infiltración.
#include "../core/apoyo.h"
#include "hidro.h"
namespace ys {
namespace {
const std::string M = "Hidrología";
constexpr double G = 9.80665;
const Fuente TR55{"NRCS (1986). Urban Hydrology for Small Watersheds. Technical Release 55. USDA.", ""};
const Fuente F_ANA{"Trau, W. y Gutiérrez, R. (1979). Análisis regional de las avenidas en los ríos del Perú; coeficientes en ANA (2010), Estudio de máximas avenidas en las cuencas de la costa norte, cuadro 13.", ""};

// ---------- Aforo con correntómetro
Resultado aforo(const Datos& d, Contexto&) {
  Resultado r;
  const auto t = filas(d, "verticales", 3, {0, 1});
  const bool rev = d.op("lectura") == "revoluciones";
  const double a = rev ? d.num("a_molinete") : 0, b = rev ? d.num("b_molinete") : 1;
  const size_t n = t.size();
  Vec x, h, v(n, NaN);
  for (size_t i = 0; i < n; i++) {
    x.push_back(t[i][0]), h.push_back(t[i][1]);
    if (h[i] < 0) throw Error("dato", "La fila " + std::to_string(i + 1) + " tiene una profundidad negativa.", "verticales");
    if (i && x[i] <= x[i - 1]) throw Error("dato", "Las distancias deben crecer de una orilla a la otra.", "verticales");
    auto V = [&](double q) { return std::isnan(q) ? NaN : q == 0 ? 0 : a + b * q; };
    const double v2 = V(t[i][2]), v6 = V(t[i][3]), v8 = V(t[i][4]);
    const bool p = !std::isnan(v2) && !std::isnan(v8);
    v[i] = p && !std::isnan(v6) ? (v2 + 2 * v6 + v8) / 4 : p ? (v2 + v8) / 2 : !std::isnan(v6) ? v6 : NaN;
    if (std::isnan(v[i])) {
      if (h[i] > 0 && i && i + 1 < n) throw Error("falta_dato", "La vertical de la fila " + std::to_string(i + 1) + " necesita la velocidad a 0.6, o a 0.2 y 0.8 de la profundidad.", "verticales");
      v[i] = 0;
    }
  }
  auto& T = r.tabla("verticales", "Reparto del caudal", {{"x", "Distancia", "m"}, {"h", "Profundidad", "m"}, {"v", "Velocidad media", "m/s"}, {"a", "Área", "m²"}, {"q", "Caudal", "m³/s"}, {"p", "Parte del total", "%"}, {"f", "Fondo", "m"}});
  Vec A(n, 0), Q(n, 0);
  const bool media_seccion = d.op("calculo") == "media";
  for (size_t i = 0; i < n; i++) {
    if (media_seccion) {  // cada vertical manda en la mitad de la distancia a sus vecinas
      const double w = ((i + 1 < n ? x[i + 1] : x[i]) - (i ? x[i - 1] : x[i])) / 2;
      A[i] = h[i] * w, Q[i] = A[i] * v[i];
    } else if (i) {
      A[i] = (h[i] + h[i - 1]) / 2 * (x[i] - x[i - 1]), Q[i] = A[i] * (v[i] + v[i - 1]) / 2;
    }
  }
  const double q = suma(Q), s = suma(A), W = x.back() - x.front();
  if (!(q > 0)) throw Error("dato", "Todas las velocidades son cero.", "verticales");
  double pm = 0, mayor = 0;
  for (size_t i = 1; i < n; i++) pm += std::hypot(x[i] - x[i - 1], h[i] - h[i - 1]);
  pm += h.front() + h.back();
  for (size_t i = 0; i < n; i++) T.filas.push_back({x[i], h[i], v[i], A[i], Q[i], 100 * Q[i] / q, -h[i]}), mayor = std::max(mayor, Q[i] / q);
  r.da("q", "Caudal", "m³/s", q);
  r.da("area", "Área mojada", "m²", s);
  r.da("v", "Velocidad media", "m/s", q / s);
  r.da("ancho", "Ancho del agua", "m", W);
  r.da("h", "Profundidad media", "m", s / W);
  r.da("radio", "Radio hidráulico", "m", s / pm);
  r.da("froude", "Número de Froude", "", q / s / std::sqrt(G * s / W));
  r.da("mayor", "Parte del caudal en la vertical mayor", "%", 100 * mayor);
  if (mayor > .1) r.avisa("aviso", "Una sola vertical lleva el " + cifra(100 * mayor, 3) + " % del caudal. La OMM pide que ninguna pase del 10 %: añada verticales donde el río corre más.", "verticales");
  r.paso("Velocidad en la vertical", "v = v₀.₆;  v = (v₀.₂ + v₀.₈)/2;  v = (v₀.₂ + 2v₀.₆ + v₀.₈)/4");
  r.paso("Caudal", media_seccion ? "Q = Σ vᵢ·hᵢ·(xᵢ₊₁ − xᵢ₋₁)/2" : "Q = Σ (vᵢ + vᵢ₋₁)/2·(hᵢ + hᵢ₋₁)/2·(xᵢ − xᵢ₋₁)", "Q = " + cifra(q, 4) + " m³/s");
  r.graficos.push_back({"Sección y fondo", "verticales", "x", "lineal", {{"f", "linea"}}, {}, {}, "Profundidad"});
  r.graficos.push_back({"Velocidad media en cada vertical", "verticales", "x", "lineal", {{"v", "linea"}}, {}, {}, "Velocidad"});
  return r;
}
Resultado flotador(const Datos& d, Contexto&) {
  Resultado r;
  const Vec t = llena(d, "tiempos", 1);
  for (double x : t)
    if (!(x > 0)) throw Error("dato", "Los tiempos deben ser mayores que cero.", "tiempos");
  const auto s = filas(d, "seccion", 2);
  double A = 0;
  for (size_t i = 1; i < s.size(); i++) {
    if (s[i][0] <= s[i - 1][0]) throw Error("dato", "Las distancias deben crecer de una orilla a la otra.", "seccion");
    A += (s[i][1] + s[i - 1][1]) / 2 * (s[i][0] - s[i - 1][0]);
  }
  if (!(A > 0)) throw Error("dato", "El área de la sección sale cero.", "seccion");
  const double m = media(t), vs = d.num("distancia") / m, v = d.num("coeficiente") * vs, cv = t.size() > 1 ? desviacion(t) / m : 0;
  r.da("q", "Caudal", "m³/s", v * A);
  r.da("v_superficie", "Velocidad de la superficie", "m/s", vs);
  r.da("v", "Velocidad media", "m/s", v);
  r.da("area", "Área mojada", "m²", A);
  r.da("t", "Tiempo medio", "s", m);
  r.da("cv", "Variación entre pasadas", "%", 100 * cv);
  if (t.size() < 3) r.avisa("aviso", "Repita al menos tres veces la pasada del flotador.", "tiempos");
  if (m < 20) r.avisa("aviso", "El flotador tarda menos de 20 s: el error del cronómetro pesa. Use un tramo más largo.", "distancia");
  if (cv > .1) r.avisa("aviso", "Las pasadas se diferencian más de un 10 %. Revise si el flotador se frenó.", "tiempos");
  r.avisa("nota", "El aforo con flotador puede errar un 20 % o más. Sirve cuando no se puede entrar al río.");
  r.paso("Velocidad de la superficie", "Vs = L/t", "Vs = " + cifra(vs, 4) + " m/s");
  r.paso("Caudal", "Q = k·Vs·A", "Q = " + cifra(v * A, 4) + " m³/s");
  return r;
}
Resultado trazador(const Datos& d, Contexto&) {
  Resultado r;
  const double cb = d.num("fondo");
  double q;
  if (d.op("inyeccion") == "golpe") {
    const auto t = filas(d, "curva", 4);
    Vec x, c;
    for (auto& f : t) {
      if (!x.empty() && f[0] <= x.back()) throw Error("dato", "El tiempo debe crecer fila a fila.", "curva");
      x.push_back(f[0]), c.push_back(f[1] - cb);
    }
    auto& T = r.tabla("nube", "Paso del trazador", {{"t", "Tiempo", "s"}, {"c", "Concentración sobre el fondo", "mg/L"}});
    for (size_t i = 0; i < x.size(); i++) T.filas.push_back({x[i], c[i]});
    const double I = trapecio(c, x), mx = *std::max_element(c.begin(), c.end());
    if (!(I > 0)) throw Error("dato", "La concentración no pasa de la del fondo.", "curva");
    Vec xc;
    for (size_t i = 0; i < x.size(); i++) xc.push_back(x[i] * c[i]);
    q = d.num("masa") * 1000 / I / 1000;  // g → mg; mg/L = g/m³
    r.da("q", "Caudal", "m³/s", q);
    r.da("integral", "Área bajo la curva", "mg·s/L", I);
    r.da("t_medio", "Tiempo medio de paso", "s", trapecio(xc, x) / I);
    r.da("pico", "Concentración mayor sobre el fondo", "mg/L", mx);
    if (c.back() > .05 * mx || c.front() > .05 * mx) r.avisa("aviso", "La curva no vuelve al fondo: falta parte del trazador y el caudal sale de más.", "curva");
    r.paso("Caudal", "Q = M/∫(C − C₀)dt", "Q = " + cifra(q, 4) + " m³/s");
    r.graficos.push_back({"Paso del trazador", "nube", "t", "lineal", {{"c", "linea"}}, {}, {}, "Concentración"});
  } else {
    const double c1 = d.num("concentrada"), c2 = d.num("meseta"), q1 = d.num("dosis") / 1000;
    if (c2 <= cb) throw Error("dato", "La concentración de la meseta debe pasar de la del fondo.", "meseta");
    if (c1 <= c2) throw Error("dato", "La solución debe estar más concentrada que el río.", "concentrada");
    q = q1 * (c1 - c2) / (c2 - cb);
    r.da("q", "Caudal", "m³/s", q);
    r.da("dilucion", "Dilución", "", q / q1);
    r.paso("Caudal", "Q = q·(C₁ − C₂)/(C₂ − C₀)", "Q = " + cifra(q, 4) + " m³/s");
  }
  return r;
}
// ---------- Curva de gasto
Resultado curva_gasto(const Datos& d, Contexto&) {
  Resultado r;
  auto t = filas(d, "aforos", 4);
  std::sort(t.begin(), t.end());
  Vec h, q;
  for (auto& f : t) {
    if (!(f[1] > 0)) throw Error("dato", "Los caudales deben ser mayores que cero.", "aforos");
    h.push_back(f[0]), q.push_back(f[1]);
  }
  Vec lq;
  for (double x : q) lq.push_back(std::log(x));
  auto ajusta = [&](double h0) {
    Vec lh;
    for (double x : h) lh.push_back(std::log(x - h0));
    return recta(lh, lq);
  };
  auto error = [&](double h0) {
    const Recta l = ajusta(h0);
    double e = 0;
    for (size_t i = 0; i < h.size(); i++) e += std::pow(lq[i] - l.a - l.b * std::log(h[i] - h0), 2);
    return e;
  };
  double h0;
  const double paso = h.back() - h.front();
  if (!(paso > 0)) throw Error("dato", "Todos los aforos tienen el mismo nivel.", "aforos");
  if (d.op("cero") == "dado") {
    h0 = d.num("h0");
    if (h0 >= h[0]) throw Error("dato", "El nivel de caudal cero debe quedar por debajo del menor nivel aforado (" + cifra(h[0]) + " m).", "h0");
  } else {  // se busca por tramos y se afina
    double mejor = INF, c = h[0];
    const int N = 400;
    auto en = [&](int i) { return h[0] - paso * 3 * std::pow((double)i / N, 3) - 1e-4 * paso; };
    int k = 0;
    for (int i = 0; i <= N; i++)
      if (const double e = error(en(i)); e < mejor) mejor = e, c = en(i), k = i;
    h0 = minimo1d(error, en(std::min(N, k + 1)), en(std::max(0, k - 1)));
    if (error(h0) > mejor) h0 = c;
    if (k == 0 || k == N) r.avisa("aviso", "El nivel de caudal cero no queda bien definido con estos aforos. Mídalo en el campo y escríbalo.", "cero");
  }
  const Recta l = ajusta(h0);
  const double a = std::exp(l.a), b = l.b;
  double e = 0, v = 0, mq = media(q);
  auto& T = r.tabla("aforos", "Aforos y curva", {{"h", "Nivel", "m"}, {"q", "Aforado", "m³/s"}, {"c", "Curva", "m³/s"}, {"d", "Diferencia", "%"}});
  double peor = 0;
  for (size_t i = 0; i < h.size(); i++) {
    const double c = a * std::pow(h[i] - h0, b), p = 100 * (q[i] - c) / c;
    T.filas.push_back({h[i], q[i], c, p});
    e += (q[i] - c) * (q[i] - c), v += (q[i] - mq) * (q[i] - mq), peor = std::max(peor, std::fabs(p));
  }
  const double se = 100 * std::sqrt(error(h0) / (h.size() - 2));
  auto& C = r.tabla("curva", "Curva de gasto", {{"h", "Nivel", "m"}, {"q", "Caudal", "m³/s"}});
  const double hm = std::max(h.back(), d.num("hasta", h.back()));
  for (int i = 0; i <= 40; i++) {
    const double x = h[0] + (hm - h[0]) * i / 40;
    C.filas.push_back({x, a * std::pow(x - h0, b)});
  }
  r.da("a", "Coeficiente a", "", a);
  r.da("b", "Exponente b", "", b);
  r.da("h0", "Nivel de caudal cero", "m", h0);
  r.da("r2", "R² en caudales", "", 1 - e / v);
  r.da("error", "Error típico", "%", se);
  r.da("peor", "Mayor diferencia", "%", peor);
  if (d.tiene("hasta")) {
    r.da("q_hasta", "Caudal al nivel pedido", "m³/s", a * std::pow(hm - h0, b));
    if (hm > h.back() + .1 * paso) r.avisa("aviso", "El nivel pedido pasa del mayor aforo. Más allá la curva es una suposición: compruébela con la sección y Manning.", "hasta");
  }
  if (h.size() < 10) r.avisa("nota", "Con menos de 10 aforos la curva es provisional.", "aforos");
  if (b < 1.2 || b > 3.5) r.avisa("aviso", "El exponente queda fuera de lo habitual en ríos (1.2 a 3.5). Revise los aforos o si la sección cambia de forma.", "aforos");
  r.paso("Curva de gasto", "Q = a·(h − h₀)ᵇ", "Q = " + cifra(a, 4) + "·(h − " + cifra(h0, 4) + ")^" + cifra(b, 4));
  r.graficos.push_back({"Aforos y curva", "aforos", "h", "lineal", {{"q", "puntos"}, {"c", "linea"}}, {}, {}, "Caudal"});
  return r;
}

// ---------- Nivel normal, crítico, velocidad y Froude en un cauce
struct Seccion {
  double b = 0, z1 = 0, z2 = 0;
  Vec x, y;  // sección del terreno
  void geo(double h, double& A, double& P, double& T) const {
    A = P = T = 0;
    if (x.empty()) {
      A = h * (b + h * (z1 + z2) / 2), P = b + h * (std::sqrt(1 + z1 * z1) + std::sqrt(1 + z2 * z2)), T = b + h * (z1 + z2);
      return;
    }
    const double W = *std::min_element(y.begin(), y.end()) + h;
    for (size_t i = 1; i < x.size(); i++) {
      double x1 = x[i - 1], y1 = y[i - 1], x2 = x[i], y2 = y[i];
      if (y1 >= W && y2 >= W) continue;
      if (y1 > W) x1 += (x2 - x1) * (y1 - W) / (y1 - y2), y1 = W;
      if (y2 > W) x2 -= (x2 - x1) * (y2 - W) / (y2 - y1), y2 = W;
      A += (x2 - x1) * ((W - y1) + (W - y2)) / 2, P += std::hypot(x2 - x1, y2 - y1), T += x2 - x1;
    }
  }
  double tope() const { return x.empty() ? 1e3 : std::min(y.front(), y.back()) - *std::min_element(y.begin(), y.end()); }
};
Resultado manning(const Datos& d, Contexto&) {
  Resultado r;
  Seccion s;
  if (d.op("forma") == "trapecio") {
    s.b = d.num("base"), s.z1 = d.num("z_izquierda"), s.z2 = d.num("z_derecha");
    if (s.b + s.z1 + s.z2 <= 0) throw Error("dato", "La sección no tiene ancho.", "base");
  } else
    for (auto& f : filas(d, "seccion", 3)) {
      if (!s.x.empty() && f[0] < s.x.back()) throw Error("dato", "Las distancias deben crecer.", "seccion");
      s.x.push_back(f[0]), s.y.push_back(f[1]);
    }
  const double S = d.num("pendiente") / 100, n = d.num("rugosidad");
  double A, P, T;
  auto q_de = [&](double h) {
    s.geo(h, A, P, T);
    return A > 0 ? A * std::pow(A / P, 2. / 3) * std::sqrt(S) / n : 0;
  };
  const double tope = s.tope();
  double h, q;
  if (d.op("busca") == "caudal") {
    h = d.num("nivel");
    if (h > tope) throw Error("dato", "El nivel pasa la orilla más baja de la sección (" + cifra(tope) + " m sobre el fondo).", "nivel");
    q = q_de(h);
  } else {
    q = d.num("caudal");
    if (q_de(tope) < q) throw Error("sin_solucion", "El caudal no cabe en la sección: se desborda con " + cifra(q_de(tope), 4) + " m³/s. Alargue la sección.", "caudal");
    h = raiz([&](double y) { return q_de(y) - q; }, 1e-9, tope);
  }
  q_de(h);
  const double v = q / A, R = A / P, Fr = v / std::sqrt(G * A / T), a = A, t = T;
  double yc = NaN;
  auto crit = [&](double y) {
    s.geo(y, A, P, T);
    return q * q * T / (G * A * A * A) - 1;
  };
  if (crit(tope) < 0) yc = raiz(crit, 1e-6 * tope, tope);
  r.da("nivel", "Profundidad del agua", "m", h);
  r.da("q", "Caudal", "m³/s", q);
  r.da("v", "Velocidad media", "m/s", v);
  r.da("froude", "Número de Froude", "", Fr);
  if (!std::isnan(yc)) r.da("critica", "Profundidad crítica", "m", yc);
  r.da("area", "Área mojada", "m²", a);
  r.da("ancho", "Ancho del agua", "m", t);
  r.da("radio", "Radio hidráulico", "m", R);
  r.da("energia", "Energía específica", "m", h + v * v / 2 / G);
  r.da("tension", "Tensión en el fondo", "N/m²", 1000 * G * R * S);
  r.avisa("nota", Fr < 1 ? "Flujo subcrítico: el río va lento y profundo para su ancho." : "Flujo supercrítico: el río va rápido y poco profundo.");
  if (Fr > .8 && Fr < 1.2) r.avisa("aviso", "El flujo está cerca del crítico: el nivel puede oscilar.");
  if (v > 5) r.avisa("aviso", "La velocidad pasa de 5 m/s. En ríos de montaña suele indicar una rugosidad demasiado baja.", "rugosidad");
  auto& C = r.tabla("curva", "Caudal según el nivel", {{"h", "Profundidad", "m"}, {"q", "Caudal", "m³/s"}, {"v", "Velocidad", "m/s"}});
  const double hm = std::min(tope, 1.5 * h);
  for (int i = 1; i <= 30; i++) {
    const double y = hm * i / 30, qq = q_de(y);
    C.filas.push_back({y, qq, A > 0 ? qq / A : 0});
  }
  r.paso("Manning", "Q = A·R^(2/3)·S^(1/2)/n", "Q = " + cifra(a, 4) + "·" + cifra(R, 4) + "^(2/3)·" + cifra(S, 4) + "^(1/2)/" + cifra(n, 4) + " = " + cifra(q, 4) + " m³/s");
  r.paso("Froude", "Fr = V/√(g·A/T)", "Fr = " + cifra(Fr, 3));
  r.paso("Profundidad crítica", "Q²·T/(g·A³) = 1");
  r.graficos.push_back({"Caudal según la profundidad", "curva", "h", "lineal", {{"q", "linea"}}, {}, {}, "Caudal"});
  return r;
}
// ---------- Tiempo de concentración por recorridos
Resultado recorridos(const Datos& d, Contexto&) {
  Resultado r;
  auto& T = r.tabla("tramos", "Tiempo de cada tramo", {{"l", "Longitud", "m"}, {"v", "Velocidad", "m/s"}, {"t", "Tiempo", "min"}});
  double tt = 0;
  auto pon = [&](const std::string& n, double L, double h) { T.filas.push_back({L, L / h / 3600, 60 * h}), T.rotulos.push_back(n), tt += h; };
  const double L1 = d.num("l_lamina");
  if (L1 > 0) {
    pon("Lámina sobre la ladera", L1, .09127 * std::pow(d.num("n_lamina") * L1, .8) / (std::sqrt(d.num("p2")) * std::pow(d.num("s_lamina") / 100, .4)));
    if (L1 > 100) r.avisa("aviso", "El flujo en lámina rara vez pasa de 30 a 100 m: después el agua se junta. Acorte ese tramo.", "l_lamina");
  }
  if (const double L = d.num("l_concentrado"); L > 0) pon("Flujo concentrado", L, L / 3600 / ((d.op("superficie") == "tierra" ? 4.9178 : 6.1961) * std::sqrt(d.num("s_concentrado") / 100)));
  int k = 0;
  for (auto& f : d.tabla("cauces")) {
    if (std::all_of(f.begin(), f.end(), [](double x) { return std::isnan(x); })) continue;
    for (double x : f)
      if (!(x > 0)) throw Error("dato", "Cada tramo de cauce necesita longitud, pendiente, n y radio hidráulico mayores que cero.", "cauces");
    pon("Cauce, tramo " + std::to_string(++k), f[0], f[0] / 3600 / (std::pow(f[3], 2. / 3) * std::sqrt(f[1] / 100) / f[2]));
  }
  if (!(tt > 0)) throw Error("dato", "Ponga al menos un tramo.", "l_lamina");
  r.da("tc", "Tiempo de concentración", "h", tt);
  r.da("tc_min", "Tiempo de concentración", "min", 60 * tt);
  r.da("retardo", "Retardo, 0.6·Tc", "h", .6 * tt);
  if (tt < .1) r.avisa("nota", "TR-55 usa como mínimo 0.1 h.");
  r.paso("Lámina", "T = 0.0913·(n·L)^0.8/(P₂^0.5·S^0.4)");
  r.paso("Flujo concentrado", "V = 4.918·√S en tierra;  6.196·√S en pavimento");
  r.paso("Cauce", "V = R^(2/3)·S^(1/2)/n");
  return r;
}
// ---------- Pendiente media desde un plano de curvas de nivel
Resultado pendiente_cuenca(const Datos& d, Contexto&) {
  Resultado r;
  const double D = d.num("equidistancia") / 1000;
  double s;
  if (d.op("metodo") == "alvord") {
    const Vec l = llena(d, "curvas", 1);
    const double Lt = suma(l), A = d.num("area");
    s = D * Lt / A;
    r.da("pendiente", "Pendiente media de la cuenca", "%", 100 * s);
    r.da("largo_curvas", "Longitud de las curvas de nivel", "km", Lt);
    r.paso("Alvord", "S = D·ΣL/A", "S = " + cifra(D, 4) + "·" + cifra(Lt, 5) + "/" + cifra(A, 5) + " = " + cifra(s, 4));
  } else {
    const double sx = d.ent("cortes_x") * D / d.num("largo_x"), sy = d.ent("cortes_y") * D / d.num("largo_y"), N = d.ent("cortes_x") + d.ent("cortes_y"), L = d.num("largo_x") + d.num("largo_y");
    s = 1.57 * N * D / L;
    r.da("pendiente", "Pendiente media de la cuenca", "%", 100 * s);
    r.da("sx", "Pendiente en la dirección x", "%", 100 * sx);
    r.da("sy", "Pendiente en la dirección y", "%", 100 * sy);
    r.da("aritmetica", "Media aritmética de las dos", "%", 50 * (sx + sy));
    r.da("geometrica", "Media geométrica de las dos", "%", 100 * std::sqrt(sx * sy));
    r.paso("Horton", "S = 1.57·N·D/L", "S = " + cifra(s, 4));
  }
  r.da("grados", "En grados", "°", std::atan(s) * 180 / PI);
  return r;
}

// ---------- Muskingum: K y X desde dos hidrogramas
Resultado muskingum_k(const Datos& d, Contexto&) {
  Resultado r;
  const double dt = d.num("dt");
  Vec I, O;
  for (auto& f : filas(d, "hidrogramas", 5)) I.push_back(f[0]), O.push_back(f[1]);
  const size_t n = I.size();
  Vec S(n, 0);
  for (size_t i = 1; i < n; i++) S[i] = S[i - 1] + dt * ((I[i] + I[i - 1]) / 2 - (O[i] + O[i - 1]) / 2);  // (m³/s)·h
  const double vi = trapecio(I, [&] { Vec t; for (size_t i = 0; i < n; i++) t.push_back(i * dt); return t; }()), vo = vi - S[n - 1];
  // 1. Almacén contra caudales: S = c + K·X·I + K·(1 − X)·O
  std::vector<Vec> X3;
  for (size_t i = 0; i < n; i++) X3.push_back({1, I[i], O[i]});
  const Vec b = minimos_cuadrados(X3, S);
  const double K1 = b[1] + b[2], x1 = b[1] / K1;
  // 2. Los que mejor repiten la salida al transitar
  auto transita = [&](double K, double X) {
    const double D = K - K * X + dt / 2, c0 = (dt / 2 - K * X) / D, c1 = (dt / 2 + K * X) / D, c2 = (K - K * X - dt / 2) / D;
    Vec q{O[0]};
    for (size_t j = 1; j < n; j++) q.push_back(c0 * I[j] + c1 * I[j - 1] + c2 * q[j - 1]);
    return q;
  };
  auto error = [&](double K, double X) {
    const Vec q = transita(K, X);
    double e = 0;
    for (size_t i = 0; i < n; i++) e += (q[i] - O[i]) * (q[i] - O[i]);
    return e;
  };
  auto F = [&](const Vec& p) { return p[1] < 0 || p[1] > .5 || p[0] < -7 || p[0] > 12 ? 1e300 : error(std::exp(p[0]), p[1]); };
  double mejor = INF;
  Vec p;
  for (double lk = std::log(dt / 4); lk < std::log(n * dt); lk += .1)
    for (double x = 0; x <= .501; x += .05)
      if (const double e = F({lk, std::min(x, .5)}); e < mejor) mejor = e, p = {lk, std::min(x, .5)};
  Vec q = simplex(F, {p[0], std::clamp(p[1], .01, .49)}, {.05, .02});
  if (F(q) < mejor) p = q;
  const double K = std::exp(p[0]), X = p[1];
  const Vec c = transita(K, X);
  const Bondad g = bondad(O, c);
  r.da("K", "Tiempo de tránsito K", "h", K);
  r.da("X", "Factor de peso X", "", X);
  r.da("nse", "NSE de la salida", "", g.nse);
  r.da("K_almacen", "K por la recta del almacén", "h", K1);
  r.da("X_almacen", "X por la recta del almacén", "", x1);
  r.da("volumen", "Volumen que sale respecto al que entra", "%", 100 * vo / vi);
  auto& T = r.tabla("transito", "Entrada, salida medida y calculada", {{"t", "Tiempo", "h"}, {"i", "Entrada", "m³/s"}, {"o", "Salida medida", "m³/s"}, {"c", "Salida calculada", "m³/s"}, {"s", "Almacén", "m³/s·h"}, {"w", "X·I + (1 − X)·O", "m³/s"}});
  for (size_t i = 0; i < n; i++) T.filas.push_back({i * dt, I[i], O[i], c[i], S[i], X * I[i] + (1 - X) * O[i]});
  if (std::fabs(vo / vi - 1) > .05) r.avisa("aviso", "Entra y sale distinto volumen (" + cifra(100 * vo / vi, 3) + " %). Hay aportes o pérdidas en el tramo, o el registro está cortado: K y X quedan sesgados.", "hidrogramas");
  if (dt > K || dt < 2 * K * X) r.avisa("aviso", "Con este K y este X conviene un intervalo entre " + cifra(2 * K * X, 3) + " y " + cifra(std::min(K, 2 * K * (1 - X)), 3) + " h.", "dt");
  if (X < .005 || X > .495) r.avisa("aviso", "X queda en el borde de lo posible. Revise los hidrogramas.", "hidrogramas");
  r.paso("Almacén", "S₂ = S₁ + Δt·[(I₁ + I₂)/2 − (O₁ + O₂)/2];  S = K·[X·I + (1 − X)·O]");
  r.paso("Ajuste", "Mínimo de Σ(O − Ocalculada)² con O₂ = C₀I₂ + C₁I₁ + C₂O₁", "K = " + cifra(K, 4) + " h, X = " + cifra(X, 3));
  r.graficos.push_back({"Tránsito", "transito", "t", "lineal", {{"i", "linea"}, {"o", "puntos"}, {"c", "linea"}}, {}, {}, "Caudal"});
  r.graficos.push_back({"Almacén según el caudal ponderado", "transito", "w", "lineal", {{"s", "linea"}}, {}, {}, "Almacén"});
  return r;
}
// ---------- Curva del embalse: nivel, volumen y descarga
Resultado curva_embalse(const Datos& d, Contexto&) {
  Resultado r;
  auto t = filas(d, "niveles", 2);
  const bool area = d.op("dato") == "area";
  Vec z, V{};
  for (size_t i = 0; i < t.size(); i++) {
    if (i && (t[i][0] <= t[i - 1][0] || t[i][1] < t[i - 1][1])) throw Error("dato", "La cota y el " + std::string(area ? "área" : "volumen") + " deben crecer fila a fila.", "niveles");
    z.push_back(t[i][0]);
    if (!area) V.push_back(t[i][1]);
    else if (!i) V.push_back(0);
    else {  // tronco de pirámide entre dos curvas
      const double a = t[i - 1][1], b = t[i][1];
      V.push_back(V.back() + (z[i] - z[i - 1]) / 3 * (a + b + std::sqrt(a * b)) * (1e4 / 1e6));  // ha·m → hm³
    }
  }
  const double c0 = d.num("cresta"), L = d.num("largo"), C = d.num("c_vertedero"), dz = d.num("paso");
  const bool ori = d.op("orificio") == "si";
  const double zo = ori ? d.num("cota_orificio") : 0, ao = ori ? d.num("area_orificio") : 0, co = ori ? d.num("c_orificio") : 0;
  if (c0 < z.front() || c0 >= z.back()) throw Error("dato", "La cresta debe quedar entre la menor y la mayor cota de la tabla.", "cresta");
  auto& T = r.tabla("curva", "Curva del embalse", {{"h", "Cota", "m"}, {"v", "Volumen", "hm³"}, {"q", "Descarga", "m³/s"}, {"qv", "Por el vertedero", "m³/s"}, {"qo", "Por el orificio", "m³/s"}});
  const int N = (int)std::ceil((z.back() - z.front()) / dz - 1e-9);
  if (N > 2000) throw Error("dato", "El paso es demasiado pequeño para esa altura.", "paso");
  double q = 0;
  for (int i = 0; i <= N; i++) {
    const double h = std::min(z.back(), z.front() + i * dz), qv = h > c0 ? C * L * std::pow(h - c0, 1.5) : 0, qo = ori && h > zo ? co * ao * std::sqrt(2 * G * (h - zo)) : 0;
    T.filas.push_back({h, interpola(h, z, V), q = qv + qo, qv, qo});
  }
  r.da("volumen", "Volumen hasta la cresta", "hm³", interpola(c0, z, V));
  r.da("total", "Volumen hasta la mayor cota", "hm³", V.back());
  r.da("regula", "Volumen sobre la cresta", "hm³", V.back() - interpola(c0, z, V));
  r.da("q", "Descarga a la mayor cota", "m³/s", q);
  r.paso("Vertedero", "Q = C·L·(h − cresta)^1.5");
  if (ori) r.paso("Orificio", "Q = Cd·A·√(2g(h − eje))");
  if (area) r.paso("Volumen", "ΔV = Δz/3·(A₁ + A₂ + √(A₁A₂))");
  r.avisa("nota", "Copie la cota, el volumen y la descarga en Tránsito en un embalse.");
  if (ori) r.avisa("nota", "El orificio se calcula lleno y con descarga libre. Cerca de su eje la fórmula da de más.");
  r.graficos.push_back({"Volumen", "curva", "h", "lineal", {{"v", "linea"}}, {}, {}, "Volumen"});
  r.graficos.push_back({"Descarga", "curva", "h", "lineal", {{"q", "linea"}}, {}, {}, "Descarga"});
  return r;
}
// ---------- Mac Math y Creager
const double MM1[] = {.08, .12, .16, .22, .30}, MM2[] = {.08, .12, .16, .22, .30}, MM3[] = {.04, .06, .06, .10, .15};
Resultado mac_math(const Datos& d, Contexto&) {
  Resultado r;
  r.avisa("nota", "Referencial: los coeficientes se tomaron de una fuente secundaria. Cotéjelos con la publicación antes de usarlos en un estudio.");
  double C;
  if (d.op("coeficiente") == "tabla") {
    auto k = [&](const char* c, const double* v) { return v[d.op(c)[0] - 'a']; };
    const double a = k("cobertura", MM1), b = k("textura", MM2), c = k("relieve", MM3);
    C = a + b + c;
    r.paso("Coeficiente", "C = C₁ + C₂ + C₃", "C = " + cifra(a) + " + " + cifra(b) + " + " + cifra(c) + " = " + cifra(C));
  } else
    C = d.num("c");
  const double A = d.num("area"), S = d.num("pendiente") / 100, I = d.num("intensidad"), q = .009152 * C * I * std::pow(A, .8) * std::pow(S, .2);
  r.da("q", "Caudal máximo", "m³/s", q);
  r.da("c", "Coeficiente C", "", C);
  r.paso("Mac Math", "Q = 0.00915·C·I·A^0.8·S^0.2, con A en ha y S en m/m", "Q = " + cifra(q, 4) + " m³/s");
  if (A > 1000) r.avisa("aviso", "Mac Math se usa en cuencas agrícolas pequeñas. Con " + cifra(A / 100, 3) + " km² prefiera una crecida con hidrograma unitario.", "area");
  return r;
}
Resultado creager(const Datos& d, Contexto&) {
  static const double K[7][4] = {{1.01, 4.37, 1.02, .04}, {.10, 1.28, 1.02, .04}, {.27, 1.48, 1.02, .04}, {.09, .36, 1.24, .04}, {.11, .26, 1.24, .04}, {.18, .31, 1.24, .04}, {.22, .37, 1.24, .04}};
  Resultado r;
  r.avisa("nota", "Referencial: los coeficientes se tomaron de una fuente secundaria. Cotéjelos con la publicación antes de usarlos en un estudio.");
  const double* k = K[d.op("region")[1] - '1'];
  const double A = d.num("area");
  auto Q = [&](double T) { return (k[0] + k[1]) * std::log10(T) * std::pow(A, k[2] * std::pow(A, -k[3])); };
  const double T = d.num("periodo"), q = Q(T);
  r.da("q", "Caudal máximo", "m³/s", q);
  r.da("especifico", "Por km²", "m³/s/km²", q / A);
  auto& t = r.tabla("periodos", "Caudal por periodo", {{"t", "Periodo", "años"}, {"q", "Caudal máximo", "m³/s"}});
  for (double x : {2., 5., 10., 25., 50., 100., 200., 500., 1000.}) t.filas.push_back({x, Q(x)});
  r.paso("Creager para el Perú", "Q = (C₁ + C₂)·log₁₀T·A^(m·A^−n)", "Q = (" + cifra(k[0]) + " + " + cifra(k[1]) + ")·" + cifra(std::log10(T), 4) + "·" + cifra(A) + "^" + cifra(k[2] * std::pow(A, -k[3]), 4) + " = " + cifra(q, 4) + " m³/s");
  r.avisa("aviso", "Es una envolvente por región, no el caudal de su río. Úsela para comparar órdenes de magnitud.");
  r.graficos.push_back({"Caudal por periodo", "periodos", "t", "log", {{"q", "linea"}}});
  return r;
}

// ---------- Hidrograma unitario desde una crecida medida
// Mínimos cuadrados con x ≥ 0 (Lawson y Hanson, 1974)
Vec no_negativos(const std::vector<Vec>& A, const Vec& b) {
  const size_t n = A[0].size(), m = A.size();
  Vec x(n, 0);
  std::vector<bool> P(n, false);
  for (int vuelta = 0; vuelta < 3 * (int)n + 10; vuelta++) {
    Vec w(n, 0), e(b);
    for (size_t i = 0; i < m; i++)
      for (size_t j = 0; j < n; j++) e[i] -= A[i][j] * x[j];
    for (size_t j = 0; j < n; j++)
      for (size_t i = 0; i < m; i++) w[j] += A[i][j] * e[i];
    int k = -1;
    double mx = 1e-10;
    for (size_t j = 0; j < n; j++)
      if (!P[j] && w[j] > mx) mx = w[j], k = j;
    if (k < 0) break;
    P[k] = true;
    for (int z = 0; z < 3 * (int)n + 10; z++) {
      std::vector<size_t> id;
      for (size_t j = 0; j < n; j++)
        if (P[j]) id.push_back(j);
      std::vector<Vec> B;
      for (size_t i = 0; i < m; i++) {
        Vec f;
        for (size_t j : id) f.push_back(A[i][j]);
        B.push_back(f);
      }
      const Vec s = minimos_cuadrados(B, b);
      double al = 1;
      for (size_t q = 0; q < id.size(); q++)
        if (s[q] <= 0) al = std::min(al, x[id[q]] / (x[id[q]] - s[q]));
      if (al == 1 && std::all_of(s.begin(), s.end(), [](double v) { return v > 0; })) {
        std::fill(x.begin(), x.end(), 0);
        for (size_t q = 0; q < id.size(); q++) x[id[q]] = s[q];
        break;
      }
      for (size_t q = 0; q < id.size(); q++) {
        x[id[q]] += al * (s[q] - x[id[q]]);
        if (x[id[q]] <= 1e-14) x[id[q]] = 0, P[id[q]] = false;
      }
    }
  }
  return x;
}
Resultado hu_medido(const Datos& d, Contexto&) {
  Resultado r;
  Vec p = llena(d, "exceso", 1), q = llena(d, "directo", 3);
  while (p.size() > 1 && p.back() == 0) p.pop_back();
  if (!(p[0] > 0)) throw Error("dato", "La primera lluvia efectiva debe ser mayor que cero.", "exceso");
  if (q.size() < p.size() + 1) throw Error("pocos_datos", "La crecida debe tener más valores que la lluvia efectiva.", "directo");
  const size_t n = q.size() - p.size() + 1;
  const double D = d.num("dt") / 60, A = d.num("area");
  std::vector<Vec> Z(q.size(), Vec(n, 0));
  for (size_t i = 0; i < q.size(); i++)
    for (size_t j = 0; j < n; j++)
      if (i >= j && i - j < p.size()) Z[i][j] = p[i - j];
  Vec u = no_negativos(Z, q);
  const double lamina_u = suma(u) * D * 3600 / (A * 1000), lp = suma(p), lq = suma(q) * D * 3600 / (A * 1000);
  const Vec c = convolucion(u, p);
  auto& T = r.tabla("hu", "Hidrograma unitario", {{"t", "Tiempo", "h"}, {"u", "Hidrograma unitario de 1 mm", "m³/s/mm"}, {"q", "Crecida medida", "m³/s"}, {"c", "Crecida vuelta a calcular", "m³/s"}});
  size_t k = 0;
  for (size_t i = 0; i < q.size(); i++) {
    T.filas.push_back({(i + 1) * D, i < n ? u[i] : 0, q[i], c[i]});
    if (i < n && u[i] > u[k]) k = i;
  }
  const Bondad g = bondad(q, Vec(c.begin(), c.begin() + q.size()));
  r.da("qp", "Punta del hidrograma unitario", "m³/s/mm", u[k]);
  r.da("tp", "Hora de la punta", "h", (k + 1) * D);
  r.da("lamina", "Lámina que encierra", "mm", lamina_u);
  r.da("lluvia", "Lluvia efectiva", "mm", lp);
  r.da("escorrentia", "Lámina de la crecida", "mm", lq);
  r.da("nse", "NSE de la crecida vuelta a calcular", "", g.nse);
  if (std::fabs(lq / lp - 1) > .05) r.avisa("aviso", "La lluvia efectiva suma " + cifra(lp, 4) + " mm y la crecida, " + cifra(lq, 4) + " mm. Deben ser iguales: revise la separación del caudal base o las pérdidas.", "exceso");
  r.paso("Sistema", "Qₙ = Σ Pₘ·Uₙ₋ₘ₊₁", std::to_string(q.size()) + " ecuaciones y " + std::to_string(n) + " ordenadas, por mínimos cuadrados sin valores negativos");
  r.graficos.push_back({"Hidrograma unitario", "hu", "t", "lineal", {{"u", "linea"}}, {}, {}, "Caudal por mm"});
  r.graficos.push_back({"Crecida medida y calculada", "hu", "t", "lineal", {{"q", "puntos"}, {"c", "linea"}}, {}, {}, "Caudal"});
  return r;
}
Resultado curva_s(const Datos& d, Contexto&) {
  Resultado r;
  const Vec u = llena(d, "hu", 3);
  const double D = d.num("dt") / 60, N = d.num("nueva"), A = d.num("area");
  // La curva S vale Σu a cada múltiplo de D; entre medias, en línea recta. El primer valor de la lista es el de la hora D
  Vec t{0}, S{0};
  for (size_t i = 0; i < u.size(); i++) t.push_back((i + 1) * D), S.push_back(S.back() + u[i]);
  auto s = [&](double x) { return x <= 0 ? 0 : x >= t.back() ? S.back() : interpola(x, t, S); };
  const int n = (int)std::ceil((t.back() + N) / D - 1e-9);
  auto& T = r.tabla("hu", "Hidrogramas unitarios y curva S", {{"t", "Tiempo", "h"}, {"u", "De " + cifra(D) + " h", "m³/s/mm"}, {"n", "De " + cifra(N) + " h", "m³/s/mm"}, {"s", "Curva S", "m³/s/mm"}, {"d", "Curva S desplazada", "m³/s/mm"}});
  double mx = 0, tm = 0, v = 0;
  for (int i = 1; i <= n; i++) {
    const double x = i * D, a = s(x), b = s(x - N), w = (a - b) * D / N;
    T.filas.push_back({x, i <= (int)u.size() ? u[i - 1] : 0, w, a, b});
    v += w;
    if (w > mx) mx = w, tm = x;
  }
  r.da("qp", "Punta del hidrograma nuevo", "m³/s/mm", mx);
  r.da("tp", "Hora de la punta", "h", tm);
  r.da("qp_antes", "Punta del hidrograma de partida", "m³/s/mm", *std::max_element(u.begin(), u.end()));
  r.da("lamina", "Lámina que encierra el nuevo", "mm", v * D * 3600 / (A * 1000));
  const double l0 = suma(u) * D * 3600 / (A * 1000);
  r.da("lamina_antes", "Lámina que encierra el de partida", "mm", l0);
  if (std::fabs(l0 - 1) > .03) r.avisa("aviso", "El hidrograma de partida encierra " + cifra(l0, 4) + " mm y debería ser 1 mm. Revise el área o las ordenadas.", "hu");
  r.paso("Curva S", "S(t) = Σ U(t − i·D)");
  r.paso("Cambio de duración", "U′(t) = D/D′·[S(t) − S(t − D′)]");
  r.graficos.push_back({"Hidrogramas unitarios", "hu", "t", "lineal", {{"u", "linea"}, {"n", "linea"}}, {}, {}, "Caudal por mm"});
  r.graficos.push_back({"Curva S", "hu", "t", "lineal", {{"s", "linea"}, {"d", "linea"}}, {}, {}, "Caudal por mm"});
  return r;
}
// ---------- Separar una crecida
Resultado separar(const Datos& d, Contexto&) {
  Resultado r;
  const auto f = filas(d, "crecida", 4);
  Vec t, q;
  for (auto& x : f) {
    if (!t.empty() && x[0] <= t.back()) throw Error("dato", "El tiempo debe crecer fila a fila.", "crecida");
    if (x[1] < 0) throw Error("dato", "Hay un caudal negativo.", "crecida");
    t.push_back(x[0]), q.push_back(x[1]);
  }
  const double A = d.num("area");
  const size_t n = t.size(), kp = std::max_element(q.begin(), q.end()) - q.begin();
  size_t i0 = 0;
  for (size_t i = 0; i <= kp; i++)
    if (q[i] <= q[i0]) i0 = i;
  if (d.tiene("inicio_crecida")) i0 = std::min<size_t>(n - 1, std::lower_bound(t.begin(), t.end(), d.num("inicio_crecida") - 1e-9) - t.begin());
  const std::string m = d.op("metodo");
  double tf = d.tiene("fin_crecida") ? d.num("fin_crecida") : t[kp] + 24 * .827 * std::pow(A, .2);
  size_t i1 = std::min<size_t>(n - 1, std::lower_bound(t.begin(), t.end(), tf - 1e-9) - t.begin());
  if (m == "constante") {  // recta horizontal: la crecida acaba cuando el río vuelve al caudal de partida
    for (i1 = kp; i1 + 1 < n && q[i1] > q[i0];) i1++;
  }
  if (i1 <= i0 + 1 || i0 >= kp) throw Error("dato", "La crecida no tiene subida o termina antes de la punta. Revise los tiempos de inicio y fin.", "crecida");
  Vec b(q);
  // Con pendiente antes de la punta: el caudal base sigue bajando hasta la punta y luego sube al punto final
  const double pend = i0 ? (q[i0] - q[0]) / (t[i0] - t[0]) : 0, bp = std::max(0.0, q[i0] + std::min(0.0, pend) * (t[kp] - t[i0]));
  for (size_t i = i0; i <= i1; i++) {
    const double x = (t[i] - t[i0]) / (t[i1] - t[i0]);
    b[i] = m == "constante" ? q[i0] : m == "recta" ? q[i0] + x * (q[i1] - q[i0]) : t[i] <= t[kp] ? q[i0] + (bp - q[i0]) * (t[i] - t[i0]) / (t[kp] - t[i0]) : bp + (q[i1] - bp) * (t[i] - t[kp]) / (t[i1] - t[kp]);
    b[i] = std::min(b[i], q[i]);
  }
  Vec e;
  auto& T = r.tabla("crecida", "Crecida separada", {{"t", "Tiempo", "h"}, {"q", "Caudal", "m³/s"}, {"b", "Caudal base", "m³/s"}, {"d", "Escorrentía directa", "m³/s"}});
  double mx = 0;
  for (size_t i = 0; i < n; i++) e.push_back(q[i] - b[i]), T.filas.push_back({t[i], q[i], b[i], e[i]}), mx = std::max(mx, e[i]);
  const double V = 3600 * trapecio(e, t), L = V / (A * 1000), Vt = 3600 * (trapecio(Vec(q.begin() + i0, q.begin() + i1 + 1), Vec(t.begin() + i0, t.begin() + i1 + 1)));
  r.da("volumen", "Volumen de escorrentía directa", "hm³", V / 1e6);
  r.da("lamina", "Lámina de escorrentía directa", "mm", L);
  r.da("punta", "Punta de escorrentía directa", "m³/s", mx);
  r.da("base", "Parte de caudal base", "%", 100 * (1 - V / Vt));
  r.da("inicio", "Empieza", "h", t[i0]);
  r.da("fin", "Termina", "h", t[i1]);
  if (d.tiene("lluvia")) {
    const double P = d.num("lluvia");
    r.da("coeficiente", "Coeficiente de escorrentía", "", L / P);
    if (L > P) r.avisa("grave", "Escurre más agua (" + cifra(L, 4) + " mm) que la que llovió. Revise el área, el caudal o la lluvia.", "lluvia");
    else if (L > 0 && P > L) {  // número de curva que explica esta crecida
      const double S = 5 * (P + 2 * L - std::sqrt(4 * L * L + 5 * P * L));
      r.da("nc", "Número de curva de esta crecida", "", 25400 / (S + 254));
    }
  }
  if (i1 == n - 1 && q[n - 1] > 1.1 * q[i0]) r.avisa("aviso", "El registro termina antes que la crecida: el volumen sale de menos.", "crecida");
  r.paso("Fin de la crecida", "N = 0.827·A^0.2 días después de la punta", "N = " + cifra(.827 * std::pow(A, .2), 3) + " días");
  r.paso("Lámina", "L = ∫(Q − Qb)dt/A", "L = " + cifra(L, 4) + " mm");
  r.graficos.push_back({"Crecida separada", "crecida", "t", "lineal", {{"q", "linea"}, {"b", "linea"}}, {}, {}, "Caudal"});
  return r;
}

// ---------- Pérdidas medidas
Resultado indice_w(const Datos& d, Contexto&) {
  Resultado r;
  const double P = d.num("lluvia"), Q = d.num("escorrentia"), Ia = d.num("inicial"), t = d.num("duracion"), W = (P - Q - Ia) / t;
  if (Q + Ia > P) throw Error("dato", "La escorrentía y la pérdida inicial suman más que la lluvia.", "escorrentia");
  r.da("w", "Índice W", "mm/h", W);
  r.da("infiltrado", "Agua infiltrada", "mm", P - Q - Ia);
  r.da("phi", "Pérdida media sin separar la inicial", "mm/h", (P - Q) / t);
  r.paso("Índice W", "W = (P − Q − Ia)/t", "W = " + cifra(W, 4) + " mm/h");
  return r;
}
Resultado inicial_constante(const Datos& d, Contexto&) {
  Resultado r;
  const Vec p = llena(d, "lluvia", 1);
  const double D = d.num("dt") / 60, fc = d.num("constante");
  double Ia = d.num("inicial"), pe = 0, in = 0, inf = 0;
  const double Ia0 = Ia;
  auto& T = r.tabla("lluvia", "Lluvia y exceso", {{"t", "Tiempo", "h"}, {"p", "Lluvia", "mm"}, {"l", "Pérdida", "mm"}, {"e", "Lluvia efectiva", "mm"}});
  for (size_t i = 0; i < p.size(); i++) {
    if (p[i] < 0) throw Error("dato", "Hay una lluvia negativa.", "lluvia");
    const double a = std::min(Ia, p[i]);
    Ia -= a;
    // La tasa constante solo corre en la parte del intervalo que queda después de llenar la pérdida inicial
    const double c = std::min(p[i] - a, fc * D * (p[i] > 0 ? (p[i] - a) / p[i] : 0)), e = p[i] - a - c;
    in += a, inf += c, pe += e;
    T.filas.push_back({(i + 1) * D, p[i], a + c, e});
  }
  r.da("pe", "Lluvia efectiva", "mm", pe);
  r.da("inicial", "Pérdida inicial", "mm", in);
  r.da("infiltracion", "Pérdida constante", "mm", inf);
  r.da("coeficiente", "Parte que escurre", "%", suma(p) > 0 ? 100 * pe / suma(p) : 0);
  if (in < Ia0) r.avisa("nota", "La lluvia no alcanza a llenar la pérdida inicial.", "inicial");
  r.paso("Pérdida", "Primero se llena Ia; después se pierde fc en cada hora de lluvia");
  r.graficos.push_back({"Lluvia y lluvia efectiva", "lluvia", "t", "lineal", {{"p", "barras"}, {"e", "barras"}}, {}, {}, "Lluvia"});
  return r;
}
Resultado horton_ajuste(const Datos& d, Contexto&) {
  Resultado r;
  const bool acum = d.op("dato") == "acumulada";
  Vec t, y;
  for (auto& f : filas(d, "ensayo", 4)) {
    if (!t.empty() && f[0] <= t.back()) throw Error("dato", "El tiempo debe crecer fila a fila.", "ensayo");
    t.push_back(f[0] / 60), y.push_back(f[1]);
  }
  auto f = [&](const Vec& p, double x) { return acum ? p[0] * x + (p[1] - p[0]) / p[2] * (1 - std::exp(-p[2] * x)) : p[0] + (p[1] - p[0]) * std::exp(-p[2] * x); };
  // Dado k, fc y f0 salen por mínimos cuadrados; se busca k
  auto lineal = [&](double k) {
    std::vector<Vec> X;
    for (double x : t) {
      const double e = acum ? (1 - std::exp(-k * x)) / k : std::exp(-k * x);
      X.push_back({(acum ? x : 1) - e, e});
    }
    const Vec b = minimos_cuadrados(X, y);
    return Vec{b[0], b[1], k};
  };
  auto error = [&](const Vec& p) {
    double e = 0;
    for (size_t i = 0; i < t.size(); i++) e += std::pow(y[i] - f(p, t[i]), 2);
    return e;
  };
  auto E = [&](double lk) {
    try {
      const Vec p = lineal(std::exp(lk));
      return p[0] < 0 || p[1] < p[0] ? 1e200 : error(p);
    } catch (const Error&) {  // con ese k las dos columnas son casi iguales
      return 1e200;
    }
  };
  double mejor = INF, lk = 0;
  for (double x = std::log(.01); x < std::log(200); x += .05)
    if (const double e = E(x); e < mejor) mejor = e, lk = x;
  if (mejor >= 1e200) throw Error("sin_solucion", "El ensayo no baja con el tiempo: no sigue a Horton. Revise los datos.", "ensayo");
  const double z = minimo1d(E, lk - .05, lk + .05);
  const Vec p = lineal(std::exp(E(z) <= mejor ? z : lk));
  double v = 0;
  for (double x : y) v += std::pow(x - media(y), 2);
  r.da("fc", "Capacidad final fc", "mm/h", p[0]);
  r.da("f0", "Capacidad inicial f₀", "mm/h", p[1]);
  r.da("k", "Constante k", "1/h", p[2]);
  r.da("r2", "R²", "", 1 - error(p) / v);
  auto& T = r.tabla("ensayo", "Ensayo y ajuste", {{"t", "Tiempo", "min"}, {"y", acum ? "Lámina medida" : "Infiltración medida", acum ? "mm" : "mm/h"}, {"c", "Horton", acum ? "mm" : "mm/h"}});
  for (size_t i = 0; i < t.size(); i++) T.filas.push_back({60 * t[i], y[i], f(p, t[i])});
  if (p[2] * t.back() < 2) r.avisa("aviso", "El ensayo es corto: la capacidad final todavía no se alcanzó y fc es una extrapolación.", "ensayo");
  r.paso("Horton", acum ? "F = fc·t + (f₀ − fc)/k·(1 − e^(−k·t))" : "f = fc + (f₀ − fc)·e^(−k·t)", "fc = " + cifra(p[0], 4) + ", f₀ = " + cifra(p[1], 4) + ", k = " + cifra(p[2], 4));
  r.graficos.push_back({"Ensayo y ajuste", "ensayo", "t", "lineal", {{"y", "puntos"}, {"c", "linea"}}, {}, {}, acum ? "Lámina" : "Infiltración"});
  return r;
}
// ---------- Trasladar caudales a otro punto
Resultado traslado(const Datos& d, Contexto&) {
  Resultado r;
  const double a1 = d.num("area_estacion"), a2 = d.num("area_punto"), p1 = d.num("lluvia_estacion"), p2 = d.num("lluvia_punto"), k = std::pow(a2 / a1, d.num("exponente")) * p2 / p1;
  auto& T = r.tabla("caudales", "Caudales trasladados", {{"i", "Dato", ""}, {"e", "En la estación", "m³/s"}, {"q", "En el punto", "m³/s"}});
  const Vec q = d.lista("caudales");
  const Vec s = sin_nan(q);
  if (s.empty()) throw Error("pocos_datos", "La lista no tiene ningún caudal.", "caudales");
  for (size_t i = 0; i < q.size(); i++) T.filas.push_back({i + 1., q[i], q[i] * k});
  r.da("factor", "Factor", "", k);
  r.da("media", "Caudal medio en el punto", "m³/s", media(s) * k);
  r.da("media_estacion", "Caudal medio en la estación", "m³/s", media(s));
  r.da("lamina", "Lámina anual en el punto", "mm", media(s) * k * 31557.6 / a2);
  if (a2 / a1 < .5 || a2 / a1 > 2) r.avisa("aviso", "Las áreas se diferencian más del doble. El traslado vale entre 0.5 y 2 veces el área de la estación.", "area_punto");
  if (media(s) * k * 31557.6 / a2 > p2) r.avisa("grave", "En el punto escurriría más agua de la que llueve. Revise las áreas y las lluvias.", "lluvia_punto");
  r.paso("Traslado", "Q₂ = Q₁·(A₂/A₁)ⁿ·(P₂/P₁)", "Factor = " + cifra(k, 4));
  r.graficos.push_back({"Caudales", "caudales", "i", "lineal", {{"e", "linea"}, {"q", "linea"}}, {}, {}, "Caudal"});
  return r;
}
}  // namespace
void inscribe_campo(Registro& R) {
  R.inscribe({"hid.aforo", "Aforo con correntómetro", M, "Aforos", "Caudal desde las velocidades medidas en varias verticales de la sección.", "Q = Σ vᵢ·hᵢ·bᵢ",
              {tabla("verticales", "Verticales, de orilla a orilla", {{"x", "Distancia", "m"}, {"h", "Profundidad", "m"}, {"v2", "A 0.2 h", ""}, {"v6", "A 0.6 h", ""}, {"v8", "A 0.8 h", ""}},
                     {{0, 0, NaN, NaN, NaN}, {1, .35, NaN, .42, NaN}, {2, .6, NaN, .61, NaN}, {3, .82, .98, NaN, .6}, {4, .95, 1.1, NaN, .71}, {5, 1.02, 1.16, .97, .74}, {6, .9, 1.05, NaN, .66}, {7, .72, NaN, .7, NaN}, {8, .5, NaN, .52, NaN}, {9, .28, NaN, .31, NaN}, {10, 0, NaN, NaN, NaN}}),
               opcion("lectura", "Las columnas traen", {{"velocidad", "Velocidad en m/s"}, {"revoluciones", "Vueltas por segundo del molinete"}}),
               numero("a_molinete", "a del molinete", "m/s", .012, -1, 1).exige_origen().si("lectura=revoluciones"), numero("b_molinete", "b del molinete", "m", .2545, .001, 5).exige_origen().si("lectura=revoluciones"),
               opcion("calculo", "Cálculo", {{"media", "Sección media"}, {"tramos", "Tramos entre verticales"}}).usual()},
              {"El caudal no cambia mientras dura el aforo.", "La corriente es perpendicular a la sección."}, {"Con menos de 20 verticales el error crece.", "No vale con remansos ni con corriente oblicua."}, {F_WMO, {"ISO 748:2021. Hydrometry. Measurement of liquid flow in open channels.", ""}}}, aforo);
  R.inscribe({"hid.flotador", "Aforo con flotador", M, "Aforos", "Caudal desde el tiempo que tarda un flotador en recorrer un tramo.", "Q = k·(L/t)·A",
              {numero("distancia", "Longitud del tramo", "m", 20, .5, 1000), lista("tiempos", "Tiempo de cada pasada", "s", {24.5, 23.8, 25.1, 24.2}, .1, 1e5),
               tabla("seccion", "Sección", {{"x", "Distancia", "m"}, {"h", "Profundidad", "m"}}, {{0, 0}, {1, .4}, {2, .65}, {3, .7}, {4, .5}, {5, 0}}), numero("coeficiente", "Coeficiente de la superficie a la media", "", .85, .5, 1).usual().nota("0.85 en cauces lisos; 0.6 a 0.7 en cauces poco profundos y pedregosos.")},
              {"El flotador va a la velocidad de la superficie."}, {"Es una medida rápida: el error puede pasar del 20 %."}, {F_WMO, F_VILLON}}, flotador);
  R.inscribe({"hid.trazador", "Aforo con trazador", M, "Aforos", "Caudal desde la dilución de sal u otro trazador. Sirve en torrentes donde no entra el correntómetro.", "Q = M/∫(C − C₀)dt;  Q = q·(C₁ − C₂)/(C₂ − C₀)",
              {opcion("inyeccion", "Cómo se echa", {{"golpe", "De una vez"}, {"continua", "Con dosis constante"}}), numero("fondo", "Concentración del río antes", "mg/L", 12, 0, 1e6), numero("masa", "Masa echada", "g", 2000, .001, 1e9).si("inyeccion=golpe"),
               tabla("curva", "Concentración medida aguas abajo", {{"t", "Tiempo", "s"}, {"c", "Concentración", "mg/L"}}, {{0, 12}, {30, 12.4}, {60, 18}, {90, 33}, {120, 41}, {150, 36}, {180, 27}, {210, 20}, {240, 16}, {270, 13.6}, {300, 12.5}, {330, 12}}).si("inyeccion=golpe"),
               numero("dosis", "Dosis de solución", "L/s", .05, 1e-6, 1000).si("inyeccion=continua"), numero("concentrada", "Concentración de la solución", "mg/L", 200000, .001, 1e7).si("inyeccion=continua"), numero("meseta", "Concentración estable aguas abajo", "mg/L", 20, .001, 1e6).si("inyeccion=continua")},
              {"El trazador se mezcla del todo antes de la sección de medida.", "No se pierde ni reacciona en el camino."}, {"La distancia de mezcla suele ser de 25 anchos o más."}, {F_WMO, {"ISO 9555-1:1994. Tracer dilution methods for the measurement of steady flow.", ""}}}, trazador);
  R.inscribe({"hid.curva_gasto", "Curva de gasto", M, "Aforos", "Ajusta el caudal al nivel del río con los aforos.", "Q = a·(h − h₀)ᵇ",
              {tabla("aforos", "Aforos", {{"h", "Nivel", "m"}, {"q", "Caudal", "m³/s"}}, {{.42, .55}, {.55, 1.25}, {.68, 2.3}, {.8, 3.6}, {.95, 5.6}, {1.1, 8.3}, {1.3, 12.4}, {1.52, 18.1}, {1.8, 27.2}, {2.15, 41.5}}),
               opcion("cero", "Nivel de caudal cero h₀", {{"buscar", "Buscarlo"}, {"dado", "Lo medí"}}), numero("h0", "h₀", "m", .2, -1e4, 1e4).si("cero=dado"), numero("hasta", "Calcular hasta el nivel", "m", 2.5, -1e4, 1e4).puede_faltar()},
              {"El lecho no cambió entre los aforos.", "El nivel depende solo del caudal: no hay remanso."}, {"No extrapole más allá del 10 o 20 % del mayor aforo sin comprobar."}, {F_WMO, {"ISO 18320:2020. Hydrometry. Determination of the stage–discharge relationship.", ""}}}, curva_gasto);
  R.inscribe({"hid.manning", "Nivel y velocidad en un cauce", M, "Cauces", "Nivel, velocidad, Froude y profundidad crítica por Manning en una sección trapecial o del terreno.", "Q = A·R^(2/3)·S^(1/2)/n;  Q²T/(gA³) = 1",
              {opcion("busca", "Qué se busca", {{"nivel", "El nivel para un caudal"}, {"caudal", "El caudal para un nivel"}}), numero("caudal", "Caudal", "m³/s", 46, 1e-5, 1e6).si("busca=nivel"), numero("nivel", "Profundidad sobre el fondo", "m", 1.5, 1e-4, 200).si("busca=caudal"),
               opcion("forma", "Sección", {{"trapecio", "Trapecio, rectángulo o triángulo"}, {"terreno", "Medida en el terreno"}}), numero("base", "Ancho del fondo", "m", 12, 0, 1e4).si("forma=trapecio"), numero("z_izquierda", "Talud izquierdo, horizontal por 1 vertical", "", 1.5, 0, 100).si("forma=trapecio"),
               numero("z_derecha", "Talud derecho, horizontal por 1 vertical", "", 1.5, 0, 100).si("forma=trapecio"), tabla("seccion", "Sección", {{"x", "Distancia", "m"}, {"z", "Cota", "m"}}, {{0, 103}, {4, 101.2}, {8, 100.1}, {14, 100}, {19, 100.4}, {23, 101.6}, {27, 103.2}}).si("forma=terreno"),
               numero("pendiente", "Pendiente", "%", 1.2, 1e-5, 60), numero("rugosidad", "n de Manning", "", .04, .005, .3).exige_origen()},
              {"Flujo uniforme: el fondo y el agua llevan la misma pendiente.", "Una sola rugosidad en toda la sección."}, {"No vale con remanso, curvas cerradas o puentes."}, {{"Chow, V. T. (1959). Open-Channel Hydraulics. McGraw-Hill.", ""}, F_MTC}}, manning);
  R.inscribe({"hid.tc_recorridos", "Tiempo de concentración por recorridos", M, "Tiempo de concentración", "Suma el tiempo del agua en lámina, concentrada y en el cauce.", "Tc = T lámina + T concentrado + Σ L/V",
              {numero("l_lamina", "Flujo en lámina: longitud", "m", 60, 0, 300), numero("s_lamina", "Flujo en lámina: pendiente", "%", 12, .01, 200), numero("n_lamina", "Flujo en lámina: rugosidad n", "", .15, .005, .8).exige_origen(), numero("p2", "Lluvia de 24 h y 2 años", "mm", 22, .1, 500),
               numero("l_concentrado", "Flujo concentrado: longitud", "m", 450, 0, 1e5), numero("s_concentrado", "Flujo concentrado: pendiente", "%", 9, .01, 200), opcion("superficie", "Flujo concentrado: superficie", {{"tierra", "Sin pavimentar"}, {"pavimento", "Pavimentada"}}),
               tabla("cauces", "Tramos de cauce", {{"l", "Longitud", "m"}, {"s", "Pendiente", "%"}, {"n", "n de Manning", ""}, {"r", "Radio hidráulico", "m"}}, {{2400, 5, .045, .6}, {6100, 2.8, .04, .9}})},
              {"Las velocidades son las del cauce lleno."}, {"La fórmula de lámina no vale en tramos de más de unos 100 m."}, {TR55}}, recorridos);
  R.inscribe({"hid.pendiente_cuenca", "Pendiente de la cuenca desde un plano", M, "Morfometría", "Pendiente media con curvas de nivel, cuando no hay un modelo de elevación.", "S = D·ΣL/A;  S = 1.57·N·D/L",
              {opcion("metodo", "Método", {{"alvord", "Alvord, longitud de las curvas"}, {"horton", "Horton, cortes con una cuadrícula"}}), numero("equidistancia", "Desnivel entre curvas", "m", 200, .1, 2000), lista("curvas", "Longitud de cada curva dentro de la cuenca", "km", {14.2, 21.5, 26.8, 22.1, 12.7, 5.3}, 0, 1e5).si("metodo=alvord"),
               numero("area", "Área de la cuenca", "km²", 95, .001, 1e6).si("metodo=alvord"), entero("cortes_x", "Cortes con las líneas en x", "", 84, 0, 1e6).si("metodo=horton"), entero("cortes_y", "Cortes con las líneas en y", "", 97, 0, 1e6).si("metodo=horton"), numero("largo_x", "Longitud de las líneas en x", "km", 48, .001, 1e6).si("metodo=horton"),
               numero("largo_y", "Longitud de las líneas en y", "km", 46, .001, 1e6).si("metodo=horton")},
              {"Las curvas de nivel describen bien el relieve."}, {"Con un modelo de elevación, use la pendiente que da Cuenca."}, {F_VILLON, {"Horton, R. E. (1932). Drainage-basin characteristics. Trans. AGU, 13, 350-361.", "10.1029/TR013i001p00350"}}}, pendiente_cuenca);
  R.inscribe({"hid.muskingum_calibrar", "Muskingum: hallar K y X", M, "Tránsito", "Halla K y X de un tramo con un hidrograma medido a la entrada y otro a la salida.", "S = K·[X·I + (1 − X)·O]",
              {tabla("hidrogramas", "Hidrogramas medidos", {{"i", "Entrada", "m³/s"}, {"o", "Salida", "m³/s"}}, {{22, 22}, {35, 23.5}, {78, 33}, {130, 62}, {151, 99}, {138, 122}, {112, 126}, {87, 115}, {66, 97}, {50, 78}, {39, 62}, {31, 49.5}, {26, 40}, {23, 33}, {22, 28.5}, {22, 25.5}, {22, 24}}),
               numero("dt", "Intervalo", "h", 2, .01, 240)},
              {"No entra ni sale agua a lo largo del tramo."}, {"K y X valen para crecidas parecidas a la medida."}, {F_CHOW, {"McCarthy, G. T. (1938). The unit hydrograph and flood routing. US Army Corps of Engineers.", ""}}}, muskingum_k);
  R.inscribe({"hid.curva_embalse", "Curva del embalse y del vertedero", M, "Embalses", "Arma la tabla de cota, volumen y descarga que pide el tránsito en un embalse.", "Q = C·L·H^1.5 + Cd·A·√(2gH)",
              {opcion("dato", "La tabla trae", {{"area", "Área del espejo por cota"}, {"volumen", "Volumen por cota"}}), tabla("niveles", "Cotas", {{"z", "Cota", "m"}, {"y", "Área o volumen", "ha o hm³"}}, {{100, 0}, {102, 3.1}, {104, 7.4}, {106, 12.8}, {108, 19.5}, {110, 27.6}}),
               numero("cresta", "Cota de la cresta del vertedero", "m", 107, -500, 9000), numero("largo", "Largo del vertedero", "m", 18, .01, 5000), numero("c_vertedero", "Coeficiente C del vertedero", "", 2.1, 1, 2.4).usual().nota("En m^0.5/s: 1.7 cresta ancha; 2.1 perfil Creager."),
               opcion("orificio", "Hay una descarga de fondo abierta", {{"no", "No"}, {"si", "Sí"}}), numero("cota_orificio", "Cota del eje", "m", 101, -500, 9000).si("orificio=si"), numero("area_orificio", "Área", "m²", .8, .0001, 1e4).si("orificio=si"), numero("c_orificio", "Coeficiente Cd", "", .6, .3, 1).usual().si("orificio=si"),
               numero("paso", "Paso de la tabla", "m", .5, .01, 100).usual()},
              {"El vertedero descarga libre, sin ahogarse."}, {"Los coeficientes salen del diseño o de un ensayo."}, {F_CHOW, {"USBR (1987). Design of Small Dams, 3.ª ed.", ""}}}, curva_embalse);
  R.inscribe({"hid.mac_math", "Mac Math", M, "Caudal máximo", "Caudal máximo de cuencas agrícolas pequeñas.", "Q = 0.00915·C·I·A^0.8·S^0.2",
              {numero("area", "Área", "ha", 300, .01, 1e5), numero("pendiente", "Pendiente del cauce", "%", 1.5, .001, 100), numero("intensidad", "Intensidad para el tiempo de concentración", "mm/h", 34, .01, 1000), opcion("coeficiente", "Coeficiente C", {{"tabla", "Por cobertura, suelo y relieve"}, {"dado", "Lo escribo"}}), numero("c", "C", "", .42, .01, 1).exige_origen().si("coeficiente=dado"),
               opcion("cobertura", "Cobertura vegetal", {{"a", "100 %"}, {"b", "80 a 100 %"}, {"c", "50 a 80 %"}, {"d", "20 a 50 %"}, {"e", "0 a 20 %"}}, "c").si("coeficiente=tabla"), opcion("textura", "Suelo", {{"a", "Arenoso"}, {"b", "Ligero"}, {"c", "Medio"}, {"d", "Fino"}, {"e", "Rocoso"}}, "c").si("coeficiente=tabla"),
               opcion("relieve", "Pendiente del terreno", {{"a", "0 a 0.2 %"}, {"b", "0.2 a 0.5 %"}, {"c", "0.5 a 2 %"}, {"d", "2 a 5 %"}, {"e", "5 a 10 %"}}, "d").si("coeficiente=tabla")},
              {"La lluvia dura al menos el tiempo de concentración."}, {"Algunos textos dan la constante 0.0091 con la pendiente en por mil; la fórmula original, en pies y acres, lleva a la pendiente en m/m, que es la que se usa aquí. La diferencia es de 4 veces."}, {{"McMath, R. E. (1887). Determination of the size of sewers. Trans. ASCE, 16, 179-190.", ""}, F_VILLON}}, mac_math);
  R.inscribe({"hid.creager", "Creager para el Perú", M, "Caudal máximo", "Envolvente de caudales máximos por región del Perú.", "Q = (C₁ + C₂)·log₁₀T·A^(m·A^−n)",
              {numero("area", "Área de la cuenca", "km²", 640, .01, 1e5), numero("periodo", "Periodo de retorno", "años", 100, 1.01, 10000), opcion("region", "Región del estudio", {{"r1", "Región 1"}, {"r2", "Región 2"}, {"r3", "Región 3"}, {"r4", "Región 4"}, {"r5", "Región 5"}, {"r6", "Región 6"}, {"r7", "Región 7"}}, "r3").nota("Búsquela en el mapa de regiones del estudio antes de usarla.")},
              {"La cuenca se comporta como la envolvente de su región."}, {"Da un valor alto: sirve para comparar, no para diseñar solo con él."}, {F_ANA}}, creager);
  R.inscribe({"hid.hu_medido", "Hidrograma unitario desde una crecida", M, "Hidrogramas", "Halla el hidrograma unitario con la lluvia efectiva y la escorrentía directa de una crecida medida.", "Qₙ = Σ Pₘ·Uₙ₋ₘ₊₁",
              {lista("exceso", "Lluvia efectiva de cada intervalo", "mm", {6, 14, 9}, 0, 1000), lista("directo", "Escorrentía directa al final de cada intervalo", "m³/s", {9, 51, 128, 187, 189, 148, 99, 60, 33, 15, 4.5}, 0, 1e6), numero("dt", "Intervalo", "min", 60, 1, 1440), numero("area", "Área de la cuenca", "km²", 114.5, .01, 1e5)},
              {"La cuenca responde en proporción a la lluvia.", "La lluvia cae pareja en la cuenca."}, {"Con crecidas de varias puntas el resultado puede oscilar."}, {F_CHOW, {"Lawson, C. L. y Hanson, R. J. (1974). Solving Least Squares Problems. Prentice-Hall.", ""}}}, hu_medido);
  R.inscribe({"hid.curva_s", "Cambiar la duración de un hidrograma unitario", M, "Hidrogramas", "Pasa un hidrograma unitario de una duración a otra con la curva S.", "U′(t) = D/D′·[S(t) − S(t − D′)]",
              {lista("hu", "Hidrograma unitario de 1 mm", "m³/s/mm", {1.5, 5, 8.2, 7.1, 4.6, 2.7, 1.5, .7, .3}, 0, 1e6), numero("dt", "Duración del hidrograma, que es también su intervalo", "min", 60, 1, 1440), numero("nueva", "Duración nueva", "h", 3, .01, 240), numero("area", "Área de la cuenca", "km²", 113.76, .01, 1e5)},
              {"La cuenca responde en proporción a la lluvia."}, {"Al acortar la duración, los errores de las ordenadas se agrandan."}, {F_CHOW}}, curva_s);
  R.inscribe({"hid.separar", "Separar una crecida", M, "Hidrogramas", "Separa la escorrentía directa del caudal base y da su volumen y su lámina.", "L = ∫(Q − Qb)dt/A;  N = 0.827·A^0.2",
              {tabla("crecida", "Crecida", {{"t", "Tiempo", "h"}, {"q", "Caudal", "m³/s"}}, {{0, 8.4}, {3, 8.1}, {6, 7.9}, {9, 14}, {12, 38}, {15, 72}, {18, 91}, {21, 84}, {24, 69}, {30, 47}, {36, 33}, {42, 24.5}, {48, 19}, {54, 15.5}, {60, 13.2}, {66, 11.8}, {72, 10.9}, {84, 9.8}}),
               numero("area", "Área de la cuenca", "km²", 210, .01, 1e6), opcion("metodo", "Línea del caudal base", {{"recta", "Recta inclinada"}, {"constante", "Recta horizontal"}, {"variable", "Con pendiente hasta la punta"}}), numero("lluvia", "Lluvia que causó la crecida", "mm", 42, .01, 5000).puede_faltar(),
               numero("inicio_crecida", "Empieza a subir", "h", 6, -1e6, 1e6).puede_faltar().nota("Si se deja vacío, el menor caudal antes de la punta."), numero("fin_crecida", "Termina", "h", 60, -1e6, 1e6).puede_faltar().nota("Si se deja vacío, N días después de la punta.")},
              {"La línea del caudal base es una convención, no una medida."}, {"N es una regla empírica de cuencas de Estados Unidos."}, {F_CHOW, {"Linsley, R. K., Kohler, M. A. y Paulhus, J. L. H. (1982). Hydrology for Engineers. McGraw-Hill.", ""}}}, separar);
  R.inscribe({"hid.indice_w", "Índice W", M, "Pérdidas", "Infiltración media de una tormenta, sin contar la pérdida inicial.", "W = (P − Q − Ia)/t",
              {numero("lluvia", "Lluvia", "mm", 42, .01, 5000), numero("escorrentia", "Lámina de escorrentía directa", "mm", 15, 0, 5000), numero("inicial", "Pérdida inicial", "mm", 6, 0, 1000), numero("duracion", "Duración de la lluvia que pasa la infiltración", "h", 6, .01, 1000)},
              {"La infiltración es pareja mientras llueve."}, {"Solo describe esa tormenta."}, {F_CHOW, {"Horton, R. E. (1933). The role of infiltration in the hydrologic cycle. Trans. AGU, 14, 446-460.", "10.1029/TR014i001p00446"}}}, indice_w);
  R.inscribe({"hid.inicial_constante", "Pérdida inicial y constante", M, "Pérdidas", "Lluvia efectiva cuando la cuenca retiene una lámina inicial y después pierde a ritmo fijo.", "Pe = P − Ia − fc·Δt",
              {lista("lluvia", "Lluvia de cada intervalo", "mm", {2, 5, 12, 18, 9, 4, 1}, 0, 1000), numero("dt", "Intervalo", "min", 60, 1, 1440), numero("inicial", "Pérdida inicial Ia", "mm", 10, 0, 1000).exige_origen(), numero("constante", "Pérdida constante fc", "mm/h", 3.5, 0, 500).exige_origen()},
              {"La pérdida no recupera su valor entre aguaceros."}, {"Pensado para una sola tormenta."}, {{"USACE (2000). HEC-HMS Technical Reference Manual.", ""}}}, inicial_constante);
  R.inscribe({"hid.horton_ajuste", "Horton desde un ensayo", M, "Pérdidas", "Halla fc, f₀ y k con un ensayo de anillos.", "f = fc + (f₀ − fc)·e^(−k·t)",
              {opcion("dato", "El ensayo trae", {{"velocidad", "Infiltración en mm/h"}, {"acumulada", "Lámina acumulada en mm"}}), tabla("ensayo", "Ensayo", {{"t", "Tiempo", "min"}, {"y", "Dato", ""}}, {{5, 76}, {10, 62}, {15, 51.5}, {20, 43}, {30, 31}, {45, 21.5}, {60, 17}, {90, 13.6}, {120, 12.4}, {180, 12.1}})},
              {"Hay agua en la superficie durante todo el ensayo."}, {"Un ensayo describe un punto, no la cuenca."}, {{"Horton, R. E. (1940). An approach toward a physical interpretation of infiltration capacity. SSSA Proc., 5, 399-417.", "10.2136/sssaj1941.036159950005000C0075x"}}}, horton_ajuste);
  R.inscribe({"hid.traslado", "Trasladar caudales a otro punto", M, "Régimen", "Lleva los caudales de una estación a otro punto por área y lluvia.", "Q₂ = Q₁·(A₂/A₁)ⁿ·(P₂/P₁)",
              {lista("caudales", "Caudales en la estación", "m³/s", {3.1, 5.8, 9.4, 6.2, 3, 2, 1.6, 1.4, 1.3, 1.5, 1.7, 2.2}, 0, 1e6), numero("area_estacion", "Área en la estación", "km²", 1017, .01, 1e7), numero("area_punto", "Área en el punto", "km²", 1581, .01, 1e7), numero("lluvia_estacion", "Lluvia media anual en la estación", "mm", 480, .1, 20000), numero("lluvia_punto", "Lluvia media anual en el punto", "mm", 330, .1, 20000),
               numero("exponente", "Exponente n", "", 1, .3, 1.2).usual().nota("1 para caudales medios; 0.5 a 0.8 para crecidas.")},
              {"Las dos cuencas se parecen en relieve, suelo y cobertura."}, {"No cuenta tomas de riego, embalses ni trasvases entre los dos puntos."}, {F_WMO, F_VILLON}}, traslado);
}
}  // namespace ys
