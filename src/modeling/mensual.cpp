// YakuSheds · Caudales cuando no hay estación de aforo, y modelos mensuales: GR2M, Témez y Lutz Scholz.
#include "../core/hilos.h"
#include "../data/fechas.h"
#include "busca.h"
#include "modelos.h"
namespace ys {
namespace {
const std::string M_ = "Modelación";
double dias_de(int m) {  // días medios del mes, 1 a 12
  static const double D[12] = {31, 28.25, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return D[(m - 1) % 12];
}
double real(const Par& p, double u) { return p.log ? std::exp(std::log(p.lo) + u * (std::log(p.hi) - std::log(p.lo))) : p.lo + u * (p.hi - p.lo); }

// ---------- Modelos mensuales. Reciben y devuelven mm/mes
Vec gr2m(const Vec& P, const Vec& E, const Vec& X, int) {
  double S = .3 * X[0], R = 30;
  Vec Q;
  for (size_t i = 0; i < P.size(); i++) {
    const double f = std::tanh(P[i] / X[0]), S1 = (S + X[0] * f) / (1 + f * S / X[0]), P1 = P[i] + S - S1;
    const double g = std::tanh(E[i] / X[0]), S2 = S1 * (1 - g) / (1 + g * (1 - S1 / X[0]));
    S = S2 / std::cbrt(1 + std::pow(S2 / X[0], 3));
    const double R2 = X[1] * (R + P1 + S2 - S), q = R2 * R2 / (R2 + 60);
    R = R2 - q;
    Q.push_back(q);
  }
  return Q;
}
Vec temez(const Vec& P, const Vec& E, const Vec& X, int mes) {
  const double Hm = X[0], C = X[1], Im = X[2], a = X[3];
  double H = .5 * Hm, q = 0;  // q: descarga del acuífero, mm/día
  Vec Q;
  for (size_t i = 0; i < P.size(); i++) {
    const double P0 = C * (Hm - H), de = Hm - H + E[i], T = P[i] > P0 ? (P[i] - P0) * (P[i] - P0) / (P[i] + de - 2 * P0) : 0;
    H = std::max(0.0, H + P[i] - T - E[i]);
    const double I = T > 0 ? Im * T / (T + Im) : 0, t = dias_de((mes - 1 + (int)i) % 12 + 1), V = q / a;
    q = q * std::exp(-a * t) + a * I * std::exp(-a * t / 2);
    Q.push_back(std::max(0.0, T - I + V - q / a + I));
  }
  return Q;
}
struct Mensual {
  std::string id, nombre, proposito, ecuacion;
  std::vector<Par> par;
  Vec (*f)(const Vec&, const Vec&, const Vec&, int);
  std::vector<std::string> supuestos, limites;
  std::vector<Fuente> fuentes;
};
const std::vector<Mensual>& mensuales() {
  static const std::vector<Mensual> V{
      {"gr2m", "GR2M", "Caudal de cada mes desde la lluvia y la ETP, con dos parámetros.", "Q = R₂²/(R₂ + 60);  R₂ = X₂(R + P₁ + P₂)", {{"X1", "X1, almacén de producción", "mm", 420, 10, 3000, true}, {"X2", "X2, intercambio de agua", "", .9, .2, 1.5}}, gr2m,
       {"La cuenca es un solo elemento."}, {"Paso mensual: no da crecidas.", "Pide lluvia y ETP sin huecos."},
       {{"Mouelhi, S., Michel, C., Perrin, C. y Andréassian, V. (2006). Stepwise development of a two-parameter monthly water balance model. J. Hydrol., 318, 200-214.", "10.1016/j.jhydrol.2005.06.014"}}},
      {"temez", "Témez mensual", "Balance mensual con suelo y acuífero, con cuatro parámetros.", "T = (P − P₀)²/(P + δ − 2P₀);  I = I_max·T/(T + I_max)",
       {{"Hmax", "Hmax, agua que guarda el suelo", "mm", 180, 20, 800, true}, {"C", "C, parte del déficit que se llena antes de escurrir", "", .3, .05, 1}, {"Imax", "Imax, infiltración máxima", "mm/mes", 120, 5, 600, true}, {"alfa", "α, agotamiento del acuífero", "1/día", .01, .0005, .1, true}}, temez,
       {"La cuenca es un solo elemento."}, {"Paso mensual: no da crecidas.", "Pide lluvia y ETP sin huecos."},
       {{"Témez, J. R. (1977). Modelo matemático de transformación precipitación-aportación. ASINEL, Madrid.", ""}}}};
  return V;
}
struct SerieM {
  Vec P, E, Q;  // mm/mes; Q también
  double A = 0;
  int mes = 1, n = 0;
};
SerieM meses(const Datos& d) {
  SerieM s;
  s.A = d.num("area"), s.mes = d.ent("mes_inicial");
  for (auto& f : d.tabla("meses")) {
    if (std::isnan(f[0]) || std::isnan(f[1])) throw Error("falta_dato", "El mes " + std::to_string(s.P.size() + 1) + " no tiene lluvia o ETP.", "meses");
    if (f[0] < 0 || f[1] < 0) throw Error("dato", "El mes " + std::to_string(s.P.size() + 1) + " tiene lluvia o ETP negativa.", "meses");
    const int m = (s.mes - 1 + (int)s.P.size()) % 12 + 1;
    s.P.push_back(f[0]), s.E.push_back(f[1]), s.Q.push_back(f[2] * 86.4 * dias_de(m) / s.A);
    s.n += !std::isnan(f[2]);
  }
  return s;
}
struct Ajuste {
  double nse = NaN, kge = NaN, pbias = NaN;
  int n = 0;
};
Ajuste ajuste(const Vec& o, const Vec& q, size_t a, size_t b) {
  Vec x, y;
  for (size_t i = a; i < b; i++)
    if (!std::isnan(o[i])) x.push_back(o[i]), y.push_back(q[i]);
  Ajuste r;
  r.n = x.size();
  if (r.n < 6) return r;
  const double mx = media(x), my = media(y);
  double c = 0, vx = 0, vy = 0, e = 0;
  for (size_t i = 0; i < x.size(); i++) c += (x[i] - mx) * (y[i] - my), vx += std::pow(x[i] - mx, 2), vy += std::pow(y[i] - my, 2), e += std::pow(x[i] - y[i], 2);
  const double co = vx > 0 && vy > 0 ? c / std::sqrt(vx * vy) : 0;
  r.nse = 1 - e / vx, r.pbias = 100 * (mx - my) / mx;
  r.kge = 1 - std::sqrt(std::pow(co - 1, 2) + std::pow(std::sqrt(vy / vx) - 1, 2) + std::pow(my / mx - 1, 2));
  return r;
}
void salida(Resultado& r, const SerieM& s, const Vec& q, size_t w) {
  auto& T = r.tabla("caudal", "Caudal de cada mes", {{"t", "Mes", ""}, {"m", "Mes del año", ""}, {"p", "Lluvia", "mm"}, {"o", "Observado", "m³/s"}, {"s", "Simulado", "m³/s"}, {"l", "Simulado", "mm"}});
  std::array<std::array<double, 4>, 12> M{};
  double sq = 0, sd = 0, sp = 0, sl = 0;
  for (size_t i = 0; i < q.size(); i++) {
    const int m = (s.mes - 1 + (int)i) % 12 + 1;
    const double k = s.A / 86.4 / dias_de(m);
    T.filas.push_back({i + 1.0, (double)m, s.P[i], s.Q[i] * k, q[i] * k, q[i]});
    if (i < w) continue;
    sq += q[i] * k * dias_de(m), sd += dias_de(m), sp += s.P[i], sl += q[i];
    M[m - 1][0] += q[i] * k, M[m - 1][1]++;
    if (!std::isnan(s.Q[i])) M[m - 1][2] += s.Q[i] * k, M[m - 1][3]++;
  }
  r.da("medio", "Caudal medio simulado", "m³/s", sq / sd);
  r.da("coef", "Parte de la lluvia que escurre", "", sp > 0 ? sl / sp : NaN);
  auto& G = r.tabla("regimen", "Caudal medio de cada mes", {{"m", "Mes", ""}, {"s", "Simulado", "m³/s"}, {"o", "Observado", "m³/s"}});
  static const char* N[12] = {"Ene", "Feb", "Mar", "Abr", "May", "Jun", "Jul", "Ago", "Set", "Oct", "Nov", "Dic"};
  for (int k = 0; k < 12; k++) {
    const int m = (k + 8) % 12;
    G.filas.push_back({m + 1.0, M[m][1] ? M[m][0] / M[m][1] : NaN, M[m][3] ? M[m][2] / M[m][3] : NaN});
    G.rotulos.push_back(N[m]);
  }
  if (s.n) {
    r.graficos.push_back({"Caudal observado y simulado", "caudal", "t", "lineal", {{"p", "barras", true}, {"o", "linea"}, {"s", "linea"}}});
    r.graficos.push_back({"Caudal medio de cada mes", "regimen", "m", "clases", {{"s", "barras"}, {"o", "linea"}}});
  } else {
    r.graficos.push_back({"Caudal simulado", "caudal", "t", "lineal", {{"p", "barras", true}, {"s", "linea"}}});
    r.graficos.push_back({"Caudal medio de cada mes", "regimen", "m", "clases", {{"s", "barras"}}});
  }
}
Resultado simula(const Mensual& m, const Datos& d) {
  Resultado r;
  const SerieM s = meses(d);
  const size_t w = d.ent("calentamiento");
  if (w + 1 > s.P.size()) throw Error("dato", "El calentamiento es más largo que la serie.", "calentamiento");
  Vec x;
  for (auto& p : m.par) x.push_back(d.num(p.id));
  const Vec q = m.f(s.P, s.E, x, s.mes);
  if (const Ajuste a = ajuste(s.Q, q, w, q.size()); a.n >= 6) r.da("nse", "NSE", "", a.nse), r.da("kge", "KGE", "", a.kge), r.da("pbias", "PBIAS", "%", a.pbias);
  salida(r, s, q, w);
  r.principal = "medio";
  return r;
}
Resultado ajusta(const Mensual& m, const Datos& d, Contexto& ctx) {
  Resultado r;
  const SerieM s = meses(d);
  const size_t w = d.ent("calentamiento"), N = s.P.size();
  if (w + 12 > N) throw Error("pocos_datos", "La serie es muy corta para calibrar.", "meses");
  const size_t c = w + (size_t)((N - w) * d.num("parte") / 100);
  if (ajuste(s.Q, s.Q, w, c).n < 12) throw Error("pocos_datos", "Hacen falta al menos 12 meses con caudal medido en el tramo de calibración.", "meses");
  auto de = [&](const Vec& u) {
    Vec x;
    for (size_t k = 0; k < m.par.size(); k++) x.push_back(real(m.par[k], u[k]));
    return x;
  };
  const bool nse = d.op("objetivo") == "nse";
  auto B = busca("de", [&](const Vec& u) { const Ajuste a = ajuste(s.Q, m.f(s.P, s.E, de(u), s.mes), w, c); return nse ? a.nse : a.kge; }, Vec(m.par.size(), 0), Vec(m.par.size(), 1), d.ent("evaluaciones"), ctx);
  const Vec x = de(B.x), q = m.f(s.P, s.E, x, s.mes);
  for (size_t k = 0; k < x.size(); k++) {
    r.da(m.par[k].id, m.par[k].nombre, m.par[k].unidad, x[k]);
    if (B.x[k] < 1e-3 || B.x[k] > 1 - 1e-3) r.avisa("aviso", m.par[k].id + " quedó en el borde de su intervalo: el modelo no encaja bien o falta información.");
  }
  const Ajuste a = ajuste(s.Q, q, w, c), b = ajuste(s.Q, q, c, N);
  r.da("nse_c", "NSE en calibración", "", a.nse), r.da("kge_c", "KGE en calibración", "", a.kge), r.da("pbias_c", "PBIAS en calibración", "%", a.pbias);
  if (b.n >= 6)
    r.da("nse_v", "NSE en comprobación", "", b.nse), r.da("kge_v", "KGE en comprobación", "", b.kge), r.da("pbias_v", "PBIAS en comprobación", "%", b.pbias);
  else
    r.avisa("aviso", "Sin tramo de comprobación no se sabe si el modelo predice.", "parte");
  if (a.kge < .5 || (b.n >= 6 && b.kge < .5)) r.avisa("grave", "KGE menor que 0.5: el modelo no reproduce bien esta cuenca.");
  r.principal = b.n >= 6 ? "kge_v" : "kge_c";
  salida(r, s, q, w);
  r.paso("Búsqueda", "Evolución diferencial", std::to_string(B.n) + " simulaciones, semilla " + std::to_string(ctx.semilla));
  return r;
}

// ---------- Lutz Scholz
// Lluvia efectiva del mes: polinomio hasta el límite y recta después. Curvas I, II y III
double efectiva(int c, double p) {
  static const double A[3][6] = {{-.018, -.0185, .001105, -1204e-8, 144e-9, -285e-12}, {-.0213, .1358, -.002296, 4349e-8, -89e-9, -879e-13}, {-.028, .2756, -.004103, 5534e-8, 124e-9, -142e-11}};
  static const double L[3] = {177.8, 152.4, 127}, R[3] = {120.6, 86.4, 59.7};
  if (p > L[c]) return p - R[c];
  double s = 0;
  for (int k = 5; k >= 0; k--) s = s * p + A[c][k];
  return std::clamp(s, 0.0, p);
}
Resultado lutz(const Datos& d, Contexto& ctx) {
  Resultado r;
  auto T = d.tabla("anio");
  if (T.size() != 12) throw Error("dato", "Hacen falta los 12 meses del año promedio, de enero a diciembre.", "anio");
  const double AR = d.num("area");
  Vec P, E;
  for (auto& f : T) {
    if (!(f[0] >= 0) || !(f[1] >= 0)) throw Error("dato", "Cada mes necesita su lluvia y su evapotranspiración.", "anio");
    P.push_back(f[0]), E.push_back(f[1]);
  }
  const double Pa = suma(P), Ea = suma(E);
  // Coeficiente de escorrentía del año
  const double Dt = Pa / std::sqrt(1 + std::pow(Pa / Ea, 2)), Ct = 1 - Dt / Pa, Cm = 3.16e12 * std::pow(Pa, -.571) * std::pow(Ea, -3.686), Dm = -1380 + .872 * Pa + 1.032 * Ea, Cd = 1 - Dm / Pa;
  const std::string co = d.op("coeficiente");
  const double C = co == "propio" ? d.num("C") : co == "mision" ? Cm : co == "deficit" ? Cd : Ct;
  r.da("C", "Coeficiente de escorrentía usado", "", C);
  r.da("C_turc", "C por Turc y Pike", "", Ct);
  r.da("C_mision", "C por la Misión Alemana", "", Cm);
  r.da("C_deficit", "C por el déficit de escurrimiento", "", Cd);
  if (!(C > 0) || C >= 1) throw Error("dato", "El coeficiente de escorrentía sale " + cifra(C, 3) + ", fuera de 0 a 1. Estas fórmulas son para la sierra: elija otra o escriba un valor propio.", "coeficiente");
  if (Pa < 400) r.avisa("aviso", "Llueven " + cifra(Pa, 3) + " mm al año. El método se hizo para la sierra, con más lluvia: compruebe el resultado con un caudal medido.");
  if (const double lo = std::min({Ct, Cm, Cd}), hi = std::max({Ct, Cm, Cd}); hi - lo > .25) r.avisa("aviso", "Las tres fórmulas del coeficiente de escorrentía no coinciden: van de " + cifra(lo, 2) + " a " + cifra(hi, 2) + ".", "coeficiente");
  // Dos curvas que encierran C
  Vec S(3, 0);
  for (int c = 0; c < 3; c++)
    for (double p : P) S[c] += efectiva(c, p);
  const double meta = C * Pa;
  double w[3] = {0, 0, 0};
  if (meta <= S[0]) w[0] = S[0] > 0 ? meta / S[0] : 0;
  else if (meta <= S[1]) w[1] = (meta - S[0]) / (S[1] - S[0]), w[0] = 1 - w[1];
  else if (meta <= S[2]) w[2] = (meta - S[1]) / (S[2] - S[1]), w[1] = 1 - w[2];
  else w[2] = S[2] > 0 ? meta / S[2] : 0;
  auto pe = [&](double p) { return std::min(p, w[0] * efectiva(0, p) + w[1] * efectiva(1, p) + w[2] * efectiva(2, p)); };
  // Agua que se guarda en los meses de lluvia y sale en los secos
  static const std::map<std::string, double> K{{"muy_rapido", .034}, {"rapido", .03}, {"medio", .026}, {"lento", .023}};
  const double a = d.op("agotamiento") == "propio" ? d.num("a") : -.00252 * std::log(AR) + K.at(d.op("agotamiento")), Re = d.num("retencion");
  if (!(a > 0)) throw Error("dato", "El coeficiente de agotamiento sale negativo para esta área. Escríbalo usted.", "agotamiento");
  static const std::map<std::string, std::array<double, 6>> AB{{"cusco", {0, 5, 35, 40, 20, 0}}, {"huancavelica", {10, 0, 35, 30, 20, 5}}, {"junin", {10, 0, 25, 30, 30, 5}}, {"cajamarca", {25, -5, 0, 20, 25, 35}}};
  const auto& ab = AB.at(d.op("region"));
  Vec G(12, 0), A(12, 0), CM(12), EF(12);
  double t = 0, sb = 0;
  for (int m = 4; m <= 9; m++) t += dias_de(m), G[m - 1] = std::exp(-a * t), sb += G[m - 1];
  auto& Y = r.tabla("medio", "Año promedio", {{"m", "Mes", ""}, {"p", "Lluvia", "mm"}, {"pe", "Lluvia efectiva", "mm"}, {"g", "Sale de lo guardado", "mm"}, {"ab", "Se guarda", "mm"}, {"cm", "Caudal", "mm"}, {"q", "Caudal", "m³/s"}});
  static const char* N[12] = {"Ene", "Feb", "Mar", "Abr", "May", "Jun", "Jul", "Ago", "Set", "Oct", "Nov", "Dic"};
  // No se puede guardar más de lo que escurre en el mes
  double qa = 0, gu = 0;
  for (int m = 0; m < 12; m++) EF[m] = pe(P[m]);
  for (int k = 0; k < 6; k++) gu += A[(9 + k) % 12] = std::min(ab[k] / 100 * Re, EF[(9 + k) % 12]);
  gu = std::max(0.0, gu);
  for (int m = 0; m < 12; m++) CM[m] = std::max(0.0, EF[m] + (G[m] *= gu / sb) - A[m]);
  for (int k = 0; k < 12; k++) {
    const int m = (k + 8) % 12;
    const double q = CM[m] * AR / 86.4 / dias_de(m + 1);
    qa += q * dias_de(m + 1) / 365.25;
    Y.filas.push_back({m + 1.0, P[m], EF[m], G[m], A[m], CM[m], q});
    Y.rotulos.push_back(N[m]);
  }
  if (gu < .98 * Re) r.avisa("nota", "La cuenca no llega a guardar " + cifra(Re, 3) + " mm: escurre poca agua en los meses de lluvia y solo guarda " + cifra(gu, 3) + " mm. Si el río no se seca en diciembre o enero, baje ese valor.", "retencion");
  r.da("medio", "Caudal medio del año", "m³/s", qa);
  r.da("lamina", "Escurre en el año", "mm", suma(CM));
  r.da("guarda", "Agua que se guarda y sale en los meses secos", "mm", gu);
  r.da("a_usado", "Coeficiente de agotamiento", "1/día", a);
  // Regresión del año promedio: CMₜ = B1 + B2·CMₜ₋₁ + B3·PEₜ
  std::vector<Vec> X;
  for (int m = 0; m < 12; m++) X.push_back({1, CM[(m + 11) % 12], EF[m]});
  const Vec B = minimos_cuadrados(X, CM);
  double se = 0, st = 0;
  const double cm = media(CM);
  for (int m = 0; m < 12; m++) se += std::pow(CM[m] - B[0] - B[1] * X[m][1] - B[2] * EF[m], 2), st += std::pow(CM[m] - cm, 2);
  const double r2 = st > 0 ? 1 - se / st : 0, sg = std::sqrt(se / 9);
  r.da("B1", "B1, término fijo", "mm", B[0]), r.da("B2", "B2, del mes anterior", "", B[1]), r.da("B3", "B3, de la lluvia efectiva", "", B[2]), r.da("r2", "r² de la regresión", "", r2);
  if (const Vec L = d.tiene("lluvia") ? d.lista("lluvia") : Vec{}; !L.empty()) {
    const int m0 = d.ent("mes_inicial");
    const bool azar = d.op("azar") == "si";
    Azar g(ctx.semilla);
    double q0 = CM[(m0 + 10) % 12], s = 0, sd = 0;
    auto& Z = r.tabla("extendida", "Caudal de cada mes", {{"t", "Mes", ""}, {"m", "Mes del año", ""}, {"p", "Lluvia", "mm"}, {"pe", "Lluvia efectiva", "mm"}, {"q", "Caudal", "m³/s"}});
    for (size_t i = 0; i < L.size(); i++) {
      if (std::isnan(L[i])) throw Error("falta_dato", "Falta la lluvia del mes " + std::to_string(i + 1) + ".", "lluvia");
      const int m = (m0 - 1 + (int)i) % 12 + 1;
      const double e = pe(L[i]);
      q0 = std::max(0.0, B[0] + B[1] * q0 + B[2] * e + (azar ? g.n() * sg * std::sqrt(std::max(0.0, 1 - r2)) : 0));
      const double q = q0 * AR / 86.4 / dias_de(m);
      Z.filas.push_back({i + 1.0, (double)m, L[i], e, q});
      s += q * dias_de(m), sd += dias_de(m);
    }
    r.da("medio_ext", "Caudal medio de la serie", "m³/s", s / sd);
    r.graficos.push_back({"Caudal de cada mes", "extendida", "t", "lineal", {{"p", "barras", true}, {"q", "linea"}}});
  }
  r.graficos.insert(r.graficos.begin(), {"Año promedio", "medio", "m", "clases", {{"q", "barras"}}});
  r.graficos.push_back({"De dónde sale el agua del año promedio", "medio", "m", "clases", {{"pe", "barras"}, {"g", "barras"}, {"ab", "linea"}}});
  r.principal = "medio";
  r.paso("Coeficiente de escorrentía", "C = 1 − D/P", "C = " + cifra(C, 3));
  r.paso("Lluvia efectiva", "PE = Σ wⱼ·PEⱼ(P), con Σ PE = C·P", "pesos " + cifra(w[0], 3) + ", " + cifra(w[1], 3) + " y " + cifra(w[2], 3));
  r.paso("Agotamiento", "a = −0.00252·ln(AR) + k;  bᵢ = e^(−a·tᵢ);  Gᵢ = R·bᵢ/Σb", "a = " + cifra(a, 3) + " 1/día");
  r.paso("Balance del mes", "CM = PE + G − A", "Σ CM = " + cifra(suma(CM), 4) + " mm");
  r.paso("Serie", "CMₜ = B1 + B2·CMₜ₋₁ + B3·PEₜ + z·S·√(1 − r²)", "S = " + cifra(sg, 3) + " mm, r² = " + cifra(r2, 3));
  return r;
}

// ---------- Caudal sin estación de aforo
// GR4J con muchos juegos de parámetros. Se quedan los que respetan lo que se sabe de la cuenca; con ellos sale una banda.
const std::vector<Par>& publicados() {  // intervalos donde caen 8 de cada 10 cuencas de Perrin et al. (2003)
  static const std::vector<Par> P{{"X1", "X1, almacén de producción", "mm", 350, 100, 1200, true}, {"X2", "X2, intercambio de agua", "mm/día", 0, -5, 3}, {"X3", "X3, almacén de tránsito", "mm", 90, 20, 300, true}, {"X4", "X4, tiempo del hidrograma unitario", "días", 1.7, 1.1, 2.9, true}};
  return P;
}
Resultado sin_aforo(const Datos& d, Contexto& ctx) {
  Resultado r;
  const double A = d.num("area"), k = A / 86.4, W0 = d.num("ganancia");
  const int ini = d.ent("inicio");
  if (!fecha_valida(ini)) throw Error("dato", "La fecha de inicio debe ser AAAAMMDD, por ejemplo 19810101.", "inicio");
  Vec P, E;
  for (auto& f : d.tabla("series")) {
    if (std::isnan(f[0]) || std::isnan(f[1])) throw Error("falta_dato", "El día " + std::to_string(P.size() + 1) + " no tiene lluvia o ETP. El modelo no admite huecos en las entradas.", "series");
    if (f[0] < 0 || f[1] < 0) throw Error("dato", "El día " + std::to_string(P.size() + 1) + " tiene lluvia o ETP negativa.", "series");
    P.push_back(f[0]), E.push_back(f[1]);
  }
  const int N = P.size();
  if (N < 365) throw Error("pocos_datos", "Hace falta al menos un año de datos.", "series");
  // Antes del primer día se repiten los primeros años de la propia serie, para que los almacenes no arranquen al azar
  const int sp = std::min(N, d.ent("calentamiento"));
  Vec PP0(P.begin(), P.begin() + sp), EE(E.begin(), E.begin() + sp);
  PP0.insert(PP0.end(), P.begin(), P.end()), EE.insert(EE.end(), E.begin(), E.end());
  const long z0 = dia_corrido(ini / 10000, ini / 100 % 100, ini % 100);
  std::vector<int> mes(N), anio(N);
  for (int i = 0; i < N; i++) {
    const Fecha f = fecha(z0 + i);
    mes[i] = f.m - 1, anio[i] = f.a;
  }
  double Pt = 0, Et = 0;
  for (int i = 0; i < N; i++) Pt += P[i], Et += E[i];
  const double an = N / 365.25, Pa = Pt / an, Ea = Et / an;
  if (!(Pa > 0)) throw Error("dato", "La serie no tiene lluvia.", "series");
  const std::string sa = d.op("saber");
  Vec qm;
  double Qm = NaN;
  if (sa == "medio") Qm = d.num("q_medio") / k;
  if (sa == "meses") {
    qm = d.lista("q_meses");
    if (qm.size() != 12) throw Error("dato", "Hacen falta 12 caudales, de enero a diciembre.", "q_meses");
    Qm = 0;
    for (int m = 0; m < 12; m++) {
      if (!(qm[m] >= 0)) throw Error("dato", "Falta el caudal de un mes.", "q_meses");
      qm[m] /= k, Qm += qm[m] * dias_de(m + 1) / 365.25;
    }
  }
  const double tol = sa == "medio" || sa == "meses" ? d.num("tolerancia") / 100 : 0;
  struct Juego {
    Vec x;  // X1..X4 y el factor de la lluvia
    double q = 0, F = 0, peso = 1;
    std::array<double, 12> m{};
  };
  std::array<double, 12> nm{};
  for (int i = 0; i < N; i++) nm[mes[i]]++;
  auto corre = [&](Juego& j, Vec* sale = nullptr) {
    Vec p;
    if (j.x[4] != 1) {
      p = PP0;
      for (double& v : p) v *= j.x[4];
    }
    Vec q = gr4j(j.x[4] != 1 ? p : PP0, EE, {j.x[0], j.x[1], j.x[2], j.x[3]}, &j.F);
    q.erase(q.begin(), q.begin() + sp);
    j.q = 0, j.m.fill(0);
    for (int i = 0; i < N; i++) j.q += q[i], j.m[mes[i]] += q[i];
    j.q /= N;
    for (int m = 0; m < 12; m++) j.m[m] /= std::max(1.0, nm[m]);
    j.F /= (N + sp) / 365.25;  // mm/año
    if (sale) *sale = std::move(q);
  };
  std::vector<std::pair<double, Juego>> cerca;  // con los meses conocidos: los que dan el volumen, aunque no su reparto
  double reparto = 0;
  // Error con lo que se sabe: del volumen y, si hay meses, de su reparto
  auto lejos = [&](const Juego& j) {
    double e = std::fabs(j.q / Qm - 1);
    if (!qm.empty()) {
      double s = 0;
      for (int m = 0; m < 12; m++) s += std::pow(j.m[m] - qm[m], 2) / 12;
      e = std::max(e, .5 * std::sqrt(s) / Qm);
    }
    return e;
  };
  std::vector<Juego> J;
  const auto& PP = publicados();
  const int n = d.ent("muestras");
  double fmax = 1;
  int probados = 0, ajenos = 0;
  if (sa == "vecinas") {
    for (auto& f : d.tabla("vecinas")) {
      if (std::isnan(f[0]) || std::isnan(f[1]) || std::isnan(f[2]) || std::isnan(f[3]) || f[0] <= 0 || f[2] <= 0 || f[3] < .5) throw Error("dato", "Cada cuenca vecina necesita X1, X2, X3 y X4 de GR4J.", "vecinas");
      Juego j;
      j.x = {f[0], f[1], f[2], f[3], 1};
      j.peso = std::isnan(f[4]) ? 1 : f[4];
      J.push_back(j);
    }
    if (J.empty()) throw Error("falta_dato", "Falta al menos una cuenca vecina.", "vecinas");
    en_paralelo((int)J.size(), [&](int a, int b) { for (int i = a; i < b; i++) corre(J[i]); }, 1);
    probados = J.size();
  } else {
    for (int vuelta = 0; vuelta < 6; vuelta++) {  // la primera con la lluvia tal cual; las otras, corrigiéndola
      Azar g(ctx.semilla + vuelta);
      auto U = hipercubo(n, 5, g);
      std::vector<Juego> V(n);
      for (int a = 0; a < n; a += 128) {
        ctx.informa(.8 * (1 - std::pow(.5, vuelta + (double)a / n)));
        en_paralelo(std::min(128, n - a), [&](int u, int v) {
          for (int i = a + u; i < a + v; i++) {
            for (int c = 0; c < 4; c++) V[i].x.push_back(real(PP[c], U[i][c]));
            V[i].x.push_back(vuelta ? std::exp(U[i][4] * std::log(4.0)) : 1);  // entre 1 y 4 veces la lluvia
            corre(V[i]);
          }
        }, 1);
      }
      probados += n;
      if (vuelta < 2) J.clear(), ajenos = 0;
      for (auto& j : V) {
        if (j.F > W0 / 100 * Pa * j.x[4]) {
          ajenos++;
          continue;
        }
        if (!qm.empty() && std::fabs(j.q / Qm - 1) <= tol) cerca.push_back({lejos(j), j});
        if (sa == "nada" || lejos(j) <= tol) J.push_back(std::move(j));
      }
      if (sa == "nada" || J.size() >= 30) break;
      if (vuelta == 5 && J.size() >= 10) break;
      if (vuelta == 5 && cerca.size() >= 10) {  // ninguno reparte el agua como el río: quedan los que más se acercan
        std::stable_sort(cerca.begin(), cerca.end(), [](auto& a, auto& b) { return a.first < b.first; });
        cerca.resize(std::min<size_t>(30, cerca.size()));
        J.clear();
        for (auto& c : cerca) J.push_back(c.second);
        reparto = 200 * cerca.back().first;
        break;
      }
      if (vuelta == 5) throw Error("no_converge", "Ni multiplicando la lluvia por 4 se llega a ese caudal con esta cuenca. Revise el caudal, el área y las unidades de la lluvia.", "q_medio");
      fmax = 4;
    }
  }
  if (J.empty()) throw Error("no_converge", "Ningún juego de parámetros respeta los límites. Suba el agua que puede entrar de otra cuenca.", "ganancia");
  // Con demasiados juegos bastan los primeros: vienen de un muestreo parejo
  if (J.size() > 400) J.resize(400);
  ctx.informa(.82);
  std::vector<std::vector<float>> S(J.size());
  en_paralelo((int)J.size(), [&](int a, int b) {
    for (int i = a; i < b; i++) {
      Vec q;
      corre(J[i], &q);
      S[i].assign(q.begin(), q.end());
    }
  }, 1);
  ctx.informa(.92);
  double sw = 0;
  for (auto& j : J) sw += j.peso;
  auto cu = [&](std::vector<std::pair<double, double>>& v, double p) {  // cuantil con pesos
    std::sort(v.begin(), v.end());
    double c = 0;
    for (auto& [x, u] : v)
      if ((c += u / sw) >= p - 1e-12) return x;
    return v.back().first;
  };
  auto tres = [&](auto f) {
    std::vector<std::pair<double, double>> v;
    for (size_t i = 0; i < J.size(); i++) v.push_back({f(i), J[i].peso});
    const double a = cu(v, .1), b = cu(v, .5), c = cu(v, .9);
    return std::array<double, 3>{a, b, c};
  };
  // El juego representativo: el que menos se aparta del año mediano. Así la serie conserva sus crecidas
  std::array<std::array<double, 3>, 12> R;
  for (int m = 0; m < 12; m++) R[m] = tres([&](size_t i) { return J[i].m[m]; });
  const auto qT = tres([&](size_t i) { return J[i].q; });
  size_t b = 0;
  double dm = INF;
  const double ep = 1e-4 + .02 * qT[1];
  const auto fT = tres([&](size_t i) { return J[i].x[4]; });
  for (size_t i = 0; i < J.size(); i++) {
    if (J[i].x[4] < fT[0] || J[i].x[4] > fT[2]) continue;
    double e = 12 * std::pow(std::log((J[i].q + ep) / (qT[1] + ep)), 2);
    for (int m = 0; m < 12; m++) e += std::pow(std::log((J[i].m[m] + ep) / (R[m][1] + ep)), 2);
    if (e < dm) dm = e, b = i;
  }
  const Juego& B = J[b];
  r.da("medio", "Caudal medio generado", "m³/s", B.q * k);
  r.da("medio_lo", "Caudal medio, límite bajo", "m³/s", qT[0] * k);
  r.da("medio_hi", "Caudal medio, límite alto", "m³/s", qT[2] * k);
  r.da("lamina", "Escurre en el año", "mm", B.q * 365.25);
  r.da("coef", "Parte de la lluvia que escurre", "", B.q * 365.25 / Pa);
  r.da("aridez", "ETP entre lluvia", "", Ea / Pa);
  const double Dt = Pa / std::sqrt(1 + std::pow(Pa / Ea, 2)), fu = 1 + Ea / Pa - std::pow(1 + std::pow(Ea / Pa, 2.6), 1 / 2.6);
  r.da("q_turc", "Caudal medio según Turc y Pike", "m³/s", (Pa - Dt) / 365.25 * k);
  r.da("q_fu", "Caudal medio según Budyko y Fu", "m³/s", Pa * (1 - fu) / 365.25 * k);
  r.da("juegos", "Juegos de parámetros aceptados", "", J.size());
  for (int c = 0; c < 4; c++) r.da(PP[c].id, PP[c].nombre + ", del caudal generado", PP[c].unidad, B.x[c]);
  r.da("factor_lluvia", "Lluvia multiplicada por", "", B.x[4]);
  r.da("intercambio", "Agua que entra (+) o sale (−) bajo tierra", "mm/año", B.F);
  r.principal = "medio";
  // Tablas
  auto& D = r.tabla("diaria", "Caudal diario generado", {{"f", "Fecha", ""}, {"p", "Lluvia", "mm"}, {"lo", "Límite bajo", "m³/s"}, {"m", "Generado", "m³/s"}, {"hi", "Límite alto", "m³/s"}});
  D.filas.resize(N);
  en_paralelo(N, [&](int a, int c) {
    std::vector<std::pair<double, double>> v(J.size());
    for (int t = a; t < c; t++) {
      for (size_t i = 0; i < J.size(); i++) v[i] = {S[i][t], J[i].peso};
      const double lo = cu(v, .1), hi = cu(v, .9);
      const Fecha f = fecha(z0 + t);
      D.filas[t] = {(double)(f.a * 10000 + f.m * 100 + f.d), P[t], lo * k, S[b][t] * k, hi * k};
    }
  });
  static const char* NM[12] = {"Ene", "Feb", "Mar", "Abr", "May", "Jun", "Jul", "Ago", "Set", "Oct", "Nov", "Dic"};
  auto& G = r.tabla("regimen", "Caudal medio de cada mes", {{"m", "Mes", ""}, {"lo", "Límite bajo", "m³/s"}, {"q", "Generado", "m³/s"}, {"hi", "Límite alto", "m³/s"}, {"s", "Conocido", "m³/s"}});
  for (int c = 0; c < 12; c++) {
    const int m = (c + 8) % 12;
    G.filas.push_back({m + 1.0, R[m][0] * k, B.m[m] * k, R[m][2] * k, qm.empty() ? NaN : qm[m] * k});
    G.rotulos.push_back(NM[m]);
  }
  auto& C = r.tabla("duracion", "Curva de duración", {{"e", "Tiempo que se iguala o supera", "%"}, {"lo", "Límite bajo", "m³/s"}, {"q", "Generado", "m³/s"}, {"hi", "Límite alto", "m³/s"}});
  for (auto& s : S) std::sort(s.begin(), s.end(), std::greater<>());  // desde aquí S ya no está en orden de fecha
  auto en = [&](size_t i, double e) { return (double)S[i][std::min<int>(N - 1, (int)(N * e / 100))]; };
  double q75 = NaN, q95 = NaN;
  for (int c = 1; c < 200; c++) {
    const double e = c / 2.0;
    const auto v = tres([&](size_t i) { return en(i, e); });
    C.filas.push_back({e, v[0] * k, en(b, e) * k, v[2] * k});
    if (e == 75) q75 = en(b, e) * k;
    if (e == 95) q95 = en(b, e) * k;
  }
  r.da("q75", "Caudal al 75 % de persistencia", "m³/s", q75);
  r.da("q95", "Caudal al 95 % de persistencia", "m³/s", q95);
  auto& Y = r.tabla("anual", "Caudal medio de cada año", {{"a", "Año", ""}, {"p", "Lluvia", "mm"}, {"q", "Generado", "m³/s"}});
  for (int i = 0; i < N;) {
    int j = i;
    double p = 0, q = 0;
    for (; j < N && anio[j] == anio[i]; j++) p += P[j], q += D.filas[j][3];
    if (j - i >= 365) Y.filas.push_back({(double)anio[i], p, q / (j - i)});
    i = j;
  }
  std::vector<Columna> cm{{"a", "Año", ""}};
  for (int m = 0; m < 12; m++) cm.push_back({"m" + std::to_string(m + 1), NM[m], "m³/s"});
  cm.push_back({"q", "Media", "m³/s"});
  auto& ME = r.tabla("mensual", "Caudal generado de cada mes", cm);
  for (int i = 0; i < N;) {
    Vec f(14, NaN);
    f[0] = anio[i];
    double s = 0;
    int j = i, n12 = 0;
    for (; j < N && anio[j] == anio[i];) {
      const int m = mes[j], di = dias_mes(anio[j], m + 1);
      double q = 0;
      int c = 0;
      for (; j < N && mes[j] == m && anio[j] == anio[i]; j++) q += D.filas[j][3], c++;
      if (c == di) f[m + 1] = q / c, s += q, n12++;
    }
    if (n12 == 12) f[13] = s / (j - i);
    ME.filas.push_back(f);
    i = j;
  }
  auto& Q = r.tabla("parametros", "Parámetros aceptados", {{"n", "Parámetro", ""}, {"lo", "Límite bajo", ""}, {"m", "Mediana", ""}, {"hi", "Límite alto", ""}, {"v", "Del caudal generado", ""}});
  for (int c = 0; c < (fmax > 1 ? 5 : 4); c++) {
    const auto v = tres([&](size_t i) { return J[i].x[c]; });
    Q.filas.push_back({c + 1.0, v[0], v[1], v[2], B.x[c]});
    Q.rotulos.push_back(c < 4 ? PP[c].id : "Factor de la lluvia");
  }
  r.graficos.push_back({"Caudal diario generado", "diaria", "f", "fecha", {{"p", "barras", true}, {"lo", "banda_inf"}, {"hi", "banda_sup"}, {"m", "linea"}}});
  std::vector<SerieG> sg{{"lo", "banda_inf"}, {"hi", "banda_sup"}, {"q", "linea"}};
  r.graficos.push_back({"Curva de duración", "duracion", "e", "semilog", sg});
  if (!qm.empty()) sg.push_back({"s", "puntos"});
  r.graficos.push_back({"Caudal medio de cada mes", "regimen", "m", "clases", sg});
  r.graficos.push_back({"Caudal medio de cada año", "anual", "a", "lineal", {{"q", "barras"}}});
  // Avisos
  if (sa == "nada") {
    r.avisa("aviso", "Es un caudal simulado, no medido. La banda va de " + cifra(qT[0] * k, 2) + " a " + cifra(qT[2] * k, 2) + " m³/s de caudal medio. Con un solo caudal conocido, aunque sea el medio del año, se estrecha mucho.");
    if (Ea / Pa > 2) r.avisa("aviso", "La cuenca es seca: la ETP es " + cifra(Ea / Pa, 2) + " veces la lluvia. En cuencas así el volumen generado puede equivocarse varias veces. No lo use para diseñar sin un caudal de apoyo.");
  } else
    r.avisa("aviso", "Es un caudal simulado, no medido. " + std::string(sa == "vecinas" ? "Vale tanto como se parezcan las cuencas vecinas a esta." : "Su volumen viene del caudal que usted dio; el reparto en el tiempo lo pone el modelo."));
  if (fmax > 1) {
    r.avisa("aviso", "Con la lluvia dada no se llega a ese caudal. Hubo que multiplicarla por " + cifra(B.x[4], 2) + " (entre " + cifra(fT[0], 2) + " y " + cifra(fT[2], 2) + "). Puede que la lluvia esté subestimada en la parte alta, o que llegue agua de otra cuenca.", "series");
  }
  if (reparto > 0) r.avisa("aviso", "Ningún juego de parámetros reparte el agua en el año como los 12 caudales que dio. Se usan los " + std::to_string(J.size()) + " que más se acercan: dan el volumen, y cada mes se aparta en promedio hasta " + cifra(reparto, 2) + " % del caudal medio.", "q_meses");
  if (sa == "vecinas" && J.size() < 3) r.avisa("aviso", "Con menos de tres cuencas vecinas la banda no dice mucho.", "vecinas");
  r.paso("Muestreo", "GR4J con X1, X2, X3 y X4 dentro de los intervalos publicados", std::to_string(probados) + " juegos probados, semilla " + std::to_string(ctx.semilla));
  r.paso("Se descartan", "agua que entra > " + cifra(W0, 3) + " % de la lluvia", std::to_string(ajenos) + " juegos");
  if (tol > 0) r.paso("Se aceptan", "|Q/Q_conocido − 1| ≤ " + cifra(100 * tol, 3) + " %", std::to_string(J.size()) + " juegos");
  r.paso("Caudal generado", "el juego cuyo año medio se parece más al mediano", "X1 = " + cifra(B.x[0], 4) + ", X2 = " + cifra(B.x[1], 3) + ", X3 = " + cifra(B.x[2], 4) + ", X4 = " + cifra(B.x[3], 3));
  return r;
}
}  // namespace

void inscribe_mensual(Registro& R) {
  // Ejemplo: 8 años de una cuenca de la sierra, con caudal inventado a partir del propio modelo
  std::vector<Vec> S, DD, AN;
  Vec L;
  {
    Azar g(23);
    Vec P, E;
    static const double PM[12] = {118, 124, 112, 52, 14, 5, 4, 9, 28, 55, 62, 96}, EM[12] = {98, 88, 96, 92, 88, 80, 84, 92, 98, 106, 104, 100};
    for (int i = 0; i < 96; i++) P.push_back(std::round(10 * PM[i % 12] * std::exp(.3 * g.n() - .045)) / 10), E.push_back(EM[i % 12]);
    const Vec q = gr2m(P, E, {420, .9}, 1);
    for (int i = 0; i < 96; i++) S.push_back({P[i], E[i], std::round(1000 * q[i] * 375.354 / 86.4 / dias_de(i % 12 + 1) * (1 + .1 * g.n())) / 1000});
    for (int m = 0; m < 12; m++) AN.push_back({PM[m], EM[m]});
    for (int i = 0; i < 36; i++) L.push_back(P[i]);
    for (int i = 0; i < 1461; i++) {
      const double e = 3 + .4 * std::sin(2 * PI * (i - 260) / 365.25), m = std::max(0.0, std::cos(2 * PI * (i - 45) / 365.25));
      DD.push_back({g.u() < .08 + .6 * m ? std::round(-10 * (1.5 + 7 * m) * std::log(g.u())) / 10 : 0, std::round(100 * e) / 100});
    }
  }
  const auto T = tabla("meses", "Series mensuales", {{"p", "Lluvia", "mm"}, {"e", "ETP", "mm"}, {"q", "Observado", "m³/s"}}, S), A = numero("area", "Área de la cuenca", "km²", 375.354, .01, 200000);
  const auto MI = entero("mes_inicial", "Mes del primer dato", "", 1, 1, 12).usual(), W = entero("calentamiento", "Meses de calentamiento", "meses", 12, 0, 120).usual();
  const Fuente KGE{"Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91.", "10.1016/j.jhydrol.2009.08.003"},
      LLAUCA{"Llauca, H., Lavado-Casimiro, W., Montesinos, C., Santini, W. y Rau, P. (2021). PISCO_HyM_GR2M: a model of monthly water balance in Peru (1981-2020). Water, 13, 1048.", "10.3390/w13081048"};
  for (auto& m : mensuales()) {
    std::vector<Entrada> e{T, A};
    for (auto& p : m.par) e.push_back(numero(p.id, p.nombre, p.unidad, p.ejemplo, p.lo / 2, p.hi * (p.hi > 1 && p.hi < 2 ? 1.4 : p.hi == 1 ? 1 : 3)).exige_origen());
    e.push_back(MI), e.push_back(W);
    auto F = m.fuentes;
    if (m.id == "gr2m") F.push_back(LLAUCA);
    R.inscribe({"mod." + m.id, m.nombre + ": simular", M_, "Lluvia-caudal mensual", m.proposito, m.ecuacion, e, m.supuestos, m.limites, F}, [&m](const Datos& d, Contexto&) { return simula(m, d); });
    F.push_back(KGE);
    R.inscribe({"mod." + m.id + "_ajustar", m.nombre + ": calibrar y comprobar", M_, "Lluvia-caudal mensual", "Busca los " + std::to_string(m.par.size()) + " parámetros con una parte de los meses y los comprueba con la otra.", "máx KGE = 1 − √[(r − 1)² + (α − 1)² + (β − 1)²]",
                {T, A, opcion("objetivo", "Que se parezca en", {{"kge", "Todo el caudal (KGE)"}, {"nse", "Los meses altos (NSE)"}}).usual(), numero("parte", "Parte de la serie para calibrar", "%", 60, 20, 100).usual(), entero("evaluaciones", "Simulaciones de la búsqueda", "", 3000, 200, 200000).usual(), MI, W}, m.supuestos, m.limites, F},
               [&m](const Datos& d, Contexto& x) { return ajusta(m, d, x); });
  }
  R.inscribe({"mod.lutz_scholz", "Lutz Scholz: caudales mensuales de la sierra", M_, "Sin estación de aforo", "Caudal de cada mes desde la lluvia, con coeficientes para la sierra peruana. Muy usado en cuencas sin aforos.", "CM = PE + G − A",
              {tabla("anio", "Año promedio, de enero a diciembre", {{"p", "Lluvia", "mm"}, {"e", "ETP", "mm"}}, AN), A,
               opcion("coeficiente", "Coeficiente de escorrentía", {{"turc", "Turc y Pike"}, {"mision", "Misión Alemana"}, {"deficit", "Déficit de escurrimiento"}, {"propio", "Lo doy yo"}}).usual(), numero("C", "Coeficiente de escorrentía", "", .4, .01, .99).si("coeficiente=propio"),
               opcion("agotamiento", "La cuenca se seca", {{"medio", "A velocidad media"}, {"muy_rapido", "Muy rápido: más de 10 °C y poca vegetación"}, {"rapido", "Rápido"}, {"lento", "Despacio: pastos y suelos que guardan agua"}, {"propio", "Lo doy yo"}}).usual(), numero("a", "Coeficiente de agotamiento", "1/día", .012, .0005, .1).si("agotamiento=propio"),
               numero("retencion", "Agua que guarda la cuenca", "mm/año", 80, 0, 300).usual().nota("De 43 a 188 mm al año en la sierra. Suba el valor si hay lagunas, nevados o bofedales."),
               opcion("region", "Cuándo se guarda el agua, como en", {{"cusco", "Cusco"}, {"junin", "Junín"}, {"huancavelica", "Huancavelica"}, {"cajamarca", "Cajamarca"}}).usual(), lista("lluvia", "Lluvia de cada mes, para toda la serie", "mm", L, 0, 5000).puede_faltar(), MI,
               opcion("azar", "Variación al azar", {{"no", "No"}, {"si", "Sí, como en el método original"}}).usual()},
              {"El agua que se guarda en un año sale en el mismo año.", "La relación del año promedio vale para todos los meses de la serie."},
              {"Se hizo para la sierra, sobre los 3000 m: en la costa y en cuencas secas no está comprobado.", "Paso mensual: no da crecidas.", "Compruébelo con aforos, aunque sean pocos."},
              {{"Scholz, L. (1980). Generación de caudales mensuales en la sierra peruana. Programa Nacional de Pequeñas y Medianas Irrigaciones, Plan MERIS II, Lima.", ""},
               {"Pike, J. G. (1964). The estimation of annual run-off from meteorological data in a tropical climate. J. Hydrol., 2, 116-123.", "10.1016/0022-1694(64)90022-8"}}},
             lutz);
  const auto& PP = publicados();
  R.inscribe({"mod.sin_aforo", "Caudal sin estación de aforo", M_, "Sin estación de aforo", "Genera el caudal diario desde la lluvia y la ETP cuando nadie lo ha medido, con una banda que dice cuánto puede fallar.", "Q = GR4J(P, ETP, X), con X en los intervalos publicados",
              {tabla("series", "Series diarias", {{"p", "Lluvia", "mm"}, {"e", "ETP", "mm"}}, DD), entero("inicio", "Fecha del primer día (AAAAMMDD)", "", 20100101, 15000101, 23001231), A,
               opcion("saber", "Qué sabe del caudal", {{"nada", "Nada"}, {"medio", "El caudal medio del año"}, {"meses", "El caudal medio de cada mes"}, {"vecinas", "Parámetros de cuencas vecinas"}}).usual(),
               numero("q_medio", "Caudal medio del año", "m³/s", 4, 1e-6, 1e6).si("saber=medio").nota("De un estudio, de la ANA, de aforos o de una estación cercana."), lista("q_meses", "Caudal medio de cada mes, de enero a diciembre", "m³/s", {8, 10, 9, 5, 2.5, 1.8, 1.5, 1.3, 1.4, 1.9, 2.6, 4.6}, 0).si("saber=meses"),
               numero("tolerancia", "Puede apartarse hasta", "%", 20, 1, 100).si("saber=medio|meses"), tabla("vecinas", "Cuencas vecinas calibradas con GR4J", {{"X1", "X1", "mm"}, {"X2", "X2", "mm/día"}, {"X3", "X3", "mm"}, {"X4", "X4", "días"}, {"w", "Peso", ""}}, {{320, -.4, 60, 1.6, 1}, {260, -.9, 85, 1.9, .7}, {410, .1, 110, 2.1, .5}}).si("saber=vecinas"),
               numero("ganancia", "Agua que puede entrar de otra cuenca", "% de la lluvia", 10, 0, 100).usual(), entero("muestras", "Juegos de parámetros", "", 2000, 200, 100000).usual(), entero("calentamiento", "Días de la serie que se repiten antes de empezar", "días", 3650, 0, 7300).usual().nota("Así los almacenes del modelo llegan llenos como en la propia cuenca, y no al azar.")},
              {"La cuenca es un solo elemento.", "Los parámetros caen donde caen 8 de cada 10 cuencas de la publicación: X1 de " + cifra(PP[0].lo, 3) + " a " + cifra(PP[0].hi, 4) + " mm, X2 de −5 a 3 mm/día, X3 de 20 a 300 mm y X4 de 1.1 a 2.9 días."},
              {"No reemplaza a una estación: sirve para tener un orden de magnitud y una serie completa.", "En cuencas secas y sin un caudal de apoyo puede equivocarse varias veces.", "No cuenta captaciones, reservorios ni trasvases.", "No cuenta la nieve.", "Los picos de un día no están comprobados: para diseñar use el estudio de crecidas.", "Contra la estación Antapucro, en el río Lurín, dio el volumen cuando se conocía la media del año, pero no acertó el día a día (KGE cercano a cero o negativo)."},
              {{"Perrin, C., Michel, C. y Andréassian, V. (2003). Improvement of a parsimonious model for streamflow simulation. J. Hydrol., 279, 275-289.", "10.1016/S0022-1694(03)00225-7"},
               {"Oudin, L., Andréassian, V., Perrin, C., Michel, C. y Le Moine, N. (2008). Spatial proximity, physical similarity, regression and ungaged catchments. Water Resour. Res., 44, W03413.", "10.1029/2007WR006240"},
               {"Blöschl, G., Sivapalan, M., Wagener, T., Viglione, A. y Savenije, H. (eds.) (2013). Runoff prediction in ungauged basins. Cambridge University Press.", "10.1017/CBO9781139235761"}}},
             sin_aforo);
}
}  // namespace ys
