// YakuSheds · Modelos lluvia-caudal: familia GR, HBV, Sacramento, TOPMODEL y tanques.
#include "modelos.h"
namespace ys {
namespace {
// Hidrogramas unitarios de la familia GR
struct HU {
  Vec u, h;
  HU(double X4, bool largo) {
    const int n = (int)std::ceil(largo ? 2 * X4 : X4);
    auto s = [&](double t) {
      if (t <= 0) return 0.0;
      if (!largo) return t < X4 ? std::pow(t / X4, 2.5) : 1.0;
      return t <= X4 ? .5 * std::pow(t / X4, 2.5) : t < 2 * X4 ? 1 - .5 * std::pow(2 - t / X4, 2.5) : 1.0;
    };
    for (int k = 0; k < n; k++) u.push_back(s(k + 1) - s(k));
    h.assign(n + 1, 0);
  }
  double pasa(double x) {
    for (size_t k = 0; k < u.size(); k++) h[k] = h[k + 1] + u[k] * x;
    return h[0];
  }
};
// 1 − (1 + x⁴)^(−1/4), con raíces: lo mismo que con potencias, en la cuarta parte del tiempo
inline double sale(double x) {
  const double y = x * x;
  return 1 - 1 / std::sqrt(std::sqrt(1 + y * y));
}
double produccion(double P, double E, double X1, double& S) {  // lluvia que sale del almacén de producción
  double pr = 0;
  if (P >= E) {
    const double pn = P - E, t = std::tanh(pn / X1), q = S / X1, ps = X1 * (1 - q * q) * t / (1 + q * t);
    S += ps, pr = pn - ps;
  } else {
    const double t = std::tanh((E - P) / X1), q = S / X1;
    S -= S * (2 - q) * t / (1 + (1 - q) * t);
  }
  const double pc = S * sale(4.0 / 9 * S / X1);
  S -= pc;
  return pr + pc;
}
double vacia(double& R, double X3) {
  const double q = R * sale(R / X3);
  R -= q;
  return q;
}
Vec gr5j(const Vec& P, const Vec& E, const Vec& X, const Topo&) {
  HU u(X[3], true);
  double S = .3 * X[0], R = .5 * X[2];
  Vec Q;
  Q.reserve(P.size());
  for (size_t d = 0; d < P.size(); d++) {
    const double q = u.pasa(produccion(P[d], E[d], X[0], S)), F = X[1] * (R / X[2] - X[4]);
    R = std::max(0.0, R + .9 * q + F);
    const double qr = vacia(R, X[2]);
    Q.push_back(qr + std::max(0.0, .1 * q + F));
  }
  return Q;
}
Vec gr6j(const Vec& P, const Vec& E, const Vec& X, const Topo&) {
  HU u1(X[3], false), u2(X[3], true);
  double S = .3 * X[0], R = .5 * X[2], W = 0;
  Vec Q;
  Q.reserve(P.size());
  for (size_t d = 0; d < P.size(); d++) {
    const double pr = produccion(P[d], E[d], X[0], S), q9 = u1.pasa(.9 * pr), q1 = u2.pasa(.1 * pr), F = X[1] * (R / X[2] - X[4]);
    R = std::max(0.0, R + .6 * q9 + F);
    const double qr = vacia(R, X[2]);
    W += .4 * q9 + F;  // almacén exponencial: puede quedar por debajo de cero
    const double a = std::clamp(W / X[5], -33.0, 33.0), qe = a > 7 ? W + X[5] / std::exp(a) : a < -7 ? X[5] * std::exp(a) : X[5] * std::log1p(std::exp(a));
    W -= qe;
    Q.push_back(qr + qe + std::max(0.0, q1 + F));
  }
  return Q;
}
Vec triangulo(const Vec& q, double B) {  // retardo en triángulo de base B días
  if (B <= 1) return q;
  const int n = (int)std::ceil(B);
  auto s = [&](double t) { t = std::clamp(t / B, 0.0, 1.0); return t < .5 ? 2 * t * t : 1 - 2 * (1 - t) * (1 - t); };
  Vec w, r(q.size(), 0);
  for (int i = 0; i < n; i++) w.push_back(s(i + 1) - s(i));
  for (size_t d = 0; d < q.size(); d++)
    for (int i = 0; i < n && i <= (int)d; i++) r[d] += w[i] * q[d - i];
  return r;
}
Vec hbv(const Vec& P, const Vec& E, const Vec& X, const Topo&) {
  const double FC = X[0], LP = X[1], BE = X[2], PE = X[3], UZ = X[4], K0 = X[5], K1 = X[6], K2 = X[7];
  double S = .5 * FC, U = 0, L = 0;
  Vec Q;
  Q.reserve(P.size());
  for (size_t d = 0; d < P.size(); d++) {
    double R = 0;
    for (double p = P[d]; p > 0; p -= 1) {  // de milímetro en milímetro: la humedad cambia durante la lluvia
      const double x = std::min(p, 1.0), r = x * std::pow(std::min(1.0, S / FC), BE);
      S += x - r, R += r;
      if (S > FC) R += S - FC, S = FC;
    }
    S -= std::min(S, E[d] * std::min(1.0, S / (LP * FC)));
    U += R;
    const double pc = std::min(PE, U);
    U -= pc, L += pc;
    const double q0 = std::min(U, K0 * std::max(0.0, U - UZ) + K1 * U), q2 = K2 * L;
    U -= q0, L -= q2;
    Q.push_back(q0 + q2);
  }
  return triangulo(Q, X[8]);
}
Vec sacramento(const Vec& P, const Vec& E, const Vec& X, const Topo&) {
  const double UT = X[0], UF = X[1], UK = X[2], PC = X[3], AD = X[4], RI = X[5], ZP = X[6], RX = X[7], LT = X[8], LS = X[9], LP = X[10], KS = X[11], KP = X[12], PF = X[13], RS = .3, PA = 1 - AD - PC;
  double ut = UT / 2, uf = UF / 2, lt = LT / 2, ls = LS / 2, lp = LP / 2, ad = (UT + LT) / 2;
  Vec Q;
  Q.reserve(P.size());
  for (size_t d = 0; d < P.size(); d++) {
    const double pe = E[d], px = P[d];
    // Evapotranspiración
    double e1 = pe * ut / UT, falta = pe - e1, e2 = 0;
    ut -= e1;
    if (ut < 0) {
      e1 += ut, ut = 0, falta = pe - e1;
      e2 = std::min(uf, falta);
      uf -= e2, falta -= e2;
      if (falta <= 1e-15) falta = 0;
    } else
      falta = pe - e1;
    if (ut / UT < uf / UF) {
      const double r = (ut + uf) / (UT + UF);
      ut = UT * r, uf = UF * r;
    }
    double e3 = std::min(lt, falta * lt / (UT + LT));
    lt -= e3;
    const double g = RS * (LP + LS), r1 = lt / LT, r2 = (lt + lp + ls - g) / (LT + LP + LS - g);
    if (r1 < r2) {
      const double x = (r2 - r1) * LT;
      lt += x, ls -= x;
      if (ls < 0) lp += ls, ls = 0;
    }
    ad = std::max(0.0, ad - (e1 + (falta + e2) * (ad - e1 - ut) / (UT + LT)));
    // Lluvia: primero el agua retenida de arriba
    const double ex = std::max(0.0, px + ut - UT);
    ut = std::min(UT, ut + px);
    ad += px - ex;
    double directa = 0, encima = 0, medio = 0, base = 0;
    const int n = (int)(1 + .2 * (uf + ex));
    const double h = 1.0 / n, p = ex / n, du = 1 - std::pow(1 - UK, h), dp = 1 - std::pow(1 - KP, h), ds = 1 - std::pow(1 - KS, h);
    for (int i = 0; i < n; i++) {
      double sob = 0, z = std::max(0.0, (ad - ut) / LT), di = p * z * z;
      double b = lp * dp;
      lp -= b;
      if (lp <= 1e-4) b += lp, lp = 0;
      base += b;
      b = ls * ds;
      ls -= b;
      if (ls <= 1e-4) b += ls, ls = 0;
      base += b;
      if (p + uf <= .01)
        uf += p;
      else {
        double pc = (LP * dp + LS * ds) * uf / UF * (1 + ZP * std::pow(std::max(0.0, 1 - (lt + lp + ls) / (LT + LP + LS)), RX));
        pc = std::min(pc, uf);
        uf -= pc;
        const double sobra = lt + lp + ls + pc - LT - LP - LS;
        if (sobra > 0) pc -= sobra, uf += sobra;
        const double m = uf * du;
        medio += m, uf -= m;
        const double t = pc * (1 - PF), cabe = std::min(t, LT - lt);
        lt += cabe;
        const double lib = t - cabe + pc * PF;
        if (lib > 0) {
          const double a = 1 - lp / LP, c = 1 - ls / LS, f = a + c > 0 ? std::min(1.0, LP / (LP + LS) * 2 * a / (a + c)) : 1;
          double s = lib * (1 - f);
          ls += s;
          if (ls > LS) s -= ls - LS, ls = LS;
          lp += lib - s;
          if (lp > LP) lt += lp - LP, lp = LP;
        }
        if (p > 0) {
          if (p + uf > UF) {
            const double su = p + uf - UF;
            uf = UF;
            encima += su * PA;
            sob = su * (1 - di / p);
            encima += sob * AD;
          } else
            uf += p;
        }
      }
      ad += p - di - sob;
      if (ad > UT + LT) di += ad - (UT + LT), ad = UT + LT;
      directa += di * AD;
    }
    const double q = px * PC + directa + encima + (medio + base) * PA - (pe - e1 - e2 - e3) * RI;
    if (ad < ut) ad = ut;
    Q.push_back(std::max(0.0, q));
  }
  return triangulo(Q, X[14]);
}
Vec topmodel(const Vec& P, const Vec& E, const Vec& X, const Topo& t) {
  const double m = X[0], SR = X[2], td = X[3];
  double la = 0;
  const size_t k = t.idx.size();
  for (size_t i = 0; i < k; i++) la += t.idx[i] * t.area[i];
  const double q0 = 1000 * std::exp(X[1] - la);  // mm/día con el suelo lleno
  double D = m * std::log(std::max(1.0, q0 / .5));  // empieza con medio milímetro al día de caudal base
  Vec rz(k, .3 * SR), uz(k, 0), Q;
  for (size_t d = 0; d < P.size(); d++) {
    double sup = 0, rec = 0;
    for (size_t i = 0; i < k; i++) {
      const double s = std::max(0.0, D + m * (la - t.idx[i]));
      rz[i] -= P[d];  // déficit de la zona de raíces
      if (rz[i] < 0) uz[i] -= rz[i], rz[i] = 0;
      if (uz[i] > s) sup += t.area[i] * (uz[i] - s), uz[i] = s;
      if (s > 0) {
        const double v = std::min(uz[i], uz[i] / (s / m * td));
        uz[i] -= v, rec += t.area[i] * v;
      }
      const double e = std::min(E[d] * (1 - rz[i] / SR), SR - rz[i]);
      rz[i] += std::max(0.0, e);
    }
    const double qb = q0 * std::exp(-D / m);
    D += qb - rec;
    Q.push_back(qb + sup);
  }
  return triangulo(Q, X[4]);
}
Vec tanque(const Vec& P, const Vec& E, const Vec& X, const Topo&) {
  double A = X[1], B = X[6], C = 0, D = 0;
  Vec Q;
  Q.reserve(P.size());
  for (size_t d = 0; d < P.size(); d++) {
    A += P[d];
    double e = E[d];
    for (double* t : {&A, &B, &C, &D}) {
      const double x = std::min(*t, e);
      *t -= x, e -= x;
    }
    auto pasa = [](double& t, double lat, double inf) {  // lo que sale no puede pasar de lo que hay
      const double s = lat + inf, k = s > t ? t / s : 1;
      t -= s * k;
      return std::pair<double, double>{lat * k, inf * k};
    };
    auto a = pasa(A, X[0] * std::max(0.0, A - X[1]) + X[2] * std::max(0.0, A - X[1] - X[3]), X[4] * A);
    B += a.second;
    auto b = pasa(B, X[5] * std::max(0.0, B - X[6]), X[7] * B);
    C += b.second;
    auto c = pasa(C, X[8] * C, X[9] * C);
    D += c.second;
    auto g = pasa(D, X[10] * D, 0);
    Q.push_back(a.first + b.first + c.first + g.first);
  }
  return triangulo(Q, X[11]);
}
}  // namespace

Vec gr4j(const Vec& P, const Vec& E, const Vec& X, double* cambio) {
  HU u1(X[3], false), u2(X[3], true);
  double S = .3 * X[0], R = .5 * X[2], entra = 0;
  Vec Q;
  Q.reserve(P.size());
  for (size_t d = 0; d < P.size(); d++) {
    const double pr = produccion(P[d], E[d], X[0], S), q9 = u1.pasa(.9 * pr), q1 = u2.pasa(.1 * pr), z = R / X[2], F = X[1] * z * z * z * std::sqrt(z);
    const double r0 = R + q9, d1 = q1;
    R = std::max(0.0, r0 + F);
    entra += R - r0;
    const double qr = vacia(R, X[2]), qd = std::max(0.0, d1 + F);
    entra += qd - d1;
    Q.push_back(qr + qd);
  }
  if (cambio) *cambio = entra;
  return Q;
}

const std::vector<Modelo>& modelos() {
  static const Par X1{"X1", "X1, almacén de producción", "mm", 320, 10, 3000, true}, X2{"X2", "X2, intercambio de agua", "mm/día", -.6, -10, 10}, X3{"X3", "X3, almacén de tránsito", "mm", 70, 5, 1000, true}, X4{"X4", "X4, tiempo del hidrograma unitario", "días", 1.8, .5, 10},
      X5{"X5", "X5, umbral del intercambio", "", .2, -2, 2}, LAG{"lag", "Base del retardo", "días", 2, 1, 7};
  static const std::vector<std::string> UNO{"La cuenca es un solo elemento."}, DIA{"Paso diario.", "Pide lluvia y ETP sin huecos.", "Sin la opción de nieve no lo use en cuencas con deshielo."};
  static const Fuente PERRIN{"Perrin, C., Michel, C. y Andréassian, V. (2003). Improvement of a parsimonious model for streamflow simulation. J. Hydrol., 279, 275-289.", "10.1016/S0022-1694(03)00225-7"};
  static const std::vector<Modelo> M{
      {"gr4j", "GR4J", "Caudal diario desde la lluvia y la ETP, con cuatro parámetros.", "Qr = R{1 − [1 + (R/X₃)⁴]^(−1/4)};  F = X₂(R/X₃)^3.5", {X1, X2, X3, X4}, [](const Vec& p, const Vec& e, const Vec& x, const Topo&) { return gr4j(p, e, x); }, UNO, DIA, {PERRIN}},
      {"gr5j", "GR5J", "GR4J con un umbral en el intercambio de agua: mejora el estiaje.", "F = X₂(R/X₃ − X₅)", {X1, X2, X3, X4, X5}, gr5j, UNO, DIA,
       {{"Le Moine, N. (2008). Le bassin versant de surface vu par le souterrain. Tesis, Université Pierre et Marie Curie, París.", ""}, PERRIN}},
      {"gr6j", "GR6J", "GR5J con un almacén más para el agua que sale despacio: el mejor de la familia en caudales bajos.", "Qₑ = X₆·ln(1 + e^(W/X₆))", {X1, X2, X3, X4, X5, {"X6", "X6, almacén exponencial", "mm", 10, .5, 60, true}}, gr6j, UNO, DIA,
       {{"Pushpalatha, R., Perrin, C., Le Moine, N., Mathevet, T. y Andréassian, V. (2011). A downward structural sensitivity analysis of hydrological models to improve low-flow simulation. J. Hydrol., 411, 66-76.", "10.1016/j.jhydrol.2011.09.034"}}},
      {"hbv", "HBV", "Suelo y dos almacenes; muy usado en cuencas de montaña con nieve.", "R/P = (S/FC)^β;  Q = K₀(U − UZL)⁺ + K₁U + K₂L",
       {{"FC", "FC, agua que guarda el suelo", "mm", 220, 30, 800, true}, {"LP", "LP, humedad desde la que evapora todo", "", .7, .2, 1}, {"BETA", "β, forma de la recarga", "", 2.2, 1, 6}, {"PERC", "PERC, percolación máxima", "mm/día", 1.4, 0, 8}, {"UZL", "UZL, nivel de la salida rápida", "mm", 25, 0, 120},
        {"K0", "K₀, salida rápida", "1/día", .35, .05, .9}, {"K1", "K₁, salida media", "1/día", .12, .01, .5}, {"K2", "K₂, salida lenta", "1/día", .03, .0005, .15, true}, LAG}, hbv, UNO, DIA,
       {{"Bergström, S. (1976). Development and application of a conceptual runoff model for Scandinavian catchments. SMHI RHO 7, Norrköping.", ""}, {"Seibert, J. y Vis, M. J. P. (2012). Teaching hydrological modeling with a user-friendly catchment-runoff-model software package. Hydrol. Earth Syst. Sci., 16, 3315-3325.", "10.5194/hess-16-3315-2012"}}},
      {"sacramento", "Sacramento (SAC-SMA)", "Modelo de humedad del suelo del servicio de ríos de los Estados Unidos: dos zonas con agua retenida y libre.", "perc = P_base·(U_f/U_fm)·(1 + Z·d^r)",
       {{"UZTWM", "UZTWM, agua retenida arriba", "mm", 60, 5, 200, true}, {"UZFWM", "UZFWM, agua libre arriba", "mm", 35, 5, 150, true}, {"UZK", "UZK, salida de arriba", "1/día", .3, .1, .75}, {"PCTIM", "PCTIM, área impermeable", "", .01, 0, .1}, {"ADIMP", "ADIMP, área que se satura", "", .1, 0, .4}, {"RIVA", "RIVA, área de ribera", "", .01, 0, .2},
        {"ZPERC", "ZPERC, percolación en seco", "", 60, 1, 350, true}, {"REXP", "REXP, exponente de percolación", "", 2, 1, 5}, {"LZTWM", "LZTWM, agua retenida abajo", "mm", 150, 10, 500, true}, {"LZFSM", "LZFSM, agua libre rápida abajo", "mm", 40, 5, 400, true}, {"LZFPM", "LZFPM, agua libre lenta abajo", "mm", 120, 10, 1000, true},
        {"LZSK", "LZSK, salida rápida de abajo", "1/día", .06, .01, .35, true}, {"LZPK", "LZPK, salida lenta de abajo", "1/día", .008, .001, .05, true}, {"PFREE", "PFREE, percolación directa", "", .2, 0, .8}, LAG}, sacramento, UNO,
       {"Paso diario.", "Con 15 parámetros es fácil que varios juegos den lo mismo: mire la sensibilidad.", "Pide lluvia y ETP sin huecos.", "SIDE vale 0 y RSERV 0.3."},
       {{"Burnash, R. J. C., Ferral, R. L. y McGuire, R. A. (1973). A generalized streamflow simulation system. Joint Federal-State River Forecast Center, Sacramento.", ""}}},
      {"topmodel", "TOPMODEL", "Separa las zonas que se saturan según el relieve, con el índice topográfico de la cuenca.", "Dᵢ = D̄ + m(λ − ln(a/tan β));  Q_b = Q₀·e^(−D̄/m)",
       {{"m", "m, caída de la transmisividad", "mm", 30, 3, 300, true}, {"lnT0", "ln T₀, transmisividad", "ln(m²/día)", 4, -2, 9}, {"SRmax", "SRmax, agua de las raíces", "mm", 60, 5, 400, true}, {"td", "td, tiempo de drenaje", "días", 1.5, .1, 40, true}, LAG}, topmodel,
       {"La napa sigue la forma del terreno.", "Las zonas con el mismo índice responden igual."}, {"Paso diario.", "Vale para laderas húmedas con suelo poco profundo; en zonas áridas no.", "El índice depende del tamaño de celda del terreno."},
       {{"Beven, K. J. y Kirkby, M. J. (1979). A physically based, variable contributing area model of basin hydrology. Hydrol. Sci. Bull., 24, 43-69.", "10.1080/02626667909491834"}, {"Beven, K. (2012). Rainfall-Runoff Modelling: The Primer, 2.ª ed. Wiley-Blackwell.", "10.1002/9781119951001"}}, true},
      {"tanque", "Modelo de tanques", "Cuatro tanques, uno sobre otro, con salidas al costado y al fondo.", "q = a·(S − h)⁺;  i = b·S",
       {{"a1", "a₁, salida baja del tanque 1", "1/día", .15, .02, .6}, {"h1", "h₁, altura de esa salida", "mm", 15, 0, 60}, {"a2", "a₂, salida alta del tanque 1", "1/día", .25, .02, .7}, {"h2", "h₂, altura sobre la anterior", "mm", 25, 0, 100}, {"b1", "b₁, fondo del tanque 1", "1/día", .2, .01, .7}, {"a3", "a₃, salida del tanque 2", "1/día", .08, .005, .4, true}, {"h3", "h₃, altura de esa salida", "mm", 10, 0, 60},
        {"b2", "b₂, fondo del tanque 2", "1/día", .06, .005, .4, true}, {"a4", "a₄, salida del tanque 3", "1/día", .02, .001, .1, true}, {"b3", "b₃, fondo del tanque 3", "1/día", .01, .0005, .1, true}, {"a5", "a₅, salida del tanque 4", "1/día", .002, .0001, .03, true}, LAG}, tanque, UNO, DIA,
       {{"Sugawara, M. (1995). Tank model. En V. P. Singh (ed.), Computer Models of Watershed Hydrology, 165-214. Water Resources Publications, Littleton.", ""}}}};
  return M;
}
const Modelo& modelo(const std::string& id) {
  for (auto& m : modelos())
    if (m.id == id) return m;
  throw Error("metodo_desconocido", "No existe el modelo «" + id + "».");
}
}  // namespace ys
