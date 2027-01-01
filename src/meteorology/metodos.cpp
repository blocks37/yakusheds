// YakuSheds · Hidrometeorología: métodos inscritos.
#include "../core/apoyo.h"
#include "../core/registro.h"
#include "../data/fechas.h"
#include "../statistics/distribuciones.h"
#include "eto.h"
#include "tormenta.h"
namespace ys {
static const Fuente CHOW{"Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.", ""};
static const Fuente FAO{
    "Allen, R. G., Pereira, L. S., Raes, D. y Smith, M. (1998). Crop evapotranspiration. FAO Irrigation and Drainage "
    "Paper 56. Roma.",
    ""};

// ---------- Radiación y ETo
double presion_saturacion(double T) { return 0.6108 * std::exp(17.27 * T / (T + 237.3)); }
Sol radiacion_extraterrestre(double lat, int J) {
  double p = lat * PI / 180, dr = 1 + 0.033 * std::cos(2 * PI * J / 365),
         de = 0.409 * std::sin(2 * PI * J / 365 - 1.39),
         ws = std::acos(std::clamp(-std::tan(p) * std::tan(de), -1.0, 1.0));
  return {24 * 60 / PI * 0.0820 * dr * (ws * std::sin(p) * std::sin(de) + std::cos(p) * std::cos(de) * std::sin(ws)),
          24 / PI * ws};
}
double radiacion_neta(const DiaClima& d) {
  double rso = (0.75 + 2e-5 * d.z) * radiacion_extraterrestre(d.lat, d.J).ra, q = std::clamp(d.rs / rso, 0.33, 1.0),
         sb = 4.903e-9 * (std::pow(d.tmax + 273.16, 4) + std::pow(d.tmin + 273.16, 4)) / 2;
  return 0.77 * d.rs - sb * (0.34 - 0.14 * std::sqrt(d.ea)) * (1.35 * q - 0.35);
}
static double gama(double z) { return 0.665e-3 * 101.3 * std::pow((293 - 0.0065 * z) / 293, 5.26); }
static double delta(double T) { return 4098 * presion_saturacion(T) / std::pow(T + 237.3, 2); }
double eto_penman(const DiaClima& d, double rn, double g) {
  double T = (d.tmax + d.tmin) / 2, D = delta(T), G = gama(d.z),
         es = (presion_saturacion(d.tmax) + presion_saturacion(d.tmin)) / 2;
  return (0.408 * D * (rn - g) + G * 900 / (T + 273) * d.u2 * (es - d.ea)) / (D + G * (1 + 0.34 * d.u2));
}
double eto_hargreaves(double ra, double tx, double tn) {
  return 0.0023 * ((tx + tn) / 2 + 17.8) * std::sqrt(std::max(0.0, tx - tn)) * 0.408 * ra;
}
double eto_priestley(const DiaClima& d, double rn) {
  double D = delta((d.tmax + d.tmin) / 2);
  return 1.26 * D / (D + gama(d.z)) * rn / 2.45;
}
double eto_turc(double t, double hr, double rs) {
  return t <= 0 ? 0 : 0.013 * t / (t + 15) * (23.8846 * rs + 50) * (hr < 50 ? 1 + (50 - hr) / 70 : 1);
}
static const int DIAS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
Vec etp_thornthwaite(double lat, const Vec& t) {
  double I = 0;
  for (double v : t) I += std::pow(std::max(v, 0.0) / 5, 1.514);
  Vec e;
  double a = 6.75e-7 * I * I * I - 7.71e-5 * I * I + 0.01792 * I + 0.49239;
  for (int m = 0; m < 12; m++) {
    double q = t[m] <= 0 || I <= 0 ? 0
               : t[m] >= 26.5      ? -415.85 + 32.24 * t[m] - 0.43 * t[m] * t[m]
                                   : 16 * std::pow(10 * t[m] / I, a);
    e.push_back(q * radiacion_extraterrestre(lat, (int)(30.4 * (m + 1) - 15)).horas / 12 * DIAS[m] / 30);
  }
  return e;
}

static double u2(double u, double z) { return z == 2 ? u : u * 4.87 / std::log(67.8 * z - 5.42); }
static Resultado eto_diaria(const Datos& d, Contexto&) {
  Resultado r;
  DiaClima c{d.num("lat"), d.ent("J"), d.num("z"), d.num("tmax"), d.num("tmin"), 0, 0, 0};
  if (c.tmin > c.tmax) throw Error("dato", "La temperatura mínima es mayor que la máxima.", "tmin");
  double ex = presion_saturacion(c.tmax), en = presion_saturacion(c.tmin), es = (ex + en) / 2;
  std::string h = d.op("humedad"), q = d.op("radiacion");
  Sol s = radiacion_extraterrestre(c.lat, c.J);
  double rso = (0.75 + 2e-5 * c.z) * s.ra;
  c.ea = h == "max_min" ? (en * d.num("hr_max") + ex * d.num("hr_min")) / 200
         : h == "media" ? es * d.num("hr_media") / 100
         : h == "rocio" ? presion_saturacion(d.num("t_rocio"))
                        : en;
  if (h == "tmin")
    r.avisa("aviso",
            "Sin humedad medida se supuso que el punto de rocío es la temperatura mínima. En zonas áridas esto da "
            "humedad de más.",
            "humedad");
  c.u2 = u2(d.num("viento"), d.num("z_viento"));
  if (q == "horas_sol") {
    double n = d.num("horas_sol");
    if (n > s.horas + .01)
      throw Error("fuera_de_intervalo", "Ese día el sol puede verse como máximo " + cifra(s.horas, 3) + " horas.",
                  "horas_sol");
    c.rs = (0.25 + 0.5 * n / s.horas) * s.ra;
  } else if (q == "medida")
    c.rs = d.num("rs");
  else
    c.rs = std::min(d.num("krs") * std::sqrt(c.tmax - c.tmin) * s.ra, rso);
  if (c.rs > 1.05 * rso)
    r.avisa("aviso",
            "La radiación solar pasa de la de cielo despejado (" + cifra(rso, 4) + " MJ/m²/día). Revise el dato.",
            "rs");
  double rn = radiacion_neta(c), e = eto_penman(c, rn);
  r.da("eto", "ETo", "mm/día", e);
  r.da("rn", "Radiación neta", "MJ/m²/día", rn);
  r.da("rs", "Radiación solar", "MJ/m²/día", c.rs);
  r.da("ra", "Radiación extraterrestre", "MJ/m²/día", s.ra);
  r.da("horas", "Horas de sol posibles", "h", s.horas);
  r.da("es", "Presión de vapor de saturación", "kPa", es);
  r.da("ea", "Presión de vapor real", "kPa", c.ea);
  r.da("u2", "Viento a 2 m", "m/s", c.u2);
  r.da("hargreaves", "ETo de Hargreaves, para comparar", "mm/día", eto_hargreaves(s.ra, c.tmax, c.tmin));
  r.paso("Radiación neta", "Rn = 0.77·Rs − Rnl", "Rn = " + cifra(rn, 4) + " MJ/m²/día");
  r.paso("Penman-Monteith", "ETo = [0.408Δ(Rn − G) + γ·900/(T + 273)·u₂(es − ea)] / [Δ + γ(1 + 0.34u₂)]",
         "ETo = " + cifra(e, 4) + " mm/día");
  return r;
}
static Resultado eto_mensual(const Datos& d, Contexto&) {
  Resultado r;
  auto t = d.tabla("clima");
  if (t.size() != 12) throw Error("dato", "La tabla debe tener 12 filas, de enero a diciembre.", "clima");
  double lat = d.num("lat"), z = d.num("z");
  Vec tm;
  for (auto& f : t) {
    for (double v : f)
      if (std::isnan(v)) throw Error("falta_dato", "La tabla de clima no puede tener celdas vacías.", "clima");
    if (f[1] > f[0]) throw Error("dato", "Hay un mes con la mínima mayor que la máxima.", "clima");
    tm.push_back((f[0] + f[1]) / 2);
  }
  Vec th = etp_thornthwaite(lat, tm), S(5, 0);
  auto& T = r.tabla("meses", "ETo por mes y método",
                    {{"mes", "Mes", ""},
                     {"pm", "Penman-Monteith", "mm"},
                     {"hs", "Hargreaves-Samani", "mm"},
                     {"pt", "Priestley-Taylor", "mm"},
                     {"turc", "Turc", "mm"},
                     {"th", "Thornthwaite", "mm"}});
  for (int m = 0; m < 12; m++) {
    auto& f = t[m];
    int J = (int)(30.4 * (m + 1) - 15);
    Sol s = radiacion_extraterrestre(lat, J);
    DiaClima c{lat,  J,
               z,    f[0],
               f[1], f[2] / 100 * (presion_saturacion(f[0]) + presion_saturacion(f[1])) / 2,
               f[3], (0.25 + 0.5 * std::min(f[4], s.horas) / s.horas) * s.ra};
    double rn = radiacion_neta(c), n = DIAS[m];
    Vec q{(double)m + 1,
          n * eto_penman(c, rn),
          n * eto_hargreaves(s.ra, f[0], f[1]),
          n * eto_priestley(c, rn),
          n * eto_turc(tm[m], f[2], c.rs),
          th[m]};
    T.filas.push_back(q);
    for (int k = 0; k < 5; k++) S[k] += q[k + 1];
  }
  const char* N[5][2] = {{"pm", "Penman-Monteith"},
                         {"hs", "Hargreaves-Samani"},
                         {"pt", "Priestley-Taylor"},
                         {"turc", "Turc"},
                         {"th", "Thornthwaite"}};
  for (int k = 0; k < 5; k++) r.da(N[k][0], std::string("ETo del año, ") + N[k][1], "mm", S[k]);
  r.avisa("nota",
          "Penman-Monteith es el método de referencia de la FAO. Los otros cuatro usan menos datos y necesitan "
          "calibración local.");
  r.graficos.push_back({"ETo por mes",
                        "meses",
                        "mes",
                        "lineal",
                        {{"pm", "linea"}, {"hs", "linea"}, {"pt", "linea"}, {"turc", "linea"}, {"th", "linea"}}});
  return r;
}

// ---------- Lluvia
static Resultado faltantes(const Datos& d, Contexto&) {
  Resultado r;
  auto t = d.tabla("vecinas");
  double P = 0;
  if (t.size() < 2) throw Error("pocos_datos", "Use al menos dos estaciones vecinas.", "vecinas");
  if (d.op("metodo") == "razon_normal") {
    double N = d.num("normal");
    bool lejos = false;
    for (auto& f : t) {
      if (!(f[1] > 0)) throw Error("dato", "La lluvia normal de cada estación debe ser mayor que cero.", "vecinas");
      P += f[0] / f[1] * N / t.size();
      lejos |= std::fabs(f[1] / N - 1) > .5;
    }
    if (lejos)
      r.avisa("aviso", "Alguna vecina tiene una lluvia normal que difiere más de 50 % de la estación.", "vecinas");
    r.paso("Razón normal", "P_x = Σ((N_x/Nᵢ)·Pᵢ)/n", "P_x = " + cifra(P, 4) + " mm, con n = " + std::to_string(t.size()));
  } else {
    double k = d.num("exponente"), a = 0, b = 0;
    for (auto& f : t) {
      if (!(f[1] > 0)) throw Error("dato", "La distancia debe ser mayor que cero.", "vecinas");
      double w = std::pow(f[1], -k);
      a += w * f[0];
      b += w;
    }
    P = a / b;
    r.paso("Distancia inversa", "P_x = Σ(Pᵢ/dᵢ^k)/Σ(1/dᵢ^k)", "P_x = " + cifra(a, 4) + "/" + cifra(b, 4) + " = " + cifra(P, 4) + " mm, con k = " + cifra(k));
    r.avisa("nota", "Este método no tiene en cuenta la altitud.");
  }
  if (t.size() < 3) r.avisa("aviso", "Con menos de tres vecinas la estimación es débil.", "vecinas");
  r.da("lluvia", "Lluvia estimada", "mm", P);
  return r;
}
static Resultado doble_masa(const Datos& d, Contexto&) {
  Resultado r;
  auto t = d.tabla("anual");
  std::map<double, Vec> m;
  for (auto& f : t) {
    if (std::isnan(f[1]) || std::isnan(f[2]))
      throw Error("falta_dato", "La doble masa pide series completas: rellene los huecos antes.", "anual");
    if (!m.emplace(f[0], f).second)
      throw Error("anio_repetido", "El año " + cifra(f[0]) + " aparece dos veces.", "anual");
  }
  double q = d.num("quiebre"), X = 0, Y = 0, Xk = NaN, Yk = NaN;
  int n1 = 0;
  auto& T = r.tabla("masa", "Curva de doble masa",
                    {{"anio", "Año", ""}, {"x", "Patrón acumulado", "mm"}, {"y", "Estación acumulada", "mm"}});
  for (auto& [a, f] : m) {
    X += f[2];
    Y += f[1];
    T.filas.push_back({a, X, Y});
    if (a <= q) {
      Xk = X;
      Yk = Y;
      n1++;
    }
  }
  int n2 = m.size() - n1;
  if (n1 < 3 || n2 < 3) throw Error("pocos_datos", "Cada tramo necesita al menos 3 años.", "quiebre");
  if (n1 < 5 || n2 < 5) r.avisa("aviso", "Un cambio de menos de 5 años puede ser casual.");
  double p1 = Yk / Xk, p2 = (Y - Yk) / (X - Xk);
  r.da("m1", "Pendiente hasta el quiebre", "", p1);
  r.da("m2", "Pendiente después", "", p2);
  r.da("factor", "Factor para corregir el tramo antiguo", "", p2 / p1);
  r.paso("Pendientes", "m = ΔY/ΔX en cada tramo", "m_1 = " + cifra(Yk) + "/" + cifra(Xk) + " = " + cifra(p1, 4) + ";  m_2 = " + cifra(Y - Yk) + "/" + cifra(X - Xk) + " = " + cifra(p2, 4));
  r.paso("Factor", "F = m_2/m_1", "F = " + cifra(p2 / p1, 4));
  r.avisa("aviso", "Corrija la serie solo si la historia de la estación explica el quiebre.");
  r.graficos.push_back({"Doble masa", "masa", "x", "lineal", {{"y", "linea"}, {"y", "puntos"}}});
  return r;
}
static Resultado lluvia_media(const Datos& d, Contexto&) {
  Resultado r;
  std::string m = d.op("metodo");
  double a = 0, b = 0;
  if (m == "aritmetica") {
    Vec x = d.lista("lluvias");
    for (double v : x) {
      if (std::isnan(v)) throw Error("falta_dato", "Hay una lluvia sin dato.", "lluvias");
      a += v;
    }
    b = x.size();
    r.avisa("nota", "La media simple solo sirve con estaciones bien repartidas en terreno llano.");
  } else if (m == "areas")
    for (auto& f : d.tabla("areas")) {
      if (!(f[1] >= 0)) throw Error("dato", "Las áreas no pueden ser negativas.", "areas");
      a += f[0] * f[1];
      b += f[1];
    }
  else
    for (auto& f : d.tabla("isoyetas")) {
      a += (f[0] + f[1]) / 2 * f[2];
      b += f[2];
    }
  if (!(b > 0)) throw Error("dato", "La suma de áreas es cero.");
  r.da("lluvia", "Lluvia media", "mm", a / b);
  if (m != "aritmetica") r.da("area", "Área total", "km²", b);
  r.paso("Lluvia media", m == "aritmetica" ? "P = ΣPᵢ/n" : "P = Σ(Pᵢ·Aᵢ)/ΣAᵢ", "P = " + cifra(a) + "/" + cifra(b) + " = " + cifra(a / b, 4) + " mm");
  return r;
}
static Resultado thiessen(const Datos& d, Contexto&) {
  Resultado r;
  auto V = d.tabla("contorno"), E = d.tabla("estaciones");
  if (V.size() < 3) throw Error("pocos_datos", "El contorno necesita al menos 3 vértices.", "contorno");
  auto area = [](const std::vector<Vec>& p) {
    double s = 0;
    for (size_t i = 0; i < p.size(); i++) {
      auto &a = p[i], &b = p[(i + 1) % p.size()];
      s += a[0] * b[1] - b[0] * a[1];
    }
    return std::fabs(s) / 2;
  };
  double A = area(V), S = 0, sa = 0;
  auto& T =
      r.tabla("pesos", "Área de cada estación",
              {{"i", "Estación", ""}, {"lluvia", "Lluvia", "mm"}, {"area", "Área", "km²"}, {"peso", "Peso", "%"}});
  for (size_t i = 0; i < E.size(); i++) {
    auto p = V;
    for (size_t j = 0; j < E.size() && !p.empty(); j++)
      if (j != i) {
        double dx = E[j][0] - E[i][0], dy = E[j][1] - E[i][1],
               c = (E[j][0] * E[j][0] + E[j][1] * E[j][1] - E[i][0] * E[i][0] - E[i][1] * E[i][1]) / 2;
        if (dx == 0 && dy == 0) throw Error("dato", "Hay dos estaciones en el mismo punto.", "estaciones");
        std::vector<Vec> q;
        for (size_t k = 0; k < p.size(); k++) {
          auto &a = p[k], &b = p[(k + 1) % p.size()];
          double fa = c - a[0] * dx - a[1] * dy, fb = c - b[0] * dx - b[1] * dy;
          if (fa >= 0) q.push_back(a);
          if (fa * fb < 0) {
            double t = fa / (fa - fb);
            q.push_back({a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1])});
          }
        }
        p = q;
      }
    double ai = p.size() < 3 ? 0 : area(p);
    S += ai * E[i][2];
    sa += ai;
    T.filas.push_back({(double)i + 1, E[i][2], ai / 1e6, 100 * ai / A});
  }
  if (std::fabs(sa / A - 1) > 1e-6)
    r.avisa("aviso", "Las áreas no suman la de la cuenca: revise si el contorno se cruza.", "contorno");
  r.da("lluvia", "Lluvia media", "mm", S / sa);
  r.da("area", "Área de la cuenca", "km²", A / 1e6);
  return r;
}

// ---------- Intensidad, duración y frecuencia
static Resultado idf_ajuste(const Datos& d, Contexto&) {
  Resultado r;
  std::vector<Vec> t;
  for (auto& f : d.tabla("datos")) {
    if (!(f[0] > 0 && f[1] > 0 && f[2] > 0))
      throw Error("dato", "Periodo, duración e intensidad deben ser mayores que cero.", "datos");
    t.push_back(f);
  }
  if (t.size() < 6) throw Error("pocos_datos", "Hacen falta al menos 6 filas.", "datos");
  Vec y;
  for (auto& f : t) y.push_back(std::log(f[2]));
  auto aj = [&](double b, Vec& c) {
    std::vector<Vec> X;
    for (auto& f : t) X.push_back({1, std::log(f[0]), -std::log(f[1] + b)});
    c = minimos_cuadrados(X, y);
    double s = 0;
    for (size_t i = 0; i < y.size(); i++) s += std::pow(y[i] - X[i][0] * c[0] - X[i][1] * c[1] - X[i][2] * c[2], 2);
    return s;
  };
  Vec c;
  double b = 0;
  if (d.op("ecuacion") == "sherman") {
    b = minimo1d(
        [&](double q) {
          Vec k;
          return aj(q, k);
        },
        0, 120, 1e-10);
    if (b < 1e-6) b = 0;
  }
  double s = aj(b, c), v = 0, my = media(y);
  for (double q : y) v += (q - my) * (q - my);
  r.da("K", "K", "", std::exp(c[0]));
  r.da("m", "m", "", c[1]);
  r.da("n", "n", "", c[2]);
  r.da("b", "b", "min", b);
  r.da("r2", "R² en logaritmos", "", 1 - s / v);
  auto& T = r.tabla("ajuste", "Datos y ajuste",
                    {{"T", "Periodo", "años"},
                     {"d", "Duración", "min"},
                     {"i", "Dato", "mm/h"},
                     {"e", "Ajuste", "mm/h"},
                     {"dif", "Diferencia", "%"}});
  double pe = 0;
  for (auto& f : t) {
    double e = std::exp(c[0]) * std::pow(f[0], c[1]) / std::pow(f[1] + b, c[2]);
    T.filas.push_back({f[0], f[1], f[2], e, 100 * (e / f[2] - 1)});
    pe = std::max(pe, std::fabs(e / f[2] - 1));
  }
  if (pe > .2) r.avisa("aviso", "Algún punto se separa más de 20 % del ajuste.");
  r.paso("Ajuste", "ln i = ln K + m·ln T − n·ln(d + b), por mínimos cuadrados");
  return r;
}
static Resultado idf(const Datos& d, Contexto&) {
  Resultado r;
  std::string o = d.op("origen_lluvia");
  Vec D = d.lista("duraciones"), T;
  std::function<double(double, double)> P;  // lámina en mm para periodo T y duración en minutos
  std::map<double, double> p24;
  if (o == "ecuacion") {
    double K = d.num("K"), m = d.num("m"), n = d.num("n"), b = d.num("b");
    T = d.lista("periodos");
    P = [=](double t, double q) { return K * std::pow(t, m) / std::pow(q + b, n) * q / 60; };
  } else if (o == "dyck_peschke") {
    for (auto& f : d.tabla("p24")) {
      T.push_back(f[0]);
      p24[f[0]] = f[1];
    }
    P = [&](double t, double q) { return p24[t] * std::pow(q / 1440, 0.25); };
    r.avisa("aviso",
            "Dyck y Peschke reparte la lluvia de 24 h con un exponente fijo de 0.25. Compárelo con un pluviógrafo "
            "cercano.");
  } else if (o == "mtc") {
    static const Vec H{1, 2, 3, 4, 5, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 48}, C{.25, .31, .38, .44, .50, .56, .64, .73, .79, .83, .87, .90, .93, .97, 1, 1.32};
    for (auto& f : d.tabla("p24")) {
      T.push_back(f[0]);
      p24[f[0]] = f[1];
    }
    P = [&](double t, double q) { return p24[t] * (q < 60 ? C[0] * std::pow(q / 60, .25) : interpola(q / 60, H, C)); };
    r.avisa("nota", "Los coeficientes del MTC van de 1 a 48 h. Por debajo de 1 h se sigue con Dyck y Peschke desde la lluvia de una hora.", "duraciones");
  } else {
    double a = d.num("a_iila"), K = d.num("k_iila"), n = d.num("n_iila"), b = d.num("b_iila");
    T = d.lista("periodos");
    P = [=](double t, double q) {
      double h = q / 60;
      return a * (1 + K * std::log10(t)) * (h < 3 ? std::pow(h + b, n - 1) * h : std::pow(h, n));
    };
    r.avisa("nota", "Tome a, K y n de los mapas del estudio IILA-SENAMHI-UNI (1983) para su zona.");
  }
  std::vector<Columna> c{{"d", "Duración", "min"}};
  for (double t : T) c.push_back({"T" + cifra(t), "T = " + cifra(t) + " años", "mm/h"});
  auto& I = r.tabla("idf", "Intensidad por duración y periodo", c);
  for (double q : D) {
    if (q > 1440) r.avisa("aviso", "Hay duraciones de más de 24 h.", "duraciones");
    Vec f{q};
    for (double t : T) f.push_back(P(t, q) * 60 / q);
    I.filas.push_back(f);
  }
  Grafico g{"Curvas IDF", "idf", "d", "log", {}};
  for (size_t i = 1; i < c.size(); i++) g.series.push_back({c[i].id, "linea"});
  r.graficos.push_back(g);
  r.da("i_max", "Intensidad mayor de la tabla", "mm/h", [&] {
    double m = 0;
    for (auto& f : I.filas)
      for (size_t i = 1; i < f.size(); i++) m = std::max(m, f[i]);
    return m;
  }());
  return r;
}

// ---------- Tormenta de diseño
static const double SCS[][5] = {// t (h), tipos I, IA, II y III: fracción acumulada de la lluvia de 24 h
                                {0, 0, 0, 0, 0},
                                {2, .035, .050, .022, .020},
                                {4, .076, .116, .048, .043},
                                {6, .125, .206, .080, .072},
                                {7, .156, .268, .098, .089},
                                {8, .194, .425, .120, .115},
                                {8.5, .219, .480, .133, .130},
                                {9, .254, .520, .147, .148},
                                {9.5, .303, .550, .163, .167},
                                {9.75, .362, .564, .172, .178},
                                {10, .515, .577, .181, .189},
                                {10.5, .583, .601, .204, .216},
                                {11, .624, .624, .235, .250},
                                {11.5, .654, .645, .283, .298},
                                {11.75, .669, .655, .357, .339},
                                {12, .682, .664, .663, .500},
                                {12.5, .706, .683, .735, .702},
                                {13, .727, .701, .772, .751},
                                {13.5, .748, .719, .799, .785},
                                {14, .767, .736, .820, .811},
                                {16, .830, .800, .880, .886},
                                {20, .926, .906, .952, .957},
                                {24, 1, 1, 1, 1}};
// Huff (1990), Circular 173, tabla 3: parte de la lluvia (%) cada 5 % del tiempo; mediana de las tormentas en un punto
static const double HUFF[4][21] = {{0, 16, 33, 43, 52, 60, 66, 71, 75, 79, 82, 84, 86, 88, 90, 92, 94, 96, 97, 98, 100},
                                   {0, 3, 8, 12, 16, 22, 29, 39, 51, 62, 70, 76, 81, 85, 88, 91, 93, 95, 97, 98, 100},
                                   {0, 3, 6, 9, 12, 15, 19, 23, 27, 32, 38, 45, 57, 70, 79, 85, 89, 92, 95, 97, 100},
                                   {0, 2, 5, 8, 10, 13, 16, 19, 22, 25, 28, 32, 35, 39, 45, 51, 59, 72, 84, 92, 100}};
Vec hietograma(const std::string& forma, double P, double D, double dt, double n, const Vec& tx, const Vec& ty) {
  const int N = (int)std::lround(D * 60 / dt);
  if (N < 1 || std::fabs(N * dt - D * 60) > 1e-6)
    throw Error("dato", "La duración debe ser múltiplo del intervalo.", "dt");
  Vec b(N);
  if (forma == "bloques") {
    Vec p;
    for (int i = 1; i <= N; i++) p.push_back(P * (std::pow((double)i / N, n) - std::pow((double)(i - 1) / N, n)));
    std::sort(p.rbegin(), p.rend());
    int c = (N - 1) / 2, k = 0;
    b[c] = p[k++];
    for (int s = 1; k < N; s++) {
      if (c + s < N) b[c + s] = p[k++];
      if (k < N && c - s >= 0) b[c - s] = p[k++];
    }
    return b;
  }
  if (forma.rfind("huff", 0) == 0 || forma == "propia") {  // curvas en parte del tiempo y de la lluvia
    Vec x = tx, y = ty;
    if (forma != "propia") {
      x.clear(), y.clear();
      for (int i = 0; i <= 20; i++) x.push_back(i / 20.), y.push_back(HUFF[forma.back() - '1'][i] / 100);
    }
    for (int i = 0; i < N; i++) b[i] = P * (interpola((i + 1.) / N, x, y) - interpola((double)i / N, x, y));
    return b;
  }
  int t = forma == "scs_i" ? 1 : forma == "scs_ia" ? 2 : forma == "scs_ii" ? 3 : 4;
  if (std::fabs(D - 24) > 1e-9) throw Error("dato", "Las tormentas tipo SCS duran 24 horas.", "duracion");
  Vec x, y;
  for (auto& f : SCS) {
    x.push_back(f[0]);
    y.push_back(f[t]);
  }
  for (int i = 0; i < N; i++) b[i] = P * (interpola((i + 1) * dt / 60, x, y) - interpola(i * dt / 60, x, y));
  return b;
}
static Resultado tormenta(const Datos& d, Contexto&) {
  Resultado r;
  double dt = d.num("dt");
  Vec cx, cy;
  if (d.op("forma") == "propia") {
    for (auto& f : d.tabla("curva")) {
      if (std::isnan(f[0]) || std::isnan(f[1])) throw Error("falta_dato", "La curva tiene una celda vacía.", "curva");
      if (!cx.empty() && (f[0] / 100 <= cx.back() || f[1] / 100 < cy.back())) throw Error("dato", "El tiempo y la lluvia acumulada deben crecer fila a fila.", "curva");
      cx.push_back(f[0] / 100), cy.push_back(f[1] / 100);
    }
    if (cx.size() < 2 || cx[0] != 0 || cy[0] != 0 || std::fabs(cx.back() - 1) > 1e-9 || std::fabs(cy.back() - 1) > 1e-9) throw Error("dato", "La curva debe empezar en 0 % y 0 %, y acabar en 100 % y 100 %.", "curva");
  }
  Vec b = hietograma(d.op("forma"), d.num("lluvia"), d.num("duracion"), dt, d.num("exponente", .25), cx, cy);
  auto& T = r.tabla(
      "hietograma", "Hietograma",
      {{"t", "Tiempo", "h"}, {"p", "Lluvia", "mm"}, {"i", "Intensidad", "mm/h"}, {"ac", "Lluvia acumulada", "mm"}});
  double a = 0, mx = 0;
  int k = 0;
  for (size_t i = 0; i < b.size(); i++) {
    a += b[i];
    if (b[i] > mx) {
      mx = b[i];
      k = i;
    }
    T.filas.push_back({(i + 1) * dt / 60, b[i], b[i] * 60 / dt, a});
  }
  r.da("total", "Lluvia total", "mm", a);
  r.da("mayor", "Bloque mayor", "mm", mx);
  r.da("intensidad", "Intensidad máxima", "mm/h", mx * 60 / dt);
  r.da("hora", "Fin del bloque mayor", "h", (k + 1) * dt / 60);
  r.graficos.push_back({"Hietograma", "hietograma", "t", "lineal", {{"p", "barras"}}});
  if (d.op("forma") != "bloques")
    r.avisa("aviso",
            "Los tipos I, IA, II y III se dedujeron para zonas de Estados Unidos. En el Perú hay que justificar cuál "
            "se usa.",
            "forma");
  return r;
}

// ---------- Balance de humedad y sequías
static Resultado balance_suelo(const Datos& d, Contexto&) {
  Resultado r;
  double R = d.num("capacidad"), s = d.num("inicial");
  if (s > R) throw Error("dato", "La reserva inicial no puede pasar de la capacidad.", "inicial");
  bool lin = d.op("agotamiento") == "lineal";
  double E = 0, X = 0, D = 0, s0 = s, SP = 0;
  auto& T = r.tabla("balance", "Balance por mes",
                    {{"i", "Mes", ""},
                     {"p", "Lluvia", "mm"},
                     {"etp", "ETP", "mm"},
                     {"etr", "ETR", "mm"},
                     {"reserva", "Reserva", "mm"},
                     {"exceso", "Exceso", "mm"},
                     {"deficit", "Déficit", "mm"}});
  int i = 0;
  for (auto& f : d.tabla("meses")) {
    if (std::isnan(f[0]) || std::isnan(f[1])) throw Error("falta_dato", "El balance no admite meses vacíos.", "meses");
    double w = f[0] - f[1], n, x = 0, e;
    if (w >= 0) {
      n = std::min(R, s + w);
      x = s + w - n;
      e = f[1];
    } else {
      n = lin ? std::max(0.0, s + w) : s * std::exp(w / R);
      e = std::min(f[1], f[0] + s - n);
    }
    s = n;
    E += e;
    X += x;
    D += f[1] - e;
    SP += f[0];
    T.filas.push_back({(double)++i, f[0], f[1], e, n, x, f[1] - e});
  }
  r.da("etr", "Evapotranspiración real", "mm", E);
  r.da("exceso", "Exceso", "mm", X);
  r.da("deficit", "Déficit", "mm", D);
  r.da("reserva", "Reserva final", "mm", s);
  r.da("cierre", "Error de cierre", "mm", SP - E - X - (s - s0));
  r.graficos.push_back({"Balance de humedad del suelo",
                        "balance",
                        "i",
                        "lineal",
                        {{"p", "barras"}, {"etp", "linea"}, {"etr", "linea"}, {"reserva", "linea"}}});
  return r;
}
static Resultado sequia(const Datos& d, Contexto&) {
  Resultado r;
  Vec x = d.lista("serie"), pet;
  int m0 = d.ent("mes_inicial") - 1, k = d.ent("escala"), n = x.size();
  std::string ix = d.op("indice"), dis = d.op("distribucion");
  double um = -d.num("umbral");
  const std::string nom = ix == "spi" ? "SPI" : ix == "spei" ? "SPEI" : ix == "sri" ? "SRI" : ix == "ssi" ? "SSI" : ix == "sdi" ? "SDI" : "RDI";
  if (n < 120) throw Error("pocos_datos", "Hacen falta al menos 10 años de meses seguidos.", "serie");
  if (n < 360) r.avisa("aviso", "La serie tiene " + cifra(n / 12.0, 3) + " años. Se recomiendan 30.", "serie");
  if (d.tiene("etp")) pet = d.lista("etp");
  if (ix == "rdi" && pet.empty()) throw Error("dato", "El RDI necesita también la ETP de cada mes.", "etp");
  if (!pet.empty()) {
    if ((int)pet.size() != n) throw Error("dato", "La lluvia y la ETP deben tener los mismos meses.", "etp");
    if (ix == "spei")
      for (int i = 0; i < n; i++) x[i] -= pet[i];
    else if (ix != "rdi")
      r.avisa("nota", "La ETP no se usa en este índice.", "etp");
  }
  if (dis == "propia") dis = ix == "spei" ? "logistica" : ix == "sdi" || ix == "rdi" ? "lognormal" : ix == "ssi" ? "empirica" : "gamma";
  Vec a(n, NaN), z(n, NaN);
  for (int i = k - 1; i < n; i++) {
    double s = 0, e = 0;
    for (int j = 0; j < k; j++) {
      s += x[i - j];
      if (ix == "rdi") e += pet[i - j];
    }
    a[i] = ix == "rdi" ? s / e : s;
  }
  bool lim = false;
  for (int m = 0; m < 12; m++) {
    Vec w;
    std::vector<int> I;
    for (int i = 0; i < n; i++)
      if ((m0 + i) % 12 == m && !std::isnan(a[i])) {
        w.push_back(a[i]);
        I.push_back(i);
      }
    if (w.size() < 8) throw Error("pocos_datos", "Hay un mes del año con menos de 8 datos.", "serie");
    std::function<double(double)> F;
    if (ix != "spei")
      for (double v : w)
        if (v < 0) throw Error("dato", "La serie no puede tener valores negativos.", "serie");
    if (dis == "empirica") {  // Gringorten
      Vec o = w;
      std::sort(o.begin(), o.end());
      F = [o](double v) {
        double i1 = std::lower_bound(o.begin(), o.end(), v) - o.begin() + 1, i2 = std::upper_bound(o.begin(), o.end(), v) - o.begin();
        return ((i1 + i2) / 2 - .44) / (o.size() + .12);
      };
    } else if (dis == "logistica" || dis == "gev") {
      Vec l = momentos_L(w), g = dis == "gev" ? gev_de_L(l[0], l[1], l[2] / l[1]) : glo_L(l[0], l[1], l[2] / l[1]);
      const Distribucion& D = distribucion(dis);
      F = [g, &D](double v) { return D.cdf(v, g); };
    } else {
      Vec p;
      for (double v : w)
        if (v > 0) p.push_back(v);
      if (ix == "spei" && p.size() < w.size()) throw Error("dato", "Esta distribución no admite valores negativos: use la log-logística o la GEV.", "distribucion");
      double q = 1 - (double)p.size() / w.size();
      if (p.size() < 5)
        throw Error("pocos_datos", "Un mes del año casi siempre vale cero: use una escala mayor.", "escala");
      if (dis == "gamma") {
        Vec g = distribucion("gamma").ajusta("verosimilitud", p);
        F = [=](double v) { return q + (1 - q) * gamma_cdf(v, g[0], g[1]); };
      } else {
        Vec y;
        for (double v : p) y.push_back(std::log(v));
        double mu = media(y), sd = desviacion(y);
        F = [=](double v) { return q + (1 - q) * (v > 0 ? normal_cdf((std::log(v) - mu) / sd) : 0); };
      }
    }
    for (size_t j = 0; j < w.size(); j++) {
      double f = F(w[j]);
      double q = f <= 0 ? -9 : f >= 1 ? 9 : normal_q(f);
      lim |= std::fabs(q) > 3.09;
      z[I[j]] = std::clamp(q, -3.09, 3.09);
    }
  }
  auto& S = r.tabla("indice", "Índice por mes",
                    {{"i", "Mes", ""}, {"acum", ix == "rdi" ? "Lluvia entre ETP" : "Acumulado", ""}, {"z", nom, ""}});
  for (int i = 0; i < n; i++) S.filas.push_back({(double)i + 1, a[i], z[i]});
  auto& E = r.tabla("eventos", "Sequías",
                    {{"inicio", "Mes de inicio", ""},
                     {"duracion", "Duración", "meses"},
                     {"severidad", "Severidad", ""},
                     {"intensidad", "Intensidad media", ""},
                     {"minimo", "Mínimo", ""}});
  double mD = 0, mS = 0, secos = 0, val = 0;
  for (int i = 0; i < n;) {
    if (!std::isnan(z[i])) {
      val++;
      secos += z[i] <= um;
    }
    if (!std::isnan(z[i]) && z[i] < 0) {
      int j = i;
      double s = 0, mn = 0;
      while (j < n && !std::isnan(z[j]) && z[j] < 0) {
        if (j > i) {
          val++;
          secos += z[j] <= um;
        }
        s -= z[j];
        mn = std::min(mn, z[j]);
        j++;
      }
      if (mn <= um) {
        E.filas.push_back({(double)i + 1, (double)(j - i), s, s / (j - i), mn});
        mD = std::max(mD, (double)(j - i));
        mS = std::max(mS, s);
      }
      i = j;
    } else
      i++;
  }
  r.da("eventos", "Sequías", "", E.filas.size());
  r.da("duracion_max", "Duración mayor", "meses", mD);
  r.da("severidad_max", "Severidad mayor", "", mS);
  r.da("ultimo", "Índice del último mes", "", z[n - 1]);
  r.da("meses_secos", "Meses bajo el umbral", "%", 100 * secos / val);
  if (lim)
    r.avisa("nota", "Los valores de más de 3.09 en cualquier sentido se dejaron en 3.09: la serie no da para más.");
  r.graficos.push_back({nom + (k > 1 ? " de " + std::to_string(k) + " meses" : " mensual"), "indice", "i", "lineal", {{"z", "barras"}}});
  return r;
}

// ---------- Series diarias
static Resultado maximos(const Datos& d, Contexto&) {
  Resultado r;
  int f = d.ent("inicio"), m0 = d.ent("mes_inicio");
  if (!fecha_valida(f)) throw Error("dato", "La fecha de inicio debe ser AAAAMMDD, por ejemplo 19810101.", "inicio");
  Vec x = d.lista("serie");
  long z = dia_corrido(f / 10000, f / 100 % 100, f % 100);
  double mn = d.num("minimo");
  struct A {
    double mx = -INF;
    int dia = 0, n = 0;
  };
  std::map<int, A> a;
  auto anio = [&](const Fecha& q) { return q.m >= m0 ? q.a : q.a - 1; };
  // Meses que cuentan para decidir si un año está completo: todos, o solo los que pasan de la media
  std::array<bool, 13> vale;
  vale.fill(true);
  if (d.op("epoca") == "humeda") {
    std::array<double, 13> s{}, n{};
    for (size_t i = 0; i < x.size(); i++)
      if (const int m = fecha(z + (long)i).m; !std::isnan(x[i])) s[m] += x[i], n[m]++;
    double me = 0;
    int k = 0;
    for (int m = 1; m <= 12; m++)
      if (n[m] > 0) me += s[m] / n[m], k++;
    std::string t;
    for (int m = 1; m <= 12; m++)
      if (vale[m] = n[m] > 0 && s[m] / n[m] > me / k; vale[m]) t += (t.empty() ? "" : ", ") + std::string(MES3[m - 1]);
    if (t.empty()) vale.fill(true);  // todos iguales
    else r.paso("Meses que cuentan", "media del mes > media del año", t);
  }
  for (size_t i = 0; i < x.size(); i++) {
    Fecha q = fecha(z + (long)i);
    A& b = a[anio(q)];
    if (std::isnan(x[i])) continue;
    b.n += vale[q.m];
    if (x[i] > b.mx) {
      b.mx = x[i];
      b.dia = q.a * 10000 + q.m * 100 + q.d;
    }
  }
  auto& T = r.tabla("anual", "Máximo de cada año",
                    {{"anio", "Año hidrológico", ""},
                     {"valor", "Máximo", ""},
                     {"dia", "Fecha", "AAAAMMDD"},
                     {"dias", "Días con dato", "%"}});
  auto& N = r.tabla(
      "descartados", "Años que no se usan",
      {{"anio", "Año hidrológico", ""}, {"valor", "Máximo de los días con dato", ""}, {"dias", "Días con dato", "%"}});
  double S = 0, M = 0;
  for (auto& [y, b] : a) {
    int largo = 0;
    for (int k = 0; k < 12; k++) {
      const int m = (m0 - 1 + k) % 12 + 1;
      if (vale[m]) largo += dias_mes(m >= m0 ? y : y + 1, m);
    }
    double p = 100.0 * b.n / largo;
    if (p >= mn) {
      T.filas.push_back({(double)y, b.mx, (double)b.dia, p});
      S += b.mx;
      M = std::max(M, b.mx);
    } else
      N.filas.push_back({(double)y, b.n ? b.mx : NaN, p});
  }
  if (T.filas.empty())
    throw Error("pocos_datos", "Ningún año llega al porcentaje de días con dato que pide.", "minimo");
  r.da("anios", "Años usados", "", T.filas.size());
  r.da("descartados", "Años descartados", "", N.filas.size());
  r.da("media", "Media de los máximos", "", S / T.filas.size());
  r.da("mayor", "Mayor", "", M);
  if (!N.filas.empty())
    r.avisa("nota",
            std::to_string(N.filas.size()) + " años tienen menos de " + cifra(mn) +
                " % de los días. No entran: su máximo puede ser falso.",
            "minimo");
  r.avisa("aviso",
          "Si la lluvia se lee a hora fija, el máximo de un día es menor que el de 24 horas seguidas. Suele corregirse "
          "con 1.13; diga si lo aplica.");
  r.graficos.push_back({"Máximos anuales", "anual", "anio", "lineal", {{"valor", "barras"}}});
  return r;
}
static Resultado mensual(const Datos& d, Contexto&) {
  Resultado r;
  int f = d.ent("inicio");
  if (!fecha_valida(f)) throw Error("dato", "La fecha de inicio debe ser AAAAMMDD, por ejemplo 19810101.", "inicio");
  Vec x = d.lista("serie");
  long z = dia_corrido(f / 10000, f / 100 % 100, f % 100);
  double mn = d.num("minimo");
  bool su = d.op("operacion") == "suma";
  struct A {
    double s = 0;
    int n = 0;
  };
  std::map<int, A> a;
  for (size_t i = 0; i < x.size(); i++) {
    Fecha q = fecha(z + (long)i);
    A& b = a[q.a * 12 + q.m - 1];
    if (!std::isnan(x[i])) {
      b.s += x[i];
      b.n++;
    }
  }
  auto& T = r.tabla("mensual", "Serie mensual",
                    {{"i", "Mes", ""}, {"anio", "Año", ""}, {"mes", "Mes del año", ""}, {"valor", "Valor", ""}});
  std::vector<Vec> C(12);
  std::map<int, Vec> Y;
  int fal = 0;
  for (auto& [k, b] : a) {
    int y = k / 12, m = k % 12 + 1, D = dias_mes(y, m);
    double v = 100.0 * b.n / D >= mn && b.n ? (su ? b.s * D / b.n : b.s / b.n) : NaN;
    if (T.filas.empty() && std::isnan(v)) continue;
    fal += std::isnan(v);
    T.filas.push_back({(double)T.filas.size() + 1, (double)y, (double)m, v});
    if (!std::isnan(v)) {
      C[m - 1].push_back(v);
      Y[y].push_back(v);
    }
  }
  while (!T.filas.empty() && std::isnan(T.filas.back()[3])) {
    T.filas.pop_back();
    fal--;
  }
  if (T.filas.empty())
    throw Error("pocos_datos", "Ningún mes llega al porcentaje de días con dato que pide.", "minimo");
  double S = 0;
  int n = 0;
  for (auto& [y, v] : Y)
    if (v.size() == 12) {
      S += suma(v) / (su ? 1 : 12);
      n++;
    }
  auto& M = r.tabla("regimen", "Media de cada mes", {{"mes", "Mes", ""}, {"valor", "Media", ""}});
  for (int m = 0; m < 12; m++) M.filas.push_back({m + 1.0, C[m].empty() ? NaN : media(C[m])});
  r.da("anual", su ? "Media de los totales anuales" : "Media anual", "", n ? S / n : NaN);
  r.da("anios", "Años completos", "", n);
  r.da("mes_inicial", "Mes del primer dato", "", T.filas[0][2]);
  r.da("faltan", "Meses sin valor", "", fal);
  if (fal)
    r.avisa("aviso",
            std::to_string(fal) +
                " meses quedan vacíos por falta de días. Los índices de sequía necesitan una serie sin huecos.");
  if (su)
    r.avisa("nota", "A los meses con algún día vacío se les completa el total en proporción a los días con dato.");
  r.graficos.push_back({"Régimen mensual", "regimen", "mes", "lineal", {{"valor", "barras"}}});
  return r;
}

void inscribe_meteorology(Registro& R) {
  const std::string M = "Meteorología";
  Vec di;
  {
    Azar g(3);
    for (int i = 0; i < 4018; i++) {
      double h = std::max(0.0, std::cos(2 * PI * (i - 45) / 365.25));
      di.push_back(g.u() < .06 + .6 * h ? std::round(-10 * (1.2 + 6 * h) * std::log(g.u())) / 10 : 0);
    }
  }
  R.inscribe({"met.maximos",
              "Máximos anuales desde una serie diaria",
              M,
              "Series diarias",
              "Toma el mayor valor de cada año hidrológico y descarta los años incompletos.",
              "xₐ = máx(x) en cada año hidrológico",
              {entero("inicio", "Fecha del primer dato", "AAAAMMDD", 20140101, 15000101, 23001231),
               lista("serie", "Serie diaria", "", di),
               entero("mes_inicio", "Mes en que empieza el año hidrológico", "", 9, 1, 12).usual(),
               numero("minimo", "Días con dato que pide cada año", "%", 90, 1, 100).usual(),
               opcion("epoca", "Esos días se cuentan en", {{"anio", "Todo el año"}, {"humeda", "Los meses altos: los que pasan de la media"}}).usual()},
              {"Un valor por día, sin saltos en el calendario."},
              {"La lectura a hora fija da máximos menores que los de 24 horas seguidas.",
               "El año se nombra por el año en que empieza."},
              {CHOW,
               {"Hershfield, D. M. (1961). Rainfall frequency atlas of the United States. U. S. Weather Bureau "
                "Technical Paper 40.",
                ""}}},
             maximos);
  R.inscribe(
      {"met.mensual",
       "Serie mensual desde una diaria",
       M,
       "Series diarias",
       "Suma o promedia los días de cada mes y da el régimen medio.",
       "Pₘ = Σ Pₔ;  Qₘ = Σ Qₔ/n",
       {entero("inicio", "Fecha del primer dato", "AAAAMMDD", 20140101, 15000101, 23001231),
        lista("serie", "Serie diaria", "", di),
        opcion("operacion", "Operación", {{"suma", "Suma (lluvia)"}, {"media", "Media (caudal, temperatura)"}}),
        numero("minimo", "Días con dato que pide cada mes", "%", 90, 1, 100).usual()},
       {"Un valor por día, sin saltos en el calendario."},
       {"Los meses que no llegan al mínimo quedan vacíos."},
       {CHOW, {"OMM (2017). Directrices de la OMM sobre el cálculo de las normales climáticas. OMM-N.º 1203.", ""}}},
      mensual);
  R.inscribe(
      {"met.eto_diaria",
       "ETo de Penman-Monteith FAO-56",
       M,
       "Evapotranspiración",
       "Evapotranspiración del cultivo de referencia para un día.",
       "ETo = [0.408Δ(Rn − G) + γ·900/(T + 273)·u₂(es − ea)] / [Δ + γ(1 + 0.34u₂)]",
       {numero("lat", "Latitud (sur negativa)", "°", 50.8, -66, 66), entero("J", "Día del año", "", 187, 1, 366),
        numero("z", "Altitud", "m", 100, -430, 6500), numero("tmax", "Temperatura máxima", "°C", 21.5, -40, 55),
        numero("tmin", "Temperatura mínima", "°C", 12.3, -50, 45),
        opcion("humedad", "Humedad",
               {{"max_min", "Humedad relativa máxima y mínima"},
                {"media", "Humedad relativa media"},
                {"rocio", "Punto de rocío"},
                {"tmin", "Sin dato: rocío igual a la mínima"}}),
        numero("hr_max", "Humedad relativa máxima", "%", 84, 1, 100).si("humedad=max_min"),
        numero("hr_min", "Humedad relativa mínima", "%", 63, 1, 100).si("humedad=max_min"),
        numero("hr_media", "Humedad relativa media", "%", 70, 1, 100).si("humedad=media"),
        numero("t_rocio", "Punto de rocío", "°C", 11, -50, 40).si("humedad=rocio"),
        numero("viento", "Velocidad del viento", "m/s", 2.7777777778, 0, 40),
        numero("z_viento", "Altura del anemómetro", "m", 10, 0.5, 100),
        opcion(
            "radiacion", "Radiación solar",
            {{"horas_sol", "Horas de sol"}, {"medida", "Radiación medida"}, {"temperatura", "Desde la temperatura"}}),
        numero("horas_sol", "Horas de sol", "h", 9.25, 0, 24).si("radiacion=horas_sol"),
        numero("rs", "Radiación solar", "MJ/m²/día", 22, 0, 45).si("radiacion=medida"),
        numero("krs", "Coeficiente kRs (0.16 interior, 0.19 costa)", "", 0.16, 0.1, 0.25).si("radiacion=temperatura")},
       {"Pasto de 0.12 m, bien regado y extenso.", "Flujo de calor del suelo cero en paso diario."},
       {"Con humedad o radiación estimadas el error crece; se avisa.",
        "En altura (más de 3000 m) compruebe la radiación con un dato medido."},
       {FAO}},
      eto_diaria);
  R.inscribe(
      {"met.eto_mensual",
       "ETo mensual: cinco métodos sobre los mismos datos",
       M,
       "Evapotranspiración",
       "Compara Penman-Monteith, Hargreaves-Samani, Priestley-Taylor, Turc y Thornthwaite mes a mes.",
       "Hargreaves: 0.0023(T + 17.8)√(Tmáx − Tmín)·0.408Ra;  Priestley-Taylor: 1.26·Δ/(Δ + γ)·Rn/λ;  Turc: 0.013·T/(T "
       "+ 15)·(23.88Rs + 50);  Thornthwaite: 16(10T/I)ᵃ",
       {numero("lat", "Latitud (sur negativa)", "°", -11.4, -66, 66), numero("z", "Altitud", "m", 3200, -430, 6500),
        tabla("clima", "Clima medio de enero a diciembre",
              {{"tmax", "T. máxima", "°C"},
               {"tmin", "T. mínima", "°C"},
               {"hr", "Humedad relativa", "%"},
               {"u2", "Viento a 2 m", "m/s"},
               {"n", "Horas de sol", "h"}},
              {{16.1, 5.2, 78, 1.8, 4.6},
               {15.8, 5.4, 80, 1.7, 4.2},
               {15.9, 5.3, 80, 1.6, 4.5},
               {16.8, 4.6, 73, 1.7, 6.1},
               {17.6, 3.1, 62, 1.8, 7.9},
               {17.5, 1.9, 55, 2.0, 8.4},
               {17.4, 1.5, 51, 2.1, 8.6},
               {17.9, 2.3, 52, 2.2, 8.2},
               {18.0, 3.5, 58, 2.2, 7.0},
               {18.1, 4.3, 62, 2.1, 6.6},
               {18.0, 4.5, 63, 2.0, 6.5},
               {16.8, 5.0, 73, 1.9, 5.2}})},
       {"Los valores son medias del mes."},
       {"Los métodos de temperatura fallan donde el viento o la humedad mandan.",
        "Thornthwaite se aparta en zonas áridas y de altura."},
       {FAO,
        {"Hargreaves, G. H. y Samani, Z. A. (1985). Reference crop evapotranspiration from temperature. Appl. Eng. "
         "Agric., 1, 96-99.",
         "10.13031/2013.26773"},
        {"Priestley, C. H. B. y Taylor, R. J. (1972). On the assessment of surface heat flux and evaporation using "
         "large-scale parameters. Mon. Weather Rev., 100, 81-92.",
         ""},
        {"Turc, L. (1961). Évaluation des besoins en eau d'irrigation, évapotranspiration potentielle. Ann. Agron., "
         "12, 13-49.",
         ""},
        {"Thornthwaite, C. W. (1948). An approach toward a rational classification of climate. Geogr. Rev., 38, 55-94.",
         ""}}},
      eto_mensual);
  R.inscribe(
      {"met.faltantes",
       "Relleno de un dato faltante",
       M,
       "Lluvia",
       "Estima la lluvia que falta en una estación con las vecinas.",
       "Razón normal: Px = (1/n)Σ(Nx/Nᵢ)Pᵢ;  distancia inversa: Px = Σ(Pᵢ/dᵢᵏ)/Σ(1/dᵢᵏ)",
       {opcion("metodo", "Método", {{"razon_normal", "Razón normal"}, {"distancia_inversa", "Distancia inversa"}}),
        numero("normal", "Lluvia normal de la estación", "mm", 950, 0.1, 15000).si("metodo=razon_normal"),
        numero("exponente", "Exponente k", "", 2, 0.5, 6).usual().si("metodo=distancia_inversa"),
        tabla("vecinas", "Vecinas", {{"p", "Lluvia", "mm"}, {"n", "Lluvia normal (mm) o distancia (km)", ""}},
              {{80, 800}, {144, 1200}, {95, 1010}})},
       {"Las vecinas tienen el mismo régimen de lluvia."},
       {"No invente más de 10 a 15 % de la serie.", "La distancia inversa ignora la altitud."},
       {CHOW,
        {"Paulhus, J. L. H. y Kohler, M. A. (1952). Interpolation of missing precipitation records. Mon. Weather Rev., "
         "80, 129-133.",
         ""}}},
      faltantes);
  R.inscribe(
      {"met.doble_masa",
       "Doble masa",
       M,
       "Lluvia",
       "Compara la lluvia acumulada de una estación con la de un grupo patrón para descubrir un cambio de registro.",
       "Factor = m₂/m₁",
       {tabla("anual", "Lluvia anual",
              {{"anio", "Año", ""}, {"est", "Estación", "mm"}, {"pat", "Media del grupo patrón", "mm"}},
              {{2000, 610, 720},
               {2001, 655, 760},
               {2002, 590, 700},
               {2003, 640, 745},
               {2004, 575, 680},
               {2005, 602, 712},
               {2006, 760, 731},
               {2007, 742, 709},
               {2008, 805, 772},
               {2009, 770, 740},
               {2010, 731, 698},
               {2011, 798, 765}}),
        numero("quiebre", "Último año antes del quiebre", "", 2005, 1500, 2300)},
       {"El grupo patrón es homogéneo."},
       {"Corrija solo si la historia de la estación lo explica."},
       {CHOW,
        {"Searcy, J. K. y Hardison, C. H. (1960). Double-mass curves. U. S. Geological Survey Water-Supply Paper "
         "1541-B.",
         ""}}},
      doble_masa);
  R.inscribe(
      {"met.lluvia_media",
       "Lluvia media de la cuenca",
       M,
       "Lluvia",
       "Media aritmética, por áreas de influencia o por isoyetas.",
       "P̄ = Σ PᵢAᵢ / ΣAᵢ",
       {opcion("metodo", "Método",
               {{"aritmetica", "Aritmética"}, {"areas", "Áreas de influencia (Thiessen)"}, {"isoyetas", "Isoyetas"}},
               "areas"),
        lista("lluvias", "Lluvias", "mm", {82, 101, 117}, 0, 20000).si("metodo=aritmetica"),
        tabla("areas", "Lluvia y área", {{"p", "Lluvia", "mm"}, {"a", "Área", "km²"}}, {{82, 34}, {101, 51}, {117, 22}})
            .si("metodo=areas"),
        tabla("isoyetas", "Franjas entre isoyetas",
              {{"p1", "Isoyeta menor", "mm"}, {"p2", "Isoyeta mayor", "mm"}, {"a", "Área", "km²"}},
              {{80, 100, 50}, {100, 120, 37}, {120, 150, 9}})
            .si("metodo=isoyetas")},
       {"Cada estación representa su área."},
       {"Thiessen no considera la altitud: en la sierra compárelo con isoyetas."},
       {CHOW}},
      lluvia_media);
  R.inscribe(
      {"met.thiessen",
       "Polígonos de Thiessen",
       M,
       "Lluvia",
       "Reparte la cuenca entre las estaciones más cercanas y calcula la lluvia media.",
       "P̄ = Σ PᵢAᵢ / ΣAᵢ, con Aᵢ = zona más cercana a la estación i",
       {tabla("contorno", "Contorno de la cuenca (UTM)", {{"x", "Este", "m"}, {"y", "Norte", "m"}},
              {{0, 0}, {11000, 0}, {11000, 6000}, {5000, 10000}, {0, 8000}}),
        tabla("estaciones", "Estaciones", {{"x", "Este", "m"}, {"y", "Norte", "m"}, {"p", "Lluvia", "mm"}},
              {{2000, 2000, 82}, {8500, 3000, 101}, {4500, 7500, 117}})},
       {"Coordenadas planas en metros."},
       {"No considera la altitud."},
       {{"Thiessen, A. H. (1911). Precipitation averages for large areas. Mon. Weather Rev., 39, 1082-1084.", ""},
        CHOW}},
      thiessen);
  R.inscribe(
      {"met.idf_ajuste",
       "Ajuste de una ecuación IDF",
       M,
       "Intensidad",
       "Ajusta la ecuación de intensidad, duración y frecuencia a datos de pluviógrafo.",
       "i = K·Tᵐ/(d + b)ⁿ",
       {tabla("datos", "Datos", {{"T", "Periodo", "años"}, {"d", "Duración", "min"}, {"i", "Intensidad", "mm/h"}},
              {{2, 10, 62},
               {2, 30, 36},
               {2, 60, 23},
               {2, 120, 14},
               {10, 10, 88},
               {10, 30, 51},
               {10, 60, 33},
               {10, 120, 20},
               {50, 10, 121},
               {50, 30, 70},
               {50, 60, 45},
               {50, 120, 27.5}}),
        opcion("ecuacion", "Ecuación", {{"sherman", "Con b ajustado"}, {"potencial", "Con b = 0"}})},
       {"El mismo exponente m vale para todas las duraciones."},
       {"No use la ecuación fuera de las duraciones y periodos del ajuste."},
       {CHOW}},
      idf_ajuste);
  R.inscribe({"met.idf",
              "Tabla IDF",
              M,
              "Intensidad",
              "Da la intensidad por duración y periodo desde una ecuación, desde la lluvia de 24 h o desde los "
              "parámetros IILA-SENAMHI-UNI.",
              "i = K·Tᵐ/(d + b)ⁿ;  P(d) = P₂₄(d/1440)^0.25;  i = a(1 + K·log T)(t + b)ⁿ⁻¹",
              {opcion("origen_lluvia", "De dónde sale",
                      {{"dyck_peschke", "Lluvia de 24 h (Dyck y Peschke)"},
                       {"mtc", "Lluvia de 24 h (coeficientes del MTC)"},
                       {"ecuacion", "Ecuación IDF"},
                       {"iila", "IILA-SENAMHI-UNI"}}),
               tabla("p24", "Lluvia máxima de 24 h", {{"T", "Periodo", "años"}, {"p", "Lluvia", "mm"}},
                     {{2, 16.9}, {10, 22.7}, {50, 27.8}, {100, 29.9}})
                   .si("origen_lluvia=dyck_peschke|mtc"),
               numero("K", "K", "", 230, 1e-6, 1e7).exige_origen().si("origen_lluvia=ecuacion"),
               numero("m", "m", "", 0.2, 0, 2).si("origen_lluvia=ecuacion"),
               numero("b", "b", "min", 5, 0, 200).si("origen_lluvia=ecuacion"),
               numero("n", "n", "", 0.65, 0.01, 2).si("origen_lluvia=ecuacion"),
               numero("a_iila", "a", "", 12, 0.01, 200).exige_origen().si("origen_lluvia=iila"),
               numero("k_iila", "K", "", 0.553, 0.001, 3).exige_origen().si("origen_lluvia=iila"),
               numero("n_iila", "n", "", 0.254, 0.01, 1).exige_origen().si("origen_lluvia=iila"),
               numero("b_iila", "b (0.5 costa, 0.4 sierra, 0.3 selva)", "h", 0.4, 0, 1).si("origen_lluvia=iila"),
               lista("periodos", "Periodos de retorno", "años", {2, 10, 50, 100}, 1.01, 10000)
                   .usual()
                   .si("origen_lluvia=ecuacion|iila"),
               lista("duraciones", "Duraciones", "min", {10, 20, 30, 60, 120, 180, 360, 720, 1440}, 1, 4320).usual()},
              {"La lluvia de 24 h es la máxima en 24 horas seguidas, no la de un día de lectura."},
              {"Dyck y Peschke usa un exponente fijo.", "Los parámetros IILA son de 1983."},
              {CHOW,
               {"IILA-SENAMHI-UNI (1983). Estudio de la hidrología del Perú. Lima.", ""},
               {"Dyck, S. y Peschke, G. (1978). Grundlagen der Hydrologie. VEB Verlag für Bauwesen, Berlín.", ""}}},
             idf);
  R.inscribe({"met.tormenta",
              "Tormenta de diseño (hietograma)",
              M,
              "Intensidad",
              "Reparte la lluvia de diseño en el tiempo: bloques alternos, curvas SCS, curvas de Huff o una curva propia.",
              "Bloques: ΔP = P(t) − P(t − Δt), con P(t) = P(t/D)ⁿ",
              {numero("lluvia", "Lluvia total", "mm", 29.916, 0.1, 2000),
               opcion("forma", "Reparto",
                      {{"bloques", "Bloques alternos"},
                       {"scs_i", "SCS tipo I"},
                       {"scs_ia", "SCS tipo IA"},
                       {"scs_ii", "SCS tipo II"},
                       {"scs_iii", "SCS tipo III"},
                       {"huff_1", "Huff, primer cuarto"},
                       {"huff_2", "Huff, segundo cuarto"},
                       {"huff_3", "Huff, tercer cuarto"},
                       {"huff_4", "Huff, último cuarto"},
                       {"propia", "Mi curva"}}),
               tabla("curva", "Curva propia", {{"t", "Parte del tiempo", "%"}, {"p", "Parte de la lluvia", "%"}}, {{0, 0}, {20, 12}, {40, 46}, {60, 78}, {80, 93}, {100, 100}}).si("forma=propia"),
               numero("exponente", "Exponente n de la curva lámina-duración", "", 0.25, 0.05, 0.95)
                   .usual()
                   .si("forma=bloques"),
               numero("duracion", "Duración", "h", 24, 0.25, 72).usual(),
               numero("dt", "Intervalo", "min", 30, 1, 360).usual()},
              {"La lluvia cae igual en toda la cuenca."},
              {"Los tipos SCS se dedujeron para Estados Unidos y solo valen con 24 h. Los de Huff son de Illinois."},
              {CHOW, {"NRCS (1986). Urban hydrology for small watersheds. Technical Release 55. USDA.", ""}, {"Huff, F. A. (1990). Time Distributions of Heavy Rainstorms in Illinois. Illinois State Water Survey, Circular 173.", ""}}},
             tormenta);
  R.inscribe({"met.balance_suelo",
              "Balance de humedad del suelo",
              M,
              "Balance",
              "Balance mensual de Thornthwaite y Mather: evapotranspiración real, exceso y déficit.",
              "Con P < ETP: Sₜ = Sₜ₋₁·exp[(P − ETP)/R]",
              {tabla("meses", "Lluvia y ETP por mes", {{"p", "Lluvia", "mm"}, {"etp", "ETP", "mm"}},
                     {{120, 90},
                      {135, 82},
                      {128, 85},
                      {45, 78},
                      {12, 74},
                      {3, 68},
                      {2, 72},
                      {8, 80},
                      {25, 88},
                      {48, 95},
                      {60, 97},
                      {95, 94}}),
               numero("capacidad", "Capacidad del suelo", "mm", 100, 5, 600).exige_origen(),
               numero("inicial", "Reserva inicial", "mm", 60, 0, 600),
               opcion("agotamiento", "Cómo se seca el suelo",
                      {{"exponencial", "Exponencial (Thornthwaite y Mather)"}, {"lineal", "Lineal"}})},
              {"El suelo es una sola capa."},
              {"Paso mensual: no ve las lluvias intensas de un día."},
              {{"Thornthwaite, C. W. y Mather, J. R. (1957). Instructions and tables for computing potential "
                "evapotranspiration and the water balance. Publ. Climatol., 10, 185-311.",
                ""}}},
             balance_suelo);
  Vec sm;
  for (int i = 0; i < 240; i++) {
    double b = 55 * (1 + std::cos(2 * PI * ((i % 12) - 1) / 12));
    sm.push_back(std::round(10 * (b + 4) * (1 + 0.45 * std::sin(i * 0.37) * std::cos(i * 0.11 + 1))) / 10);
  }
  R.inscribe(
      {"met.sequia",
       "Índice de sequía: SPI, SPEI, RDI, SRI, SDI y SSI",
       M,
       "Sequías",
       "Convierte una serie mensual en un índice comparable entre meses y lugares, y separa las sequías: de lluvia (SPI, SPEI, RDI), de caudal (SRI, SDI) o de humedad del suelo (SSI).",
       "índice = Φ⁻¹[q + (1 − q)·F(x)], con F ajustada a cada mes del año",
       {lista("serie", "Serie mensual: lluvia, caudal o humedad", "mm", sm),
        [] { auto e = lista("etp", "ETP de los mismos meses", "mm", {}); e.ejemplo = nullptr; e.puede_faltar(); e.nota("Obligatoria para el RDI. En el SPEI se resta de la lluvia; si la serie ya es lluvia menos ETP, déjela vacía."); return e; }(),
        entero("mes_inicial", "Mes del primer dato", "", 1, 1, 12),
        opcion("indice", "Índice", {{"spi", "SPI (lluvia)"}, {"spei", "SPEI (lluvia menos ETP)"}, {"rdi", "RDI (lluvia entre ETP)"}, {"sri", "SRI (escorrentía o caudal)"}, {"sdi", "SDI (volumen del río)"}, {"ssi", "SSI (humedad del suelo)"}}),
        opcion("distribucion", "Distribución", {{"propia", "La de costumbre de cada índice"}, {"gamma", "Gamma"}, {"lognormal", "Log-normal"}, {"logistica", "Log-logística"}, {"gev", "GEV"}, {"empirica", "Empírica (Gringorten)"}}).usual(),
        entero("escala", "Escala", "meses", 3, 1, 48).usual(),
        numero("umbral", "Umbral de sequía (se usa con signo menos)", "", 1, 0.1, 3).usual()},
       {"Meses seguidos, sin saltos en el calendario."},
       {"Se recomiendan 30 años.", "Una sequía empieza cuando el índice baja de cero y cuenta si llega al umbral.", "Con la distribución empírica el índice no pasa del valor que permite el número de años."},
       {{"McKee, T. B., Doesken, N. J. y Kleist, J. (1993). The relationship of drought frequency and duration to time "
         "scales. 8th Conf. on Applied Climatology, 179-184.",
         ""},
        {"Vicente-Serrano, S. M., Beguería, S. y López-Moreno, J. I. (2010). A multiscalar drought index sensitive to "
         "global warming: the SPEI. J. Climate, 23, 1696-1718.",
         "10.1175/2009JCLI2909.1"},
        {"Tsakiris, G. y Vangelis, H. (2005). Establishing a drought index incorporating evapotranspiration. European Water, 9/10, 3-11.", ""},
        {"Shukla, S. y Wood, A. W. (2008). Use of a standardized runoff index for characterizing hydrologic drought. Geophys. Res. Lett., 35, L02405.", "10.1029/2007GL032487"},
        {"Nalbantis, I. y Tsakiris, G. (2009). Assessment of hydrological drought revisited. Water Resour. Manage., 23, 881-897.", "10.1007/s11269-008-9305-1"},
        {"Hao, Z. y AghaKouchak, A. (2013). Multivariate Standardized Drought Index: a parametric multi-index model. Adv. Water Resour., 57, 12-18.", "10.1016/j.advwatres.2013.03.009"}}},
      sequia);
}
}  // namespace ys
