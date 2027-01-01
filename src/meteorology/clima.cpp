// YakuSheds · Clima diario: evapotranspiración desde la temperatura y necesidades de agua de los cultivos.
#include "../core/registro.h"
#include "../data/fechas.h"
#include "eto.h"
namespace ys {
static const std::string M = "Meteorología";
static long dia_de(const Datos& d, const char* k = "inicio") {
  int f = d.ent(k);
  if (!fecha_valida(f)) throw Error("dato", "La fecha de inicio va como AAAAMMDD, por ejemplo 20100101.", k);
  return dia_corrido(f / 10000, f / 100 % 100, f % 100);
}
static int juliano(long z) { return (int)(z - dia_corrido(fecha(z).a, 1, 1)) + 1; }

// ---------- Oudin
double etp_oudin(double ra, double t) { return t + 5 > 0 ? ra / 2.45 * (t + 5) / 100 : 0; }
static Resultado oudin(const Datos& d, Contexto&) {
  Resultado r;
  long z = dia_de(d);
  Vec T = d.lista("tmed");
  double lat = d.num("lat");
  auto& Q = r.tabla("diaria", "Evapotranspiración diaria", {{"f", "Fecha", ""}, {"etp", "ETP", "mm/día"}});
  std::map<int, std::pair<double, int>> A;
  double s = 0;
  int n = 0;
  for (size_t i = 0; i < T.size(); i++) {
    Fecha f = fecha(z + (long)i);
    double e = std::isnan(T[i]) ? NaN : etp_oudin(radiacion_extraterrestre(lat, juliano(z + (long)i)).ra, T[i]);
    Q.filas.push_back({f.a * 1e4 + f.m * 100 + f.d, e});
    if (!std::isnan(e)) s += e, n++, A[f.m].first += e, A[f.m].second++;
  }
  if (!n) throw Error("dato", "La serie no tiene temperaturas.", "tmed");
  r.da("media", "ETP media", "mm/día", s / n);
  r.da("anual", "ETP de un año medio", "mm", 365.25 * s / n);
  auto& W = r.tabla("regimen", "ETP media de cada mes", {{"m", "Mes", ""}, {"etp", "ETP", "mm/día"}});
  for (auto& [m, q] : A) W.filas.push_back({(double)m, q.first / q.second});
  r.graficos.push_back({"ETP diaria", "diaria", "f", "fecha", {{"etp", "linea"}}});
  r.graficos.push_back({"ETP media de cada mes", "regimen", "m", "clases", {{"etp", "barras"}}});
  return r;
}
// ---------- Blaney y Criddle, FAO-24
static Resultado blaney(const Datos& d, Contexto&) {
  Resultado r;
  auto t = d.tabla("clima");
  if (t.size() != 12) throw Error("dato", "Hacen falta los doce meses, de enero a diciembre.", "clima");
  const double lat = d.num("lat");
  Vec N;
  double SN = 0;
  for (int m = 0; m < 12; m++) {
    N.push_back(radiacion_extraterrestre(lat, (int)(30.4 * (m + 1) - 15)).horas);
    SN += N.back() * dias_mes(2023, m + 1);
  }
  auto& Q = r.tabla("meses", "ETo de cada mes", {{"m", "Mes", ""}, {"p", "Horas de luz del día, parte del año", "%"}, {"f", "Factor f", "mm/día"}, {"eto", "ETo", "mm/día"}, {"mes", "ETo", "mm/mes"}});
  double s = 0;
  for (int m = 0; m < 12; m++) {
    double T = t[m][0], H = t[m][1], n = t[m][2] / N[m], U = t[m][3], p = 100 * N[m] / SN, f = p * (.46 * T + 8.13);
    double a = .0043 * H - n - 1.41, b = .81917 - .0040922 * H + 1.0705 * n + .065649 * U - .0059684 * H * n - .0005967 * H * U;
    double e = std::max(0.0, a + b * f), D = dias_mes(2023, m + 1);
    if (n > 1) r.avisa("aviso", "En el mes " + std::to_string(m + 1) + " hay más horas de sol que las posibles.", "clima");
    Q.filas.push_back({m + 1.0, p, f, e, e * D});
    r.da("m" + std::to_string(m + 1), "ETo del mes " + std::to_string(m + 1), "mm/día", e);
    s += e * D;
  }
  r.da("anual", "ETo del año", "mm", s);
  r.principal = "anual";
  r.graficos.push_back({"ETo de Blaney y Criddle", "meses", "m", "clases", {{"mes", "barras"}}});
  return r;
}

// ---------- ASCE estandarizada, paso horario
static Resultado eto_horaria(const Datos& d, Contexto&) {
  Resultado r;
  const double lat = d.num("lat") * PI / 180, lon = -d.num("lon"), z = d.num("z"), huso = d.num("huso") * -15, hz = d.num("z_viento");
  const int J = d.ent("J");
  const std::string rf = d.op("referencia");
  const bool alta = rf == "alta", fao = rf == "fao56";
  const double Cn = alta ? 66 : 37, dr = 1 + .033 * std::cos(2 * PI * J / 365), de = .409 * std::sin(2 * PI * J / 365 - 1.39), b = 2 * PI * (J - 81) / 364,
               Sc = .1645 * std::sin(2 * b) - .1255 * std::cos(b) - .025 * std::sin(b), ws = std::acos(std::clamp(-std::tan(lat) * std::tan(de), -1.0, 1.0));
  const double Pa = 101.3 * std::pow((293 - .0065 * z) / 293, 5.26), g = .665e-3 * Pa;
  auto t = d.tabla("horas");
  struct H {
    double ra, rel;
  };
  std::vector<H> h;
  double rel = d.num("nubes");  // Rs/Rso que se usa de noche hasta tener uno del final de la tarde
  auto& Q = r.tabla("horas", "ETo de cada hora", {{"h", "Hora", "h"}, {"eto", "ETo", "mm/h"}, {"ra", "Radiación en el borde de la atmósfera", "MJ/m²/h"}, {"rn", "Radiación neta", "MJ/m²/h"}});
  // La tarde del mismo día sirve para la madrugada si está en la tabla
  auto ra_h = [&](double hm) {
    double w = PI / 12 * (hm + .06667 * (huso - lon) + Sc - 12), w1 = std::clamp(w - PI / 24, -ws, ws), w2 = std::clamp(w + PI / 24, -ws, ws);
    if (w1 >= w2) return 0.0;
    return 12 / PI * 4.92 * dr * ((w2 - w1) * std::sin(lat) * std::sin(de) + std::cos(lat) * std::cos(de) * (std::sin(w2) - std::sin(w1)));
  };
  auto rso = [&](double ra) { return (.75 + 2e-5 * z) * ra; };
  auto altura = [&](double hm) {  // ángulo del sol a mitad de la hora
    double w = PI / 12 * (hm + .06667 * (huso - lon) + Sc - 12);
    return std::asin(std::sin(lat) * std::sin(de) + std::cos(lat) * std::cos(de) * std::cos(w));
  };
  double s = 0;
  for (auto& f : t) {
    const double T = f[1], es = presion_saturacion(T), ea = es * f[2] / 100, u2 = f[3] * (hz == 2 ? 1 : 4.87 / std::log(67.8 * hz - 5.42)), Rs = f[4], ra = ra_h(f[0]);
    if (altura(f[0]) > .3 && ra > 0) rel = std::clamp(Rs / rso(ra), .3, 1.0);
    const double fcd = std::clamp(1.35 * rel - .35, .05, 1.0), rnl = 2.042e-10 * fcd * (.34 - .14 * std::sqrt(ea)) * std::pow(T + 273.16, 4), rn = .77 * Rs - rnl;
    const bool dia = rn > 0;
    const double Cd = fao ? .34 : dia ? (alta ? .25 : .24) : (alta ? 1.7 : .96), G = rn * (dia ? (alta ? .04 : .1) : (alta ? .2 : .5));
    const double D = 4098 * es / std::pow(T + 237.3, 2), e = (.408 * D * (rn - G) + g * Cn / (T + 273) * u2 * (es - ea)) / (D + g * (1 + Cd * u2));
    Q.filas.push_back({f[0], e, ra, rn});
    r.da("h" + std::to_string(Q.filas.size()), "ETo a las " + cifra(f[0]) + " h", "mm/h", e);
    s += e;
  }
  r.da("total", "ETo de las horas dadas", "mm", s);
  r.principal = "total";
  if (t.size() == 24) r.da("dia", "ETo del día", "mm/día", s);
  r.graficos.push_back({"ETo de cada hora", "horas", "h", "lineal", {{"eto", "barras"}}});
  return r;
}

// ---------- Cultivos: Kc por etapa, o Kcb + Ke con balance diario
static Resultado cultivo(const Datos& d, Contexto&) {
  Resultado r;
  const double L[4] = {d.num("l_ini"), d.num("l_des"), d.num("l_med"), d.num("l_fin")};
  const bool doble = d.op("metodo") == "doble", estres = doble || d.op("agua") == "balance";
  const double k1 = d.num("k_ini"), k2 = d.num("k_med"), k3 = d.num("k_fin");
  auto kc = [&](double dia) {
    if (dia <= L[0]) return k1;
    if (dia <= L[0] + L[1]) return k1 + (k2 - k1) * (dia - L[0]) / L[1];
    if (dia <= L[0] + L[1] + L[2]) return k2;
    return k2 + (k3 - k2) * std::min(1.0, (dia - L[0] - L[1] - L[2]) / L[3]);
  };
  auto t = d.tabla("dias");
  const double TAW = estres ? d.num("taw") : 0, p0 = estres ? d.num("p") : 0;
  double TEW = 0, REW = 0, fw = 1, hm = 0, De = 0, Dr = estres ? d.num("dr0") : 0;
  if (doble) TEW = d.num("tew"), REW = d.num("rew"), fw = d.num("fw"), hm = d.num("altura"), De = TEW;
  if (doble && REW >= TEW) throw Error("dato", "La evaporación fácil (REW) debe ser menor que la total (TEW).", "rew");
  std::vector<Columna> c{{"dia", "Día", ""}, {"kc", doble ? "Kcb" : "Kc", ""}, {"etc", "ETc sin estrés", "mm"}, {"eta", "ETc real", "mm"}};
  if (estres) c.push_back({"ks", "Ks", ""}), c.push_back({"dr", "Agotamiento de las raíces", "mm"}), c.push_back({"dp", "Percolación", "mm"});
  if (doble) c.push_back({"ke", "Ke", ""}), c.push_back({"ev", "Evaporación del suelo", "mm"});
  auto& Q = r.tabla("dias", "Día a día", c);
  double s1 = 0, s2 = 0, sp = 0, se = 0, sr = 0, sl = 0, dias = 0;
  for (size_t i = 0; i < t.size(); i++) {
    const double e0 = t[i][0], P = std::isnan(t[i][1]) ? 0 : t[i][1], I = std::isnan(t[i][2]) ? 0 : t[i][2], K = kc(i + 1.0);
    double Ke = 0, Ks = 1, dp = 0, E = 0;
    if (doble) {
      const double Kmax = std::max(1.2, K + .05), hh = std::max(.05, hm * std::clamp((K - k1) / std::max(1e-9, k2 - k1), 0.0, 1.0)),
                   fc = std::clamp(std::pow(std::max(0.0, K - .15) / (Kmax - .15), 1 + .5 * hh), 0.0, .99), few = std::min(1 - fc, fw);
      double ini = std::max(0.0, De - P - I / fw);
      double Kr = ini <= REW ? 1 : std::max(0.0, (TEW - ini) / (TEW - REW));
      Ke = std::min(Kr * (Kmax - K), few * Kmax);
      E = Ke * e0;
      De = std::min(TEW, ini + E / few);
    }
    if (estres) {
      double ini = Dr - P - I;
      if (ini < 0) dp = -ini, ini = 0;
      const double p = std::clamp(p0 + .04 * (5 - (K + Ke) * e0), .1, .8), RAW = p * TAW;
      Ks = ini <= RAW ? 1 : std::max(0.0, (TAW - ini) / ((1 - p) * TAW));
      Dr = std::min(TAW, ini + (Ks * K + Ke) * e0);
    }
    const double a = (K + Ke) * e0, b = (Ks * K + Ke) * e0;
    Vec f{i + 1.0, K, a, b};
    if (estres) f.push_back(Ks), f.push_back(Dr), f.push_back(dp);
    if (doble) f.push_back(Ke), f.push_back(E);
    Q.filas.push_back(f);
    s1 += a, s2 += b, sp += dp, se += E, sr += I, sl += P, dias += Ks < 1;
  }
  r.da("etc", "ETc sin estrés", "mm", s1);
  r.da("eta", "ETc real", "mm", s2);
  r.da("lluvia", "Lluvia", "mm", sl);
  r.da("riego", "Riego dado", "mm", sr);
  if (estres) {
    r.da("percolacion", "Percolación", "mm", sp);
    r.da("dias_estres", "Días con estrés", "", dias);
    r.da("dr_final", "Agotamiento al final", "mm", Dr);
    if (dias > .1 * t.size()) r.avisa("aviso", "El cultivo pasa " + cifra(dias) + " días con falta de agua.");
  }
  if (doble) r.da("evaporacion", "Evaporación del suelo", "mm", se);
  if (t.size() < L[0] + L[1] + L[2] + L[3]) r.avisa("nota", "La serie es más corta que el ciclo del cultivo.", "dias");
  r.principal = estres ? "eta" : "etc";
  r.graficos.push_back({"Necesidad de agua del cultivo", "dias", "dia", "lineal", {{"etc", "linea"}, {"eta", "linea"}, {"kc", "linea2"}}});
  if (estres) r.graficos.push_back({"Agua que falta en la zona de raíces", "dias", "dia", "lineal", {{"dr", "area"}}});
  return r;
}

// ---------- Rellenar una serie con sus vecinas
static Resultado relleno(const Datos& d, Contexto&) {
  Resultado r;
  auto t = d.tabla("series");
  const int n = t.size(), K = 5;
  std::vector<Vec> V(K, Vec(n));
  Vec x(n);
  for (int i = 0; i < n; i++) {
    x[i] = t[i][0];
    for (int k = 0; k < K; k++) V[k][i] = t[i][k + 1];
  }
  const std::string m = d.op("metodo");
  Vec D = m == "distancia" ? d.lista("distancias") : Vec{};
  struct E {
    int k;
    double n, r, a, b, razon;
  };
  std::vector<E> e;
  for (int k = 0; k < K; k++) {
    Vec a, b;
    for (int i = 0; i < n; i++)
      if (!std::isnan(x[i]) && !std::isnan(V[k][i])) a.push_back(V[k][i]), b.push_back(x[i]);
    if (a.size() < 12 || desviacion(a) == 0 || desviacion(b) == 0) continue;
    Recta q = recta(a, b);
    e.push_back({k, (double)a.size(), std::copysign(std::sqrt(q.r2), q.b), q.a, q.b, media(a) != 0 ? media(b) / media(a) : NaN});
  }
  if (e.empty()) throw Error("pocos_datos", "Ninguna vecina tiene al menos 12 datos en común con la estación.", "series");
  std::stable_sort(e.begin(), e.end(), [](auto& a, auto& b) { return a.r > b.r; });
  const double rm = d.num("r_minimo");
  const bool neg = d.op("tipo") == "temperatura";
  auto estima = [&](int i) {
    double s = 0, w = 0;
    for (auto& q : e) {
      if (q.r < rm || std::isnan(V[q.k][i])) continue;
      if (m == "regresion") return neg ? q.a + q.b * V[q.k][i] : std::max(0.0, q.a + q.b * V[q.k][i]);
      double p = m == "razon" ? q.r * q.r : 1 / std::pow(q.k < (int)D.size() && D[q.k] > 0 ? D[q.k] : NaN, 2);
      if (std::isnan(p)) throw Error("dato", "Falta la distancia de la vecina " + std::to_string(q.k + 1) + ".", "distancias");
      s += p * (m == "razon" ? (neg ? V[q.k][i] + (media(x) - media(V[q.k])) : V[q.k][i] * q.razon) : V[q.k][i]);
      w += p;
    }
    return w > 0 ? s / w : NaN;
  };
  auto& Q = r.tabla("serie", "Serie completa", {{"i", "Número", ""}, {"x", "Medido", ""}, {"r", "Rellenado", ""}, {"c", "Serie completa", ""}});
  Vec ob, es;
  int fal = 0, que = 0;
  for (int i = 0; i < n; i++) {
    double v = estima(i);
    if (std::isnan(x[i])) {
      fal++;
      que += std::isnan(v);
      Q.filas.push_back({i + 1.0, NaN, v, v});
    } else {
      Q.filas.push_back({i + 1.0, x[i], NaN, x[i]});
      if (!std::isnan(v)) ob.push_back(x[i]), es.push_back(v);
    }
  }
  double e2 = 0, ea = 0;
  for (size_t i = 0; i < ob.size(); i++) e2 += std::pow(ob[i] - es[i], 2) / ob.size(), ea += (es[i] - ob[i]) / ob.size();
  r.da("rellenados", "Datos rellenados", "", fal - que);
  r.da("vacios", "Datos que siguen vacíos", "", que);
  r.da("parte", "Parte de la serie rellenada", "%", 100.0 * (fal - que) / n);
  r.da("rmse", "Error donde sí hay dato", "", std::sqrt(e2));
  r.da("sesgo", "Sesgo donde sí hay dato", "", ea);
  r.da("r", "Correlación con la mejor vecina", "", e[0].r);
  if (fal > .15 * n) r.avisa("aviso", "Se rellena más del 15 % de la serie: el resultado depende más de las vecinas que de la estación.", "series");
  if (e[0].r < .7) r.avisa("aviso", "La mejor vecina se parece poco (r = " + cifra(e[0].r, 3) + ").", "series");
  auto& W = r.tabla("vecinas", "Vecinas", {{"k", "Vecina", ""}, {"n", "Datos en común", ""}, {"r", "Correlación", ""}, {"a", "Ordenada a", ""}, {"b", "Pendiente b", ""}, {"razon", "Razón de medias", ""}});
  for (auto& q : e) W.filas.push_back({q.k + 1.0, q.n, q.r, q.a, q.b, q.razon});
  r.graficos.push_back({"Serie medida y rellenada", "serie", "i", "lineal", {{"x", "linea"}, {"r", "puntos"}}});
  r.principal = "rellenados";
  return r;
}

// ---------- Homogeneidad: SNHT, Buishand y corrección
static double snht(const Vec& q, int& k0) {
  const int n = q.size();
  const double m = media(q), s = desviacion(q);
  double T = 0, a = 0, tot = 0;
  for (double v : q) tot += (v - m) / s;
  k0 = 1;
  for (int k = 1; k < n; k++) {
    a += (q[k - 1] - m) / s;
    double z1 = a / k, z2 = (tot - a) / (n - k), t = k * z1 * z1 + (n - k) * z2 * z2;
    if (t > T) T = t, k0 = k;
  }
  return T;
}
static Resultado homogeneidad(const Datos& d, Contexto& ctx) {
  Resultado r;
  Vec a, x, y;
  const bool suma_ = d.op("ajuste") == "suma";
  bool ref = true;
  for (auto& f : d.tabla("serie"))
    if (!std::isnan(f[0]) && !std::isnan(f[1])) a.push_back(f[0]), x.push_back(f[1]), y.push_back(f[2]), ref &= !std::isnan(f[2]);
  const int n = x.size();
  if (n < 10) throw Error("pocos_datos", "Hacen falta al menos 10 años.", "serie");
  Vec q;
  for (int i = 0; i < n; i++) {
    if (ref && !suma_ && y[i] == 0) throw Error("dato", "La estación de referencia tiene un cero: use la corrección que suma.", "serie");
    q.push_back(!ref ? x[i] : suma_ ? x[i] - y[i] : x[i] / y[i]);
  }
  int k, kk;
  const double T = snht(q, k), m = media(q);
  Vec S;
  double c = 0, mn = 0, mx = 0;
  for (double v : q) c += v - m, mn = std::min(mn, c), mx = std::max(mx, c), S.push_back(c);
  const double R0 = (mx - mn) / desviacion(q, 0) / std::sqrt(n);
  Azar g(ctx.semilla);
  const int B = d.ent("simulaciones");
  int g1 = 0, g2 = 0;
  Vec z = q;
  for (int b = 0; b < B; b++) {
    if (b % 200 == 0) ctx.informa((double)b / B);
    for (int i = n - 1; i > 0; i--) std::swap(z[i], z[g.entero(i + 1)]);
    g1 += snht(z, kk) >= T;
    double s = 0, u = 0, w = 0;
    for (double v : z) s += v - m, u = std::min(u, s), w = std::max(w, s);
    g2 += (w - u) / desviacion(z, 0) / std::sqrt(n) >= R0;
  }
  const double p1 = (g1 + 1.0) / (B + 1), p2 = (g2 + 1.0) / (B + 1);
  Vec A(q.begin(), q.begin() + k), C(q.begin() + k, q.end());
  const double f = suma_ ? media(C) - media(A) : media(C) / media(A);
  const bool corrige = d.op("corregir") == "siempre" || (d.op("corregir") == "si_hace_falta" && p1 < .05);
  r.da("t0", "SNHT, T₀", "", T);
  r.da("p", "Probabilidad de SNHT", "", p1);
  r.da("anio", "Último año antes del salto", "", a[k - 1]);
  r.da("rango", "Rango de Buishand R/√n", "", R0);
  r.da("p_rango", "Probabilidad de Buishand", "", p2);
  r.da("factor", suma_ ? "Corrección que se suma" : "Factor de corrección", "", f);
  auto& Q = r.tabla("serie", "Serie corregida", {{"a", "Año", ""}, {"x", "Original", ""}, {"c", "Corregida", ""}, {"q", ref ? (suma_ ? "Diferencia con la referencia" : "Razón con la referencia") : "Serie probada", ""}, {"s", "Suma de desviaciones", ""}});
  for (int i = 0; i < n; i++) Q.filas.push_back({a[i], x[i], i < k && corrige ? (suma_ ? x[i] + f : x[i] * f) : x[i], q[i], S[i]});
  if (p1 < .05)
    r.avisa("aviso", "Hay un salto después de " + cifra(a[k - 1], 4) + " (p = " + cifra(p1, 2) + "). Busque en la ficha de la estación un cambio de lugar, de aparato o de observador antes de aceptar la corrección.");
  else
    r.avisa("nota", "No se ve un salto (p = " + cifra(p1, 2) + ").");
  if (!ref) r.avisa("aviso", "Sin estación de referencia, un cambio real del clima se confunde con un problema de la estación.", "serie");
  r.graficos.push_back({"Serie original y corregida", "serie", "a", "lineal", {{"x", "linea"}, {"c", "linea"}, {"s", "linea2"}}});
  r.principal = "p";
  r.paso("Probabilidades", "Se barajan los años y se vuelve a calcular", std::to_string(B) + " veces, semilla " + std::to_string(ctx.semilla));
  return r;
}

// ---------- Gradiente con la altitud y lluvia orográfica
static Resultado gradiente(const Datos& d, Contexto&) {
  Resultado r;
  Vec z, v;
  for (auto& f : d.tabla("estaciones"))
    if (!std::isnan(f[0]) && !std::isnan(f[1])) z.push_back(f[0]), v.push_back(f[1]);
  const int n = z.size();
  if (n < 3) throw Error("pocos_datos", "Hacen falta al menos 3 estaciones.", "estaciones");
  if (desviacion(z) == 0) throw Error("dato", "Todas las estaciones están a la misma altitud.", "estaciones");
  const bool ex = d.op("forma") == "exponencial";
  Vec y = v;
  if (ex)
    for (double& q : y) {
      if (q <= 0) throw Error("dato", "La forma exponencial pide valores mayores que cero.", "estaciones");
      q = std::log(q);
    }
  Recta q = recta(z, y);
  auto f = [&](double h) { return ex ? std::exp(q.a + q.b * h) : q.a + q.b * h; };
  const double t = q.b / q.se_b, p = n > 2 ? 2 * (1 - t_cdf(std::fabs(t), n - 2)) : NaN;
  r.da("por_100", ex ? "Cambio por cada 100 m" : "Gradiente por cada 100 m", ex ? "%" : "", ex ? 100 * std::expm1(100 * q.b) : 100 * q.b);
  r.da("a", "Ordenada", "", q.a);
  r.da("b", "Pendiente", "", q.b);
  r.da("r2", "R²", "", q.r2);
  r.da("p", "Probabilidad de que no haya relación", "", p);
  const double mn = *std::min_element(z.begin(), z.end()), mx = *std::max_element(z.begin(), z.end());
  if (d.tiene("franjas")) {
    double s = 0, A = 0, fu = 0;
    auto& T = r.tabla("franjas", "Valor en cada franja de altitud", {{"z", "Altitud media", "m"}, {"area", "Área", "km²"}, {"v", "Valor", ""}});
    for (auto& w : d.tabla("franjas")) {
      double h = (w[0] + w[1]) / 2;
      T.filas.push_back({h, w[2], f(h)});
      s += w[2] * f(h);
      A += w[2];
      if (h < mn || h > mx) fu += w[2];
    }
    if (A > 0) {
      r.da("media", "Media de la cuenca", "", s / A);
      r.da("fuera", "Área fuera del intervalo de las estaciones", "%", 100 * fu / A);
      if (fu > .2 * A) r.avisa("aviso", "El " + cifra(100 * fu / A, 3) + " % de la cuenca está más alto o más bajo que las estaciones: ahí el gradiente se extrapola.", "estaciones");
      r.principal = "media";
      r.graficos.push_back({"Valor en cada franja", "franjas", "z", "lineal", {{"v", "linea"}, {"area", "barras2"}}});
    }
  }
  auto& T = r.tabla("recta", "Estaciones y gradiente", {{"z", "Altitud", "m"}, {"v", "Estaciones", ""}, {"f", "Gradiente", ""}});
  for (int i = 0; i < n; i++) T.filas.push_back({z[i], v[i], f(z[i])});
  std::sort(T.filas.begin(), T.filas.end());
  r.graficos.insert(r.graficos.begin(), {"Cambio con la altitud", "recta", "z", "lineal", {{"v", "puntos"}, {"f", "linea"}}});
  if (p > .05) r.avisa("grave", "La relación con la altitud no es clara (probabilidad " + cifra(p, 2) + "). No la use para llevar valores a otra altura.", "estaciones");
  if (n < 6) r.avisa("aviso", "Son pocas estaciones para un gradiente.", "estaciones");
  if (f(mn) < 0 || f(mx) < 0) r.avisa("aviso", "El gradiente da valores negativos dentro del intervalo. Si es lluvia, pruebe la forma exponencial.");
  return r;
}

void inscribe_clima(Registro& R) {
  Vec T;
  for (int i = 0; i < 730; i++) T.push_back(std::round(10 * (9.5 + 2.2 * std::cos(2 * PI * (i - 30) / 365.25) + 1.3 * std::sin(i * .7))) / 10);
  R.inscribe({"met.oudin",
              "ETP diaria de Oudin, solo con temperatura",
              M,
              "Evapotranspiración",
              "Evapotranspiración potencial de cada día desde la temperatura media y la latitud. Es la que piden los modelos GR.",
              "ETP = Ra/λ·(T + 5)/100 si T > −5 °C;  λ = 2.45 MJ/kg",
              {entero("inicio", "Primer día", "AAAAMMDD", 20100101, 15000101, 23001231), lista("tmed", "Temperatura media diaria", "°C", T, -60, 50),
               numero("lat", "Latitud (sur negativa)", "°", -11.45, -66, 66)},
              {"La temperatura resume lo que pasa con la radiación, el viento y la humedad."},
              {"Se ajustó para que los modelos lluvia-caudal den buen caudal, no para programar riego.", "En la puna, donde la radiación es alta y el aire frío, puede quedarse corta."},
              {{"Oudin, L., Hervieu, F., Michel, C., Perrin, C., Andréassian, V., Anctil, F. y Loumagne, C. (2005). Which potential evapotranspiration input for a lumped rainfall-runoff model? Part 2. J. Hydrol., 303, 290-306.", "10.1016/j.jhydrol.2004.08.026"}}},
             oudin);
  const Fuente FAO56{"Allen, R. G., Pereira, L. S., Raes, D. y Smith, M. (1998). Crop evapotranspiration. FAO Irrigation and Drainage Paper 56. Roma.", ""};
  R.inscribe({"met.blaney_criddle", "ETo mensual de Blaney y Criddle (FAO-24)", M, "Evapotranspiración",
              "ETo de cada mes con temperatura, humedad mínima, horas de sol y viento de día.",
              "ETo = a + b·p(0.46T + 8.13);  a = 0.0043HRmín − n/N − 1.41",
              {numero("lat", "Latitud (sur negativa)", "°", -11.4, -66, 66),
               tabla("clima", "Clima medio de enero a diciembre", {{"t", "T. media", "°C"}, {"hr", "HR mínima", "%"}, {"n", "Horas de sol", "h"}, {"u", "Viento de día", "m/s"}},
                     {{10.6, 55, 4.6, 2.1}, {10.6, 57, 4.2, 2}, {10.6, 57, 4.5, 1.9}, {10.7, 48, 6.1, 2}, {10.3, 36, 7.9, 2.1}, {9.7, 29, 8.4, 2.3},
                      {9.4, 26, 8.6, 2.5}, {10.1, 27, 8.2, 2.6}, {10.7, 33, 7, 2.6}, {11.2, 37, 6.6, 2.5}, {11.2, 39, 6.5, 2.4}, {10.9, 49, 5.2, 2.2}})},
              {"Los valores son medias del mes."}, {"No la use para periodos de menos de un mes.", "En altura da de menos, porque el aire frío no refleja la radiación: compárela con Penman-Monteith."},
              {{"Doorenbos, J. y Pruitt, W. O. (1977). Guidelines for predicting crop water requirements. FAO Irrigation and Drainage Paper 24. Roma.", ""},
               {"Frevert, D. K., Hill, R. W. y Braaten, B. C. (1983). Estimation of FAO evapotranspiration coefficients. J. Irrig. Drain. Eng., 109, 265-270.", "10.1061/(ASCE)0733-9437(1983)109:2(265)"}}},
             blaney);
  std::vector<Vec> H;
  for (int h = 0; h < 24; h++) {
    double s = std::max(0.0, std::sin(PI * (h + .5 - 6) / 12));
    H.push_back({h + .5, std::round(10 * (8 + 9 * std::sin(PI * (h + .5 - 9) / 12))) / 10, std::round(65 - 28 * std::sin(PI * (h + .5 - 9) / 12)), std::round(10 * (1 + 2.2 * s)) / 10, std::round(100 * 3.1 * s) / 100});
  }
  R.inscribe({"met.eto_horaria", "ETo horaria: ASCE estandarizada", M, "Evapotranspiración",
              "Evapotranspiración de referencia hora por hora, para pasto bajo o alfalfa.",
              "ETo = [0.408Δ(Rn − G) + γ·Cn/(T + 273)·u₂(es − ea)] / [Δ + γ(1 + Cd·u₂)]",
              {numero("lat", "Latitud (sur negativa)", "°", -11.4, -66, 66), numero("lon", "Longitud (oeste negativa)", "°", -76.4, -180, 180), numero("huso", "Hora oficial respecto de Greenwich", "h", -5, -12, 14).usual(),
               numero("z", "Altitud", "m", 3200, -430, 6500), entero("J", "Día del año", "", 60, 1, 366), numero("z_viento", "Altura del anemómetro", "m", 2, .5, 100).usual(),
               opcion("referencia", "Referencia", {{"baja", "Pasto de 0.12 m (ASCE)"}, {"alta", "Alfalfa de 0.50 m (ASCE)"}, {"fao56", "Pasto, FAO-56 horario"}}),
               numero("nubes", "Rs/Rso de la noche, si no hay tarde medida", "", .8, .3, 1).usual(),
               tabla("horas", "Datos de cada hora", {{"h", "Mitad de la hora", "h"}, {"t", "Temperatura", "°C"}, {"hr", "Humedad", "%"}, {"u", "Viento", "m/s"}, {"rs", "Radiación solar", "MJ/m²/h"}}, H)},
              {"La hora es la mitad del intervalo: de 14:00 a 15:00 se escribe 14.5."}, {"Pide radiación medida cada hora."},
              {{"ASCE-EWRI (2005). The ASCE Standardized Reference Evapotranspiration Equation. American Society of Civil Engineers.", "10.1061/9780784408056"}, FAO56}},
             eto_horaria);
  std::vector<Vec> K;
  for (int i = 0; i < 130; i++) K.push_back({std::round(10 * (4 + .8 * std::sin(i / 21.0))) / 10, i % 13 == 4 ? 12.0 : 0.0, i % 10 == 0 ? 30.0 : 0.0});
  R.inscribe({"met.cultivo", "Agua que pide un cultivo: Kc por etapa o Kcb + Ke", M, "Evapotranspiración",
              "ETc diaria de un cultivo con el Kc de cada etapa. Con el balance del suelo, también la falta de agua (Ks) y la evaporación del suelo (Ke).",
              "ETc = (Ks·Kcb + Ke)·ETo;  Ks = (TAW − Dr)/[(1 − p)TAW]",
              {opcion("metodo", "Coeficiente", {{"simple", "Kc único"}, {"doble", "Kcb y Ke, separados"}}), numero("k_ini", "Kc o Kcb inicial", "", .5, .1, 1.5), numero("k_med", "Kc o Kcb medio", "", 1.15, .1, 1.5),
               numero("k_fin", "Kc o Kcb final", "", .75, .1, 1.5), numero("l_ini", "Etapa inicial", "días", 25, 1, 200), numero("l_des", "Desarrollo", "días", 30, 1, 200), numero("l_med", "Media", "días", 45, 1, 250),
               numero("l_fin", "Final", "días", 30, 1, 200),
               opcion("agua", "Balance del suelo", {{"sin", "No: agua sin límite"}, {"balance", "Sí: con lluvia y riego"}}).si("metodo=simple"),
               numero("taw", "Agua disponible en las raíces, TAW", "mm", 80, 5, 600).puede_faltar().nota("Hace falta con balance o con Kcb y Ke."), numero("p", "Parte fácil de tomar, p", "", .35, .1, .8).puede_faltar(),
               numero("dr0", "Agotamiento al empezar", "mm", 10, 0, 600).puede_faltar(), numero("tew", "Agua evaporable de la capa de arriba, TEW", "mm", 22, 1, 60).si("metodo=doble"), numero("rew", "Parte fácil, REW", "mm", 8, 0, 20).si("metodo=doble"),
               numero("fw", "Parte del suelo que moja el riego", "", 1, .05, 1).si("metodo=doble"), numero("altura", "Altura máxima del cultivo", "m", .6, .05, 10).si("metodo=doble"),
               tabla("dias", "Datos de cada día", {{"eto", "ETo", "mm"}, {"p", "Lluvia", "mm"}, {"i", "Riego", "mm"}}, K)},
              {"La lluvia y el riego entran al empezar el día.", "Sin escorrentía ni ascenso capilar."}, {"Los Kc de tablas son para clima subhúmedo: corríjalos si el lugar es muy seco o con viento."}, {FAO56}},
             cultivo);
  std::vector<Vec> F;
  Azar g(21);
  for (int i = 0; i < 96; i++) {
    double b = 60 * (1 + std::cos(2 * PI * (i % 12 - 1) / 12)) * (1 + .25 * g.n());
    auto q = [&](double f) { return std::max(0.0, std::round(10 * (f * b + 5 * g.n())) / 10); };
    F.push_back({i % 11 == 3 || (i > 40 && i < 45) ? NaN : q(1), q(.9), q(1.15), i < 20 ? NaN : q(.7), NaN, NaN});
  }
  R.inscribe({"met.relleno", "Rellenar una serie con estaciones vecinas", M, "Lluvia",
              "Completa los huecos de una serie con hasta cinco vecinas y dice cuánto se equivoca donde sí hay dato.",
              "x = a + b·v;  o  x = Σ rᵢ²(x̄/v̄ᵢ)vᵢ / Σ rᵢ²",
              {tabla("series", "Estación y vecinas", {{"x", "Estación", ""}, {"v1", "Vecina 1", ""}, {"v2", "Vecina 2", ""}, {"v3", "Vecina 3", ""}, {"v4", "Vecina 4", ""}, {"v5", "Vecina 5", ""}}, F),
               opcion("metodo", "Método", {{"regresion", "Regresión con la mejor vecina"}, {"razon", "Razón de medias, pesada por la correlación"}, {"distancia", "Distancia inversa"}}),
               lista("distancias", "Distancia de cada vecina", "km", {8, 14, 21}, .01, 2000).si("metodo=distancia"), opcion("tipo", "Qué es", {{"lluvia", "Lluvia o caudal (no baja de cero)"}, {"temperatura", "Temperatura"}}),
               numero("r_minimo", "Correlación mínima para usar una vecina", "", .5, 0, 1).usual()},
              {"Las vecinas tienen el mismo régimen que la estación."}, {"Los valores rellenados varían menos que los reales: no los use para máximos.", "En lluvia diaria la relación es débil; es mejor rellenar meses."},
              {{"Paulhus, J. L. H. y Kohler, M. A. (1952). Interpolation of missing precipitation records. Mon. Weather Rev., 80, 129-133.", ""},
               {"Teegavarapu, R. S. V. y Chandramouli, V. (2005). Improved weighting methods, deterministic and stochastic data-driven models for estimation of missing precipitation records. J. Hydrol., 312, 191-206.", "10.1016/j.jhydrol.2005.02.015"}}},
             relleno);
  std::vector<Vec> S;
  for (int i = 0; i < 40; i++) {
    double b = 700 * (1 + .18 * g.n());
    S.push_back({1980.0 + i, std::round(b * (i < 17 ? .82 : 1) * (1 + .05 * g.n())), std::round(1.1 * b)});
  }
  R.inscribe({"met.homogeneidad", "Homogeneidad: SNHT, Buishand y corrección", M, "Lluvia",
              "Busca un salto artificial en una estación comparándola con una de referencia, y corrige la parte vieja.",
              "T(k) = k·z̄₁² + (n − k)·z̄₂²;  R = (máx S − mín S)/s",
              {tabla("serie", "Totales o medias anuales", {{"a", "Año", ""}, {"x", "Estación", ""}, {"y", "Referencia (opcional)", ""}}, S), opcion("ajuste", "Cómo se corrige", {{"factor", "Multiplicando (lluvia, caudal)"}, {"suma", "Sumando (temperatura)"}}),
               opcion("corregir", "Corregir", {{"si_hace_falta", "Solo si el salto es claro"}, {"siempre", "Siempre"}, {"nunca", "Nunca"}}), entero("simulaciones", "Veces que se barajan los años", "", 2000, 200, 100000).usual()},
              {"La estación de referencia es homogénea.", "Hay un solo salto."}, {"Una corrección sin una causa conocida puede borrar un cambio real."},
              {{"Alexandersson, H. (1986). A homogeneity test applied to precipitation data. J. Climatol., 6, 661-675.", "10.1002/joc.3370060607"}, {"Buishand, T. A. (1982). Some methods for testing the homogeneity of rainfall records. J. Hydrol., 58, 11-27.", "10.1016/0022-1694(82)90066-X"}}},
             homogeneidad);
  R.inscribe({"met.gradiente", "Gradiente con la altitud (lluvia orográfica o temperatura)", M, "Lluvia",
              "Relación de la lluvia o la temperatura con la altura, y su media en la cuenca por franjas de altitud.",
              "x(z) = a + b·z;  media = Σ Aᵢ·x(zᵢ)/ΣAᵢ",
              {tabla("estaciones", "Estaciones", {{"z", "Altitud", "m"}, {"v", "Valor", ""}}, {{950, 62}, {1450, 118}, {2100, 214}, {2680, 305}, {3150, 392}, {3560, 448}, {4020, 571}, {4400, 610}}),
               opcion("forma", "Forma", {{"lineal", "Recta"}, {"exponencial", "Exponencial (no baja de cero)"}}),
               [] { auto e = tabla("franjas", "Franjas de altitud de la cuenca", {{"a", "Desde", "m"}, {"b", "Hasta", "m"}, {"s", "Área", "km²"}}, {{2600, 3200, 22}, {3200, 3800, 61}, {3800, 4400, 140}, {4400, 5200, 95}}); e.puede_faltar(); return e; }()},
              {"Las estaciones miran a la misma vertiente."}, {"En los Andes la lluvia puede bajar otra vez en lo más alto: no extrapole por encima de la última estación."},
              {{"Daly, C., Neilson, R. P. y Phillips, D. L. (1994). A statistical-topographic model for mapping climatological precipitation over mountainous terrain. J. Appl. Meteorol., 33, 140-158.", ""}}},
             gradiente);
}
}  // namespace ys
