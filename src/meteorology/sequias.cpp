// YakuSheds · Índice de Palmer, con factores fijos o calibrado en el lugar.
// Escrito desde Palmer (1965) y las reglas de Alley (1984). La calibración sigue la idea de Wells et al. (2004) con percentiles
// y rectas de mínimos cuadrados comunes, no su programa.
#include "../core/numerico.h"
#include "../core/registro.h"
namespace ys {
namespace {
struct Duracion {
  double m, b;  // recta de la duración: Z acumulado = 4·(m·t + b)
};
constexpr Duracion PALMER{.309, 2.691};

// Recorrido de rachas húmedas (X1), secas (X2) y establecidas (X3)
struct Rachas {
  Vec pdsi, phdi;
};
Rachas recorre(const Vec& Z, Duracion hum, Duracion sec) {
  const int n = Z.size();
  Rachas r{Vec(n), Vec(n)};
  Vec X3(n);
  struct P {
    int i;
    double a, b, c;
  };
  std::vector<P> pend;  // meses que esperan a saber en qué racha estaban
  double x1 = 0, x2 = 0, x3 = 0, V = 0, pe = 0;
  // modo 3: la racha seguía; 1 o 2: hacia atrás, empezando por la húmeda o por la seca
  auto cierra = [&](int modo) {
    for (int k = (int)pend.size() - 1; k >= 0; k--) {
      const P& p = pend[k];
      if (modo == 1 && p.a == 0) modo = 2;
      else if (modo == 2 && p.b == 0) modo = 1;
      r.pdsi[p.i] = modo == 3 ? p.c : modo == 1 ? p.a : p.b;
    }
    pend.clear();
  };
  for (int i = 0; i < n; i++) {
    const double z = Z[i];
    const Duracion& q = x3 >= 0 ? hum : sec;
    const double c = q.b / (q.m + q.b), d = 1 / (q.m + q.b), lado = x3 >= 0 ? 1 : -1, corte = .15 * q.m / PALMER.m;
    const bool acabando = pe > 0 && pe < 100;
    bool sigue = false, nada = !acabando && std::fabs(x3) <= .5;
    double nx3 = 0, nV = 0, npe = 0;
    if (!nada) {
      if (!acabando && lado * z >= corte)
        sigue = true;
      else {
        const double u = z - lado * corte;
        nV = u + (lado > 0 ? std::min(V, 0.0) : std::max(V, 0.0));
        if (lado * nV >= 0)
          sigue = true;
        else {
          const double ze = -q.b * x3 + lado * .5 * (q.m + q.b);
          npe = 100 * nV / (pe == 100 ? ze : ze + V);
          if (npe >= 100) npe = 100;
          else nx3 = c * x3 + d * z;
        }
      }
    }
    if (sigue) {
      x3 = c * x3 + d * z;
      x1 = x2 = V = pe = 0;
      cierra(3);
      r.pdsi[i] = X3[i] = x3;
      continue;
    }
    x1 = std::max(0.0, hum.b / (hum.m + hum.b) * x1 + z / (hum.m + hum.b));
    x2 = std::min(0.0, sec.b / (sec.m + sec.b) * x2 + z / (sec.m + sec.b));
    x3 = nx3, V = nV, pe = npe;
    if (x3 == 0 && x1 >= 1) {
      cierra(1);
      r.pdsi[i] = x3 = x1;
      x1 = 0;
    } else if (x3 == 0 && x2 <= -1) {
      cierra(2);
      r.pdsi[i] = x3 = x2;
      x2 = 0;
    } else if (x3 == 0 && x1 == 0) {
      cierra(2);
      r.pdsi[i] = x2;
    } else if (x3 == 0 && x2 == 0) {
      cierra(1);
      r.pdsi[i] = x1;
    } else
      pend.push_back({i, x1, x2, x3});
    X3[i] = x3;
  }
  for (auto& p : pend) r.pdsi[p.i] = p.c != 0 ? p.c : std::fabs(p.b) > std::fabs(p.a) ? p.b : p.a;  // el final queda abierto
  for (int i = 0; i < n; i++) r.phdi[i] = X3[i] == 0 ? r.pdsi[i] : X3[i];
  return r;
}

// Duración de las rachas del lugar: extremos de la suma móvil de Z contra el número de meses
Duracion duracion(const Vec& Z, double p) {
  Vec T, S;
  for (int t : {3, 6, 9, 12, 18, 24, 30, 36, 42, 48}) {
    if (t * 3 > (int)Z.size()) break;
    Vec s;
    double a = 0;
    for (int i = 0; i < (int)Z.size(); i++) {
      a += Z[i];
      if (i >= t) a -= Z[i - t];
      if (i >= t - 1) s.push_back(a);
    }
    T.push_back(t);
    S.push_back(cuantil(s, p));
  }
  // Se quitan las duraciones largas mientras la recta no sea clara
  while (T.size() > 4 && recta(T, S).r2 < .85 * .85) T.pop_back(), S.pop_back();
  Recta q = recta(T, S);
  const double c = p > .5 ? 4 : -4;
  return {q.b / c, q.a / c};
}

Resultado palmer(const Datos& d, Contexto&) {
  Resultado r;
  auto t = d.tabla("serie");
  const int n = t.size(), m0 = d.ent("mes_inicial") - 1;
  const bool propio = d.op("metodo") == "calibrado";
  if (n < 240) throw Error("pocos_datos", "El índice de Palmer pide al menos 20 años de meses seguidos.", "serie");
  if (n < 360) r.avisa("aviso", "La serie tiene " + cifra(n / 12.0, 3) + " años. Se recomiendan 30.", "serie");
  const double IN = 25.4, CA = 1, awc = std::max(d.num("agua") / IN, CA + .01), CB = awc - CA;
  if (d.num("agua") <= IN) r.avisa("aviso", "Con menos de 25 mm de agua en el suelo la capa de abajo queda casi vacía.", "agua");
  Vec P(n), E(n), PR(n), S0(n), PL(n), sp(12), se(12), sr(12), spr(12), sro(12), ss(12), sl(12), spl(12), set(12);
  double a = CA, b = CB;  // empieza con el suelo lleno
  for (int i = 0; i < n; i++) {
    const int m = (m0 + i) % 12;
    if (std::isnan(t[i][0]) || std::isnan(t[i][1])) throw Error("dato", "Falta un dato en el mes " + std::to_string(i + 1) + ". El índice de Palmer no admite huecos.", "serie");
    P[i] = t[i][0] / IN, E[i] = t[i][1] / IN;
    S0[i] = a + b, PR[i] = awc - S0[i];
    const double la = std::min(a, E[i]);
    PL[i] = la + std::min(b, (E[i] - la) * b / awc);  // lo más que puede perder el suelo
    double R = 0, L = 0, RO = 0, ET = E[i];
    if (P[i] >= E[i]) {
      double x = P[i] - E[i], ra = std::min(x, CA - a), rb = std::min(x - ra, CB - b);
      a += ra, b += rb, R = ra + rb, RO = x - R;
    } else {
      double f = E[i] - P[i], qa = std::min(a, f), qb = std::min(b, (f - qa) * b / awc);
      a -= qa, b -= qb, L = qa + qb, ET = P[i] + L;
    }
    sp[m] += P[i], se[m] += E[i], set[m] += ET, sr[m] += R, spr[m] += PR[i], sro[m] += RO, ss[m] += S0[i], sl[m] += L, spl[m] += PL[i];
  }
  auto razon = [](double x, double y, double nada) { return y != 0 ? x / y : x == 0 ? nada : 0; };
  Vec al(12), be(12), ga(12), de(12), D(12), K(12), dep(n), cnt(12);
  auto& C = r.tabla("coeficientes", "Clima de cada mes", {{"m", "Mes", ""}, {"alfa", "α", ""}, {"beta", "β", ""}, {"gamma", "γ", ""}, {"delta", "δ", ""}, {"k", "K", ""}});
  for (int m = 0; m < 12; m++) al[m] = razon(set[m], se[m], 1), be[m] = razon(sr[m], spr[m], 1), ga[m] = razon(sro[m], ss[m], 1), de[m] = razon(sl[m], spl[m], 0);
  for (int i = 0; i < n; i++) {
    const int m = (m0 + i) % 12;
    dep[i] = P[i] - (al[m] * E[i] + be[m] * PR[i] + ga[m] * S0[i] - de[m] * PL[i]);
    D[m] += std::fabs(dep[i]), cnt[m]++;
  }
  double sk = 0;
  for (int m = 0; m < 12; m++) {
    D[m] /= cnt[m];
    if (D[m] <= 0) throw Error("dato", "Un mes del año siempre tiene la misma lluvia: no se puede calcular el índice.", "serie");
    K[m] = 1.5 * std::log10(((se[m] + sr[m] + sro[m]) / (sp[m] + sl[m]) + 2.8) / D[m]) + .5;
    sk += D[m] * K[m];
  }
  for (int m = 0; m < 12; m++) {
    if (!propio) K[m] *= 17.67 / sk;
    C.filas.push_back({m + 1.0, al[m], be[m], ga[m], de[m], K[m]});
  }
  Vec Z(n);
  for (int i = 0; i < n; i++) Z[i] = K[(m0 + i) % 12] * dep[i];
  Duracion h = PALMER, s = PALMER;
  Rachas x;
  if (propio) {
    h = duracion(Z, .98), s = duracion(Z, .02);
    for (auto* q : {&h, &s})
      if (!(q->m > 0) || !(q->b > 0)) throw Error("no_converge", "No se pudo ajustar la duración de las rachas de este lugar. Use los factores de Palmer.", "metodo");
    for (int v = 0; v < 4; v++) {
      x = recorre(Z, h, s);
      if (v == 3) break;
      const double lo = cuantil(x.pdsi, .02), hi = cuantil(x.pdsi, .98);
      if (!(lo < 0 && hi > 0)) throw Error("no_converge", "La serie no tiene rachas secas y húmedas suficientes para calibrar el índice.", "serie");
      for (double& z : Z) z *= z < 0 ? -4 / lo : 4 / hi;
    }
  } else
    x = recorre(Z, h, s);
  auto& T = r.tabla("indice", "Índice de cada mes", {{"i", "Mes", ""}, {"z", "Anomalía de humedad Z", ""}, {"pdsi", propio ? "scPDSI" : "PDSI", ""}, {"phdi", "Índice hidrológico PHDI", ""}});
  double seco = 0, ext = 0, mn = 0;
  for (int i = 0; i < n; i++) {
    T.filas.push_back({i + 1.0, Z[i], x.pdsi[i], x.phdi[i]});
    seco += x.pdsi[i] <= -2, ext += x.pdsi[i] <= -4, mn = std::min(mn, x.pdsi[i]);
  }
  r.da("ultimo", "Índice del último mes", "", x.pdsi[n - 1]);
  r.da("minimo", "Mínimo", "", mn);
  r.da("sequia", "Meses en sequía (−2 o menos)", "%", 100 * seco / n);
  r.da("extrema", "Meses en sequía extrema (−4 o menos)", "%", 100 * ext / n);
  if (propio) {
    r.da("m_seca", "Factor de duración seca, m", "", s.m);
    r.da("b_seca", "Factor de duración seca, b", "", s.b);
    r.da("m_humeda", "Factor de duración húmeda, m", "", h.m);
    r.da("b_humeda", "Factor de duración húmeda, b", "", h.b);
  } else
    r.avisa("aviso", "Los factores de Palmer salen de Iowa y Kansas. Para comparar lugares use la versión calibrada.", "metodo");
  if (!propio) r.paso("Balance del suelo", "P̂ = αPE + βPR + γPRO − δPL", "dos capas: 25.4 mm arriba y " + cifra(CB * IN, 4) + " mm abajo");
  r.graficos.push_back({propio ? "PDSI autocalibrado" : "PDSI", "indice", "i", "lineal", {{"pdsi", "barras"}}});
  return r;
}
}  // namespace

void inscribe_sequias(Registro& R) {
  std::vector<Vec> S;
  Azar g(9);
  for (int i = 0; i < 480; i++) {
    double e = std::cos(2 * PI * ((i % 12) - 1) / 12), q = std::sin(i / 27.0) * .3;
    S.push_back({std::round(std::max(0.0, (62 + 58 * e) * (1 + q + .35 * g.n())) * 10) / 10, std::round((95 + 14 * e + 4 * g.n()) * 10) / 10});
  }
  R.inscribe({"met.pdsi", "Índice de Palmer: PDSI y PDSI autocalibrado", "Meteorología", "Sequías",
              "Sequía según el balance de agua del suelo: compara la lluvia de cada mes con la que haría falta en ese lugar.",
              "Xᵢ = b/(m + b)·Xᵢ₋₁ + Zᵢ/(m + b);  Z = K(P − P̂)",
              {tabla("serie", "Serie mensual sin huecos", {{"p", "Lluvia", "mm"}, {"e", "ETP", "mm"}}, S), entero("mes_inicial", "Mes del primer dato", "", 1, 1, 12), numero("agua", "Agua disponible del suelo", "mm", 120, 26, 500),
               opcion("metodo", "Factores", {{"calibrado", "Calibrados en el lugar (scPDSI)"}, {"palmer", "Los de Palmer (PDSI)"}})},
              {"Suelo de dos capas; la de arriba guarda 25.4 mm.", "Toda la lluvia es líquida."},
              {"No sirve donde la nieve o el hielo mandan en el río.", "Los últimos meses pueden cambiar cuando se añadan datos, porque la racha sigue abierta.", "La calibración usa rectas y percentiles comunes: sigue de cerca al programa de Wells, pero no da los mismos números."},
              {{"Palmer, W. C. (1965). Meteorological drought. Research Paper 45. U.S. Weather Bureau, Washington.", ""},
               {"Alley, W. M. (1984). The Palmer Drought Severity Index: limitations and assumptions. J. Climate Appl. Meteor., 23, 1100-1109.", ""},
               {"Wells, N., Goddard, S. y Hayes, M. J. (2004). A self-calibrating Palmer Drought Severity Index. J. Climate, 17, 2335-2351.", ""}}},
             palmer);
}
}  // namespace ys
