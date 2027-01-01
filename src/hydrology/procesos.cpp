// YakuSheds · Pérdidas, tránsito por ondas e hidrograma distribuido.
#include "../core/numerico.h"
#include "../core/registro.h"
#include "hidro.h"
namespace ys {
namespace {
constexpr double IN = 25.4;
const char* M = "Hidrología";
const Fuente CHOW{"Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill, Nueva York.", ""};

Vec sin_huecos(const Datos& d, const char* k) {
  Vec v = d.lista(k);
  for (double x : v)
    if (std::isnan(x)) throw Error("falta_dato", "Hay un valor vacío. Ponga 0 si no hubo.", k);
  return v;
}

// ---------- Holtan
Resultado holtan(const Datos& d, Contexto&) {
  Resultado r;
  const double gi = d.num("gi"), a = d.num("a"), fc = d.num("fc"), dt = d.num("dt") / 60, smax = d.num("sa_max");
  double S = d.num("sa");
  if (S > smax) throw Error("dato", "El espacio libre al empezar no puede pasar del total.", "sa");
  Vec P = sin_huecos(d, "lluvias");
  auto& T = r.tabla("intervalos", "Infiltración por intervalo", {{"t", "Tiempo", "h"}, {"p", "Lluvia", "mm"}, {"f", "Se infiltra", "mm"}, {"pe", "Escurre", "mm"}, {"s", "Espacio libre", "mm"}});
  const int K = 240;
  const double h = dt / K, c = gi * a;  // pulgadas por hora
  double sp = 0, sf = 0;
  for (size_t j = 0; j < P.size(); j++) {
    double F = 0;
    for (int k = 0; k < K; k++) {
      const double s = S / IN, s1 = s > 0 ? std::pow(std::pow(s, -.4) + .4 * c * h, -2.5) : 0, cap = fc * h + (s - s1) * IN, f = std::min(P[j] / K, cap);
      F += f;
      S = std::clamp(S - f + fc * h, 0.0, smax);
    }
    T.filas.push_back({(j + 1) * dt, P[j], F, P[j] - F, S});
    sp += P[j], sf += F;
  }
  r.da("lluvia", "Lluvia total", "mm", sp);
  r.da("infiltra", "Se infiltra", "mm", sf);
  r.da("escurre", "Escurre", "mm", sp - sf);
  r.da("f_final", "Capacidad al final", "mm/h", IN * c * std::pow(S / IN, 1.4) + fc);
  r.graficos.push_back({"Lluvia e infiltración", "intervalos", "t", "lineal", {{"p", "barras"}, {"f", "linea"}}});
  r.avisa("aviso", "El factor de vegetación de las tablas se midió en cultivos y pastos de Estados Unidos. Para otra cubierta hay que ajustarlo con ensayos.", "a");
  r.paso("Capacidad", "f = GI·a·Sa^1.4 + fc", "GI·a = " + cifra(c, 3) + " pulg/h por pulg^1.4");
  return r;
}

// ---------- Percolación por capas y recarga retrasada
Resultado percolacion(const Datos& d, Contexto&) {
  Resultado r;
  auto C = d.tabla("capas");
  const size_t n = C.size();
  Vec W;
  for (auto& c : C) {
    if (!(c[0] > 0 && c[1] > c[0] && c[2] > 0 && c[3] >= 0 && c[3] <= c[1])) throw Error("dato", "En cada capa: 0 < capacidad de campo < saturación, conductividad mayor que cero y agua inicial entre 0 y saturación.", "capas");
    W.push_back(c[3]);
  }
  const double del = d.num("retraso"), e = del > 0 ? std::exp(-1 / del) : 0;
  auto& T = r.tabla("dias", "Día a día", {{"dia", "Día", ""}, {"i", "Agua que entra", "mm"}, {"et", "ET real", "mm"}, {"w", "Agua en el suelo", "mm"}, {"perc", "Percolación", "mm"}, {"rec", "Recarga al acuífero", "mm"}, {"exc", "Rechazo", "mm"}});
  double w0 = suma(W), si = 0, se = 0, sp = 0, sr = 0, sx = 0, rec = 0;
  int i = 0;
  for (auto& f : d.tabla("dias")) {
    const double I = std::isnan(f[0]) ? 0 : f[0], E = std::isnan(f[1]) ? 0 : f[1];
    double q = I, falta = E, ex = 0;
    for (size_t k = 0; k < n; k++) {
      W[k] += q, q = 0;
      if (W[k] > C[k][1]) {  // lo que no cabe vuelve a la capa de arriba
        double s = W[k] - C[k][1];
        W[k] = C[k][1];
        for (int m = (int)k - 1; m >= 0 && s > 0; m--) {
          double cabe = std::min(s, C[m][1] - W[m]);
          W[m] += cabe, s -= cabe;
        }
        ex += s;
      }
      if (W[k] > C[k][0]) {
        q = (W[k] - C[k][0]) * (1 - std::exp(-24 * C[k][2] / (C[k][1] - C[k][0])));
        W[k] -= q;
      }
    }
    for (size_t k = 0; k < n && falta > 0; k++) {
      double a = std::min(W[k], falta);
      W[k] -= a, falta -= a;
    }
    rec = (1 - e) * q + e * rec;
    T.filas.push_back({++i + 0.0, I, E - falta, suma(W), q, rec, ex});
    si += I, se += E - falta, sp += q, sr += rec, sx += ex;
  }
  r.da("percolacion", "Percolación bajo las raíces", "mm", sp);
  r.da("recarga", "Recarga que llega al acuífero", "mm", sr);
  r.da("et", "Evapotranspiración real", "mm", se);
  r.da("rechazo", "Agua que no cabe en el suelo", "mm", sx);
  r.da("agua_final", "Agua en el suelo al final", "mm", suma(W));
  r.da("cierre", "Error del balance", "mm", si - se - sp - sx - (suma(W) - w0));
  r.graficos.push_back({"Percolación y recarga", "dias", "dia", "lineal", {{"perc", "linea"}, {"rec", "linea"}, {"w", "area2"}}});
  r.paso("Percolación de una capa", "wₚ = (W − CC)·(1 − e^(−24·Ks/(SAT − CC)))");
  r.paso("Retraso", "Rᵢ = (1 − e^(−1/δ))·wₚ + e^(−1/δ)·Rᵢ₋₁", "δ = " + cifra(del) + " días");
  return r;
}

// ---------- Intercepción
Resultado intercepcion(const Datos& d, Contexto&) {
  Resultado r;
  Vec P = sin_huecos(d, "lluvias");
  const double S = d.num("s"), c = d.num("cobertura");
  const bool gash = d.op("metodo") == "gash";
  auto& T = r.tabla("lluvias", "Tormenta por tormenta", {{"i", "Tormenta", ""}, {"p", "Lluvia", "mm"}, {"i_mm", "Se queda en las plantas", "mm"}, {"neta", "Llega al suelo", "mm"}});
  double sp = 0, si = 0;
  if (gash) {
    const double R = d.num("intensidad"), E = d.num("evaporacion"), St = d.num("s_tronco"), pt = d.num("p_tronco"), Ec = E / c, Sc = S / c;
    if (Ec >= R) throw Error("dato", "La evaporación durante la lluvia debe ser menor que la intensidad.", "evaporacion");
    const double Pg = -R * Sc / Ec * std::log(1 - Ec / R);
    r.da("p_saturar", "Lluvia para mojar toda la copa", "mm", Pg);
    int n = 0;
    for (size_t i = 0; i < P.size(); i++) {
      double I = P[i] < Pg ? c * P[i] : c * Pg + c * Ec / R * (P[i] - Pg);
      if (P[i] >= Pg) n++;
      const double tr = P[i] >= Pg && pt > 0 ? std::min(St, pt * P[i]) : 0;  // troncos
      I = std::min(P[i], I + c * tr);
      T.filas.push_back({i + 1.0, P[i], I, P[i] - I});
      sp += P[i], si += I;
    }
    r.da("saturan", "Tormentas que mojan toda la copa", "", n);
    r.paso("Lluvia para mojar la copa", "P′ = −(R̄·Sc/Ēc)·ln(1 − Ēc/R̄)", "P′ = " + cifra(Pg, 4) + " mm");
  } else {
    const double K = d.num("k");
    for (size_t i = 0; i < P.size(); i++) {
      double I = std::min(P[i], c * (S * (1 - std::exp(-P[i] / S)) + K * P[i]));
      T.filas.push_back({i + 1.0, P[i], I, P[i] - I});
      sp += P[i], si += I;
    }
    r.paso("Horton y Merriam", "I = c·[S(1 − e^(−P/S)) + K·P]");
  }
  r.da("lluvia", "Lluvia total", "mm", sp);
  r.da("intercepcion", "Se queda en las plantas", "mm", si);
  r.da("parte", "Parte de la lluvia", "%", sp > 0 ? 100 * si / sp : 0);
  r.da("neta", "Llega al suelo", "mm", sp - si);
  r.principal = "intercepcion";
  r.graficos.push_back({"Lluvia y lo que llega al suelo", "lluvias", "i", "lineal", {{"p", "barras"}, {"neta", "puntos"}}});
  return r;
}

// ---------- Charcos: almacenamiento en depresiones
Resultado depresiones(const Datos& d, Contexto&) {
  Resultado r;
  Vec P = sin_huecos(d, "exceso");
  const double Sd = d.num("sd"), dt = d.num("dt") / 60;
  auto& T = r.tabla("intervalos", "Intervalo por intervalo", {{"t", "Tiempo", "h"}, {"p", "Exceso", "mm"}, {"v", "Agua en charcos", "mm"}, {"q", "Escurre", "mm"}});
  double a = 0, v = 0, q = 0;
  for (size_t i = 0; i < P.size(); i++) {
    a += P[i];
    const double w = Sd * (1 - std::exp(-a / Sd)), e = P[i] - (w - v);
    v = w, q += e;
    T.filas.push_back({(i + 1) * dt, P[i], v, e});
  }
  r.da("retenido", "Queda en charcos", "mm", v);
  r.da("escurre", "Escurre", "mm", q);
  r.da("lleno", "Parte llena de los charcos", "%", 100 * v / Sd);
  r.principal = "escurre";
  r.graficos.push_back({"Exceso y escorrentía", "intervalos", "t", "lineal", {{"p", "barras"}, {"q", "linea"}}});
  r.paso("Charcos", "V = Sd·(1 − e^(−Pe/Sd))");
  return r;
}

// ---------- ModClark
Resultado modclark(const Datos& d, Contexto& ctx) {
  Resultado r;
  Vec P = sin_huecos(d, "lluvias");
  const double D = d.num("dt") / 60, tc = d.num("tc"), R = d.num("R"), la = d.num("lambda"), qb = d.num("base");
  auto C = d.tabla("zonas");
  double L = 0, A = 0, sq = 0, sp = 0;
  for (auto& c : C) {
    if (!(c[0] > 0 && c[1] >= 0 && c[2] >= 30 && c[2] <= 100)) throw Error("dato", "Cada zona necesita área mayor que cero, distancia de cero o más y número de curva de 30 a 100.", "zonas");
    L = std::max(L, c[1]), A += c[0];
  }
  if (L <= 0) throw Error("dato", "Todas las distancias son cero.", "zonas");
  const double fin = P.size() * D + tc + 7 * R;
  const int n = std::min(20000, (int)std::ceil(fin / D));
  Vec Q(n, 0);
  for (size_t z = 0; z < C.size(); z++) {
    if (z % 50 == 0) ctx.informa((double)z / C.size());
    const double f = C[z].size() > 3 && !std::isnan(C[z][3]) ? C[z][3] : 1, tv = tc * C[z][1] / L;
    double a = 0, q0 = 0;
    for (size_t j = 0; j < P.size(); j++) {
      a += P[j] * f;
      const double q1 = lamina_nc(a, C[z][2], la), i = (q1 - q0) / D * C[z][0] / 3.6;  // m³/s
      q0 = q1;
      if (i <= 0) continue;
      const double s = j * D + tv;
      for (int k = std::max(0, (int)(s / D)); k < n; k++) {
        const double t = (k + 1) * D - s;
        if (t <= 0) continue;
        Q[k] += i * (1 - std::exp(-std::min(t, D) / R)) * std::exp(-std::max(0.0, t - D) / R);
      }
    }
    sq += q0 * C[z][0], sp += a * C[z][0];
  }
  auto& T = r.tabla("hidrograma", "Hidrograma", {{"t", "Tiempo", "h"}, {"q", "Caudal", "m³/s"}, {"p", "Lluvia", "mm"}});
  T.filas.push_back({0, qb, NaN});
  int m = 0;
  for (int k = 0; k < n; k++) {
    if (Q[k] > Q[m]) m = k;
    T.filas.push_back({(k + 1) * D, Q[k] + qb, k < (int)P.size() ? P[k] : NaN});
  }
  r.da("q", "Caudal máximo", "m³/s", Q[m] + qb);
  r.da("t", "Hora del máximo", "h", (m + 1) * D);
  r.da("lamina", "Escorrentía media", "mm", sq / A);
  r.da("coeficiente", "Coeficiente de escorrentía", "", sp > 0 ? sq / sp : 0);
  r.da("volumen", "Volumen directo", "m³", sq * 1000);
  r.da("area", "Área de las zonas", "km²", A);
  r.graficos.push_back({"Hidrograma", "hidrograma", "t", "lineal", {{"p", "barras", true}, {"q", "area"}}});
  r.paso("Viaje de cada zona", "tᵢ = Tc·(Lᵢ/L máx)");
  r.paso("Embalse lineal", "R·dO/dt = I − O, solución exacta para cada pulso");
  if (C.size() < 5) r.avisa("aviso", "Con pocas zonas el hidrograma sale escalonado.", "zonas");
  return r;
}

// ---------- Canal trapecial con Manning
struct Canal {
  double b, z, n, S;
  double area(double y) const { return y * (b + z * y); }
  double ancho(double y) const { return b + 2 * z * y; }
  double caudal(double y) const {
    const double A = area(y), P = b + 2 * y * std::sqrt(1 + z * z);
    return A > 0 ? std::sqrt(S) / n * A * std::pow(A / P, 2.0 / 3) : 0;
  }
  double calado(double q) const {
    if (q <= 0) return 0;
    double lo = 0, hi = 1;
    while (caudal(hi) < q) hi *= 2;
    return raiz([&](double y) { return caudal(y) - q; }, lo, hi, 1e-12);
  }
  double celeridad(double y) const {  // dQ/dA
    const double P = b + 2 * y * std::sqrt(1 + z * z), A = area(y), R = A / P;
    return caudal(y) / A * (5.0 / 3 - 2.0 / 3 * R * 2 * std::sqrt(1 + z * z) / ancho(y));
  }
};
Canal canal(const Datos& d) { return {d.num("ancho"), d.num("talud"), d.num("n"), d.num("pendiente")}; }
struct Salida {
  Vec I, O;
  double dt;
};
void informa_transito(Resultado& r, const Vec& I, const Vec& O, double dt_h) {
  auto& T = r.tabla("transito", "Entrada y salida", {{"t", "Tiempo", "h"}, {"i", "Entrada", "m³/s"}, {"o", "Salida", "m³/s"}});
  size_t a = 0, b = 0;
  double vi = 0, vo = 0;
  for (size_t j = 0; j < I.size(); j++) {
    T.filas.push_back({j * dt_h, I[j], O[j]});
    if (I[j] > I[a]) a = j;
    if (O[j] > O[b]) b = j;
    vi += I[j], vo += O[j];
  }
  r.da("q", "Punta que sale", "m³/s", O[b]);
  r.da("atenuacion", "Atenuación de la punta", "%", 100 * (1 - O[b] / I[a]));
  r.da("retraso", "Retraso de la punta", "h", ((double)b - a) * dt_h);
  r.da("volumen", "Volumen que sale entre el que entra", "%", 100 * vo / vi);
  if (b + 1 == O.size()) r.avisa("aviso", "La punta de salida cae en el último dato: alargue el hidrograma de entrada.", "entrada");
  r.graficos.push_back({"Tránsito", "transito", "t", "lineal", {{"i", "linea"}, {"o", "linea"}}});
}
Vec entrada_ok(const Datos& d) {
  Vec I = sin_huecos(d, "entrada");
  if (I.size() < 3) throw Error("falta_dato", "El hidrograma de entrada necesita al menos 3 valores.", "entrada");
  for (double q : I)
    if (q <= 0) throw Error("dato", "Los caudales de entrada deben ser mayores que cero: sume el caudal base.", "entrada");
  return I;
}

Resultado cunge(const Datos& d, Contexto& ctx) {
  Resultado r;
  Vec I = entrada_ok(d);
  const Canal c = canal(d);
  const double L = 1000 * d.num("largo"), dt = 3600 * d.num("dt"), ql = d.num("lateral") / 1000;  // m³/s por metro
  const bool var = d.op("parametros") == "variables";
  const double mx = *std::max_element(I.begin(), I.end()), mn = *std::min_element(I.begin(), I.end()), q0 = mn + .5 * (mx - mn), y0 = c.calado(q0), c0 = c.celeridad(y0), B0 = c.ancho(y0);
  // Se parte el intervalo y el tramo hasta cumplir el criterio de Ponce y Theurer
  size_t sube = std::max_element(I.begin(), I.end()) - I.begin();
  const int kt = std::max(1, (int)std::ceil(dt / (std::max(1.0, (double)sube) * dt / 20)));
  const double h = dt / kt, dx0 = std::min(L, .5 * (c0 * h + q0 / (B0 * c.S * c0)));
  const int nx = std::clamp((int)std::ceil(L / dx0), 1, 2000);
  const double dx = L / nx;
  Vec Q(nx + 1);
  for (int i = 0; i <= nx; i++) Q[i] = I[0] + ql * dx * i;
  Vec O{Q[nx]};
  double cmax = 0, dmin = 1e9;
  auto coef = [&](double q, double& a, double& b, double& e, double& f) {
    const double y = c.calado(q), ce = c.celeridad(y), C = ce * h / dx, D = q / (c.ancho(y) * c.S * ce * dx), s = 1 + C + D;
    a = (-1 + C + D) / s, b = (1 + C - D) / s, e = (1 - C + D) / s, f = 2 * C * ql * dx / s / 1;
    cmax = std::max(cmax, C), dmin = std::min(dmin, C + D);
  };
  double a, b, e, f;
  coef(q0, a, b, e, f);
  for (size_t j = 1; j < I.size(); j++) {
    if (j % 20 == 0) ctx.informa((double)j / I.size());
    for (int k = 1; k <= kt; k++) {
      Vec N(nx + 1);
      N[0] = I[j - 1] + (I[j] - I[j - 1]) * k / kt;
      for (int i = 1; i <= nx; i++) {
        if (var) {
          double g = (Q[i - 1] + Q[i] + N[i - 1]) / 3;
          for (int it = 0; it < 3; it++) {  // cuatro puntos, con repaso
            coef(std::max(1e-6, g), a, b, e, f);
            N[i] = a * N[i - 1] + b * Q[i - 1] + e * Q[i] + f;
            g = (Q[i - 1] + Q[i] + N[i - 1] + N[i]) / 4;
          }
        } else
          N[i] = a * N[i - 1] + b * Q[i - 1] + e * Q[i] + f;
        N[i] = std::max(0.0, N[i]);
      }
      Q = N;
    }
    O.push_back(Q[nx]);
  }
  informa_transito(r, I, O, dt / 3600);
  r.da("celeridad", "Velocidad de la onda", "m/s", c0);
  r.da("calado", "Calado de referencia", "m", y0);
  r.da("tramos", "Tramos de cálculo", "", nx);
  if (var && std::fabs(r.valores[3].v - 100) > 3 && ql == 0) r.avisa("nota", "Con parámetros variables el volumen no se conserva del todo; aquí cambia " + cifra(std::fabs(r.valores[3].v - 100), 2) + " %.");
  r.paso("Coeficientes", "C = c·Δt/Δx;  D = Q/(B·S·c·Δx);  O₂ = [(−1 + C + D)I₂ + (1 + C − D)I₁ + (1 − C + D)O₁]/(1 + C + D)", std::to_string(nx) + " tramos de " + cifra(dx, 4) + " m; Δt = " + cifra(h / 60, 3) + " min");
  return r;
}

// ---------- Onda cinemática y difusiva
Resultado onda(const Datos& d, Contexto& ctx) {
  Resultado r;
  Vec I = entrada_ok(d);
  const bool dif = d.op("modelo") == "difusiva", fijo = d.op("coeficientes") == "fijos";
  const double L = 1000 * d.num("largo"), dt = 3600 * d.num("dt");
  Canal c{1, 0, .03, .001};
  double cf = 0, Df = 0;
  if (fijo) cf = d.num("celeridad"), Df = dif ? d.num("difusividad") : 0;
  else c = canal(d);
  const double mx = *std::max_element(I.begin(), I.end()), mn = *std::min_element(I.begin(), I.end());
  auto cel = [&](double q) { return fijo ? cf : c.celeridad(c.calado(q)); };
  auto difu = [&](double q) { return !dif ? 0 : fijo ? Df : q / (2 * c.ancho(c.calado(q)) * c.S); };
  // Tabla de velocidad y difusión contra caudal: evita resolver Manning en cada celda
  const int K = 400;
  Vec qs, cs, ds;
  for (int i = 0; i <= K; i++) {
    double q = std::exp(std::log(mn * .5) + (std::log(mx * 1.5) - std::log(mn * .5)) * i / K);
    qs.push_back(q), cs.push_back(cel(q)), ds.push_back(difu(q));
  }
  const double cm = *std::max_element(cs.begin(), cs.end());
  const int nx = std::clamp(d.ent("tramos"), 10, 2000), ext = dif ? nx : 0;  // la onda difusiva sigue aguas abajo para que el borde no influya
  const double dx = L / nx;
  const int kt = std::max(1, (int)std::ceil(dt * cm / dx)), N = nx + ext;
  const double h = dt / kt;
  Vec Q(N + 1, I[0]), O{I[0]};
  Vec A(N + 1), B(N + 1), C(N + 1), F(N + 1);
  for (size_t j = 1; j < I.size(); j++) {
    ctx.informa((double)j / I.size());
    for (int k = 1; k <= kt; k++) {
      const double q0 = I[j - 1] + (I[j] - I[j - 1]) * k / kt;
      // Traslado: esquema de Lax-Wendroff con limitador, de segundo orden y sin oscilaciones
      Vec G(N + 1), V(N + 1);
      for (int i = 0; i <= N; i++) V[i] = interpola(Q[i], qs, cs);
      G = Q;
      auto dq = [&](int i) { return Q[i] - Q[i - 1]; };
      Vec X(N + 2, 0);  // corrección en cada cara
      for (int i = 1; i <= N; i++) {
        const double cr = .5 * (V[i] + V[i - 1]) * h / dx, a = dq(i), b = i >= 2 ? dq(i - 1) : 0, t = a != 0 ? b / a : 0, lim = std::max({0.0, std::min(1.0, 2 * t), std::min(2.0, t)});
        X[i] = .5 * (1 - cr) * lim * a;
      }
      for (int i = 1; i <= N; i++) {
        const double cr = .5 * (V[i] + V[i - 1]) * h / dx;
        G[i] = Q[i] - cr * (dq(i) + X[i + 1 <= N ? i + 1 : i] - X[i]);
      }
      G[0] = q0;
      if (dif) {  // difusión implícita
        const double w = h / (dx * dx);
        A[0] = 0, B[0] = 1, C[0] = 0, F[0] = q0;
        for (int i = 1; i < N; i++) {
          const double D = interpola(G[i], qs, ds) * w;
          A[i] = -D, B[i] = 1 + 2 * D, C[i] = -D, F[i] = G[i];
        }
        A[N] = -1, B[N] = 1, C[N] = 0, F[N] = 0;
        for (int i = 1; i <= N; i++) {
          double m = A[i] / B[i - 1];
          B[i] -= m * C[i - 1], F[i] -= m * F[i - 1];
        }
        G[N] = F[N] / B[N];
        for (int i = N - 1; i >= 0; i--) G[i] = (F[i] - C[i] * G[i + 1]) / B[i];
      }
      Q = G;
    }
    O.push_back(Q[nx]);
  }
  informa_transito(r, I, O, dt / 3600);
  const double qm = mn + .5 * (mx - mn);
  r.da("celeridad", "Velocidad de la onda a caudal medio", "m/s", cel(qm));
  if (dif) r.da("difusividad", "Difusión a caudal medio", "m²/s", difu(qm));
  if (!fijo) {
    const double y = c.calado(mx), v = mx / c.area(y), fr = v / std::sqrt(9.80665 * c.area(y) / c.ancho(y)), k = c.S * L / (y * fr * fr);
    r.da("calado", "Calado con la punta", "m", y);
    r.da("k_cinematico", "Número cinemático", "", k);
    if (!dif && k < 20) r.avisa("aviso", "El número cinemático es " + cifra(k, 3) + " (menos de 20): use la onda difusiva.", "modelo");
    if (fr > 1) r.avisa("nota", "El flujo es rápido (Froude " + cifra(fr, 3) + ").");
  }
  r.paso(dif ? "Onda difusiva" : "Onda cinemática", dif ? "∂Q/∂t + c·∂Q/∂x = D·∂²Q/∂x², con c = dQ/dA y D = Q/(2B·S)" : "∂Q/∂t + c·∂Q/∂x = 0, con c = dQ/dA", std::to_string(nx) + " tramos; Δt = " + cifra(h, 4) + " s");
  return r;
}
}  // namespace

void inscribe_procesos(Registro& R) {
  const Entrada DT = numero("dt", "Intervalo", "min", 30, 1, 1440), LL = lista("lluvias", "Lluvia de cada intervalo", "mm", {4, 9, 16, 11, 6, 3}, 0, 500);
  R.inscribe({"hid.holtan", "Infiltración de Holtan", M, "Pérdidas", "Infiltración según el espacio libre que queda en el suelo.", "f = GI·a·Sa^1.4 + fc",
              {LL, DT, numero("gi", "Índice de crecimiento de la planta, GI", "", .6, 0, 1).nota("0 al sembrar, 1 con la planta madura."), numero("a", "Factor de vegetación, a", "pulg/h/pulg^1.4", .4, .05, 1).exige_origen().nota("De 0.1 (barbecho) a 1.0 (pasto denso)."),
               numero("sa", "Espacio libre al empezar", "mm", 45, 0, 500), numero("sa_max", "Espacio libre con el suelo en capacidad de campo o más seco", "mm", 80, 1, 500), numero("fc", "Capacidad final", "mm/h", 4, 0, 200).exige_origen()},
              {"El agua del fondo drena a la velocidad final."}, {"El factor a se midió en Estados Unidos."},
              {{"Holtan, H. N. (1961). A concept for infiltration estimates in watershed engineering. USDA-ARS 41-51.", ""}, {"Holtan, H. N., Stiltner, G. J., Henson, W. H. y Lopez, N. C. (1975). USDAHL-74 revised model of watershed hydrology. USDA Tech. Bull. 1518.", ""}}},
             holtan);
  std::vector<Vec> D;
  for (int i = 0; i < 120; i++) D.push_back({i % 9 < 3 && i < 80 ? 14.0 - i % 5 : 0, 2.6});
  R.inscribe({"hid.percolacion", "Percolación bajo las raíces y recarga", M, "Pérdidas", "Agua que baja por las capas del suelo día a día y llega con retraso al acuífero.", "wₚ = (W − CC)·(1 − e^(−Δt·Ks/(SAT − CC)))",
              {tabla("capas", "Capas del suelo, de arriba abajo", {{"cc", "Capacidad de campo", "mm"}, {"sat", "Saturación", "mm"}, {"ks", "Conductividad", "mm/h"}, {"w", "Agua al empezar", "mm"}}, {{45, 95, 18, 30}, {70, 140, 6, 50}}),
               tabla("dias", "Cada día", {{"i", "Agua que infiltra", "mm"}, {"et", "ETP", "mm"}}, D), numero("retraso", "Retraso hasta el acuífero", "días", 20, 0, 500)},
              {"El agua se mide desde el punto de marchitez.", "Una capa solo suelta agua si pasa de su capacidad de campo."}, {"No ve el agua que baja por grietas."},
              {{"Neitsch, S. L., Arnold, J. G., Kiniry, J. R. y Williams, J. R. (2011). Soil and Water Assessment Tool: theoretical documentation, version 2009. TR-406, Texas Water Resources Institute.", ""}}},
             percolacion);
  const Entrada TOR = lista("lluvias", "Lluvia de cada tormenta", "mm", {2.4, 11, 6.5, .8, 24, 15.2, 3.1, 9}, 0, 500);
  R.inscribe({"hid.intercepcion", "Intercepción de la lluvia por las plantas", M, "Pérdidas", "Lluvia que se queda en hojas y troncos y se evapora sin llegar al suelo.", "I = c·P′ + c·(Ē/R̄)(P − P′);  P′ = −(R̄S/Ē)·ln(1 − Ē/R̄)",
              {TOR, opcion("metodo", "Método", {{"gash", "Gash (bosque y arbustos)"}, {"merriam", "Horton y Merriam (pasto y cultivos)"}}), numero("s", "Agua que cabe en la copa", "mm", 1.1, .05, 10).exige_origen(), numero("cobertura", "Parte cubierta por plantas", "", .7, .01, 1),
               numero("intensidad", "Intensidad media de la lluvia", "mm/h", 2.2, .1, 100).si("metodo=gash"), numero("evaporacion", "Evaporación media durante la lluvia", "mm/h", .18, .001, 5).si("metodo=gash"), numero("s_tronco", "Agua que cabe en los troncos", "mm", .1, 0, 5).si("metodo=gash"),
               numero("p_tronco", "Parte de la lluvia que va a los troncos", "", .02, 0, .5).si("metodo=gash"), numero("k", "Evaporación durante la lluvia entre lluvia, K", "", .05, 0, .5).si("metodo=merriam")},
              {"Las hojas se secan entre una tormenta y la siguiente."}, {"No vale para nieve ni niebla.", "La capacidad de la copa cambia con la estación."},
              {{"Gash, J. H. C., Lloyd, C. R. y Lachaud, G. (1995). Estimating sparse forest rainfall interception with an analytical model. J. Hydrol., 170, 79-86.", "10.1016/0022-1694(95)02697-N"}, {"Merriam, R. A. (1960). A note on the interception loss equation. J. Geophys. Res., 65, 3850-3851.", ""}}},
             intercepcion);
  R.inscribe({"hid.depresiones", "Agua retenida en charcos", M, "Pérdidas", "Parte del exceso de lluvia que llena las depresiones antes de escurrir.", "V = Sd·(1 − e^(−Pe/Sd))",
              {lista("exceso", "Lluvia menos infiltración de cada intervalo", "mm", {1, 4, 9, 5, 2}, 0, 500), DT, numero("sd", "Agua que cabe en los charcos", "mm", 6, .1, 300).nota("Suelo liso, de 1 a 3 mm; pasto, de 3 a 8 mm; surcos en contorno, 15 mm o más.")},
              {"Los charcos tienen tamaños variados y se llenan a la vez."}, {"No cuenta la infiltración desde los charcos después de la lluvia."}, {{"Linsley, R. K., Kohler, M. A. y Paulhus, J. L. H. (1949). Applied Hydrology. McGraw-Hill, Nueva York.", ""}, CHOW}},
             depresiones);
  std::vector<Vec> Z;
  for (int i = 1; i <= 12; i++) Z.push_back({std::round(10 * (2 + 5 * std::sin(PI * i / 13))) / 10, 2.0 * i, 70.0 + (i * 7) % 15, NaN});
  R.inscribe({"hid.modclark", "Hidrograma distribuido: ModClark", M, "Hidrogramas", "Hidrograma de una tormenta con la distancia al punto de salida, el número de curva y la lluvia de cada zona de la cuenca.", "tᵢ = Tc·Lᵢ/Lmáx;  R·dO/dt = I − O",
              {tabla("zonas", "Zonas o celdas", {{"a", "Área", "km²"}, {"l", "Distancia por el agua hasta la salida", "km"}, {"nc", "Número de curva", ""}, {"f", "Factor de lluvia (vacío = 1)", ""}}, Z), LL, DT, numero("tc", "Tiempo de concentración", "h", 4, .05, 500).exige_origen(),
               numero("R", "Coeficiente de almacenamiento R", "h", 3, .05, 500).exige_origen(), numero("lambda", "Pérdida inicial λ", "", .2, .01, .4).usual(), numero("base", "Caudal base", "m³/s", 2, 0, 1e5).usual()},
              {"El agua viaja a la misma velocidad en toda la cuenca.", "Un solo embalse lineal para todas las zonas."}, {"El Tc y R salen de crecidas medidas."},
              {{"Kull, D. W. y Feldman, A. D. (1998). Evolution of Clark's unit graph method to spatially distributed runoff. J. Hydrol. Eng., 3, 9-19.", "10.1061/(ASCE)1084-0699(1998)3:1(9)"}, {"Clark, C. O. (1945). Storage and the unit hydrograph. Trans. ASCE, 110, 1419-1446.", ""}}},
             modclark);
  const Entrada ENT = lista("entrada", "Hidrograma de entrada", "m³/s", {20, 24, 38, 66, 104, 140, 158, 150, 128, 101, 77, 58, 45, 36, 30, 26, 23, 21, 20, 20, 20, 20, 20, 20}, 0, 1e6), H = numero("dt", "Intervalo", "h", 1, .01, 240),
                LG = numero("largo", "Largo del tramo", "km", 18, .01, 1000);
  const Entrada AN = numero("ancho", "Ancho del fondo", "m", 30, .1, 5000), TA = numero("talud", "Talud de las orillas, horizontal por 1 vertical", "", 2, 0, 50), NM = numero("n", "Rugosidad de Manning", "", .035, .008, .3).exige_origen(),
                PE = numero("pendiente", "Pendiente del fondo", "m/m", .002, 1e-6, .3);
  auto si = [](Entrada e, const char* c) { return e.si(c); };
  R.inscribe({"hid.muskingum_cunge", "Tránsito de Muskingum-Cunge", M, "Tránsito", "Traslada una crecida por un tramo de río con la sección, la pendiente y la rugosidad, sin calibrar K ni X.", "K = Δx/c;  X = ½(1 − Q/(B·S·c·Δx))",
              {ENT, H, LG, AN, TA, NM, PE, opcion("parametros", "Parámetros", {{"constantes", "Constantes, con un caudal de referencia"}, {"variables", "Variables, en cada paso"}}), numero("lateral", "Aporte lateral", "m³/s/km", 0, 0, 1000).usual()},
              {"Sección igual en todo el tramo.", "Sin remansos."}, {"Con pendientes de menos de 0.0002 o crecidas muy bruscas use un modelo de onda completa.", "El tramo y el intervalo se parten solos para que el cálculo sea estable."},
              {{"Cunge, J. A. (1969). On the subject of a flood propagation computation method (Muskingum method). J. Hydraul. Res., 7, 205-230.", "10.1080/00221686909500264"}, {"Ponce, V. M. y Yevjevich, V. (1978). Muskingum-Cunge method with variable parameters. J. Hydraul. Div. ASCE, 104, 1663-1667.", ""}}},
             cunge);
  R.inscribe({"hid.onda", "Tránsito por onda cinemática o difusiva", M, "Tránsito", "Traslada una crecida resolviendo la ecuación de la onda en el río.", "∂Q/∂t + c·∂Q/∂x = D·∂²Q/∂x²",
              {ENT, H, LG, opcion("modelo", "Onda", {{"difusiva", "Difusiva (se aplana al bajar)"}, {"cinematica", "Cinemática (solo se traslada)"}}), opcion("coeficientes", "Velocidad de la onda", {{"manning", "Con la sección y Manning"}, {"fijos", "Valores fijos"}}),
               si(AN, "coeficientes=manning"), si(TA, "coeficientes=manning"), si(NM, "coeficientes=manning"), si(PE, "coeficientes=manning"), numero("celeridad", "Velocidad de la onda", "m/s", 1.8, .01, 20).si("coeficientes=fijos"),
               numero("difusividad", "Difusión", "m²/s", 800, 0, 1e6).puede_faltar().si("coeficientes=fijos"), entero("tramos", "Tramos de cálculo", "", 60, 10, 2000).usual()},
              {"Sección igual en todo el tramo.", "Sin efecto de la marea ni de un embalse aguas abajo."}, {"La onda cinemática vale con número cinemático de más de 20."},
              {{"Lighthill, M. J. y Whitham, G. B. (1955). On kinematic waves I. Flood movement in long rivers. Proc. R. Soc. Lond. A, 229, 281-316.", "10.1098/rspa.1955.0088"},
               {"Hayami, S. (1951). On the propagation of flood waves. Bull. Disaster Prev. Res. Inst., Kyoto Univ., 1, 1-16.", ""}, CHOW}},
             onda);
}
}  // namespace ys
