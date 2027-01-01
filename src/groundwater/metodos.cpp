// YakuSheds · Agua subterránea: métodos inscritos.
#include "../core/registro.h"
#include "../core/numerico.h"
namespace ys {
static const Fuente CHOW{"Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.", ""};
static const Fuente THEIS{
    "Theis, C. V. (1935). The relation between the lowering of the piezometric surface and the rate and duration of "
    "discharge of a well using ground-water storage. Trans. Am. Geophys. Union, 16, 519-524.",
    "10.1029/TR016i002p00519"};
static const Fuente CJ{
    "Cooper, H. H. y Jacob, C. E. (1946). A generalized graphical method for evaluating formation constants and "
    "summarizing well-field history. Trans. Am. Geophys. Union, 27, 526-534.",
    "10.1029/TR027i004p00526"};
static const Fuente KRU{
    "Kruseman, G. P. y de Ridder, N. A. (1994). Analysis and Evaluation of Pumping Test Data. ILRI Publ. 47, 2.ª ed.",
    ""};
static double W(double u) { return u > 700 ? 0 : expint_e1(u); }
static double theis(double Q, double T, double S, double r, double t) {
  return Q / (4 * PI * T) * W(r * r * S / (4 * T * t));
}  // Q m³/día, T m²/día, t días
static const double LS = 86.4;  // 1 L/s en m³/día

static Resultado darcy(const Datos& d, Contexto&) {
  Resultado r;
  double v = d.num("K") * d.num("i"), Q = v * d.num("area");
  r.da("q", "Caudal", "L/s", Q / LS);
  r.da("q_dia", "Caudal", "m³/día", Q);
  r.da("v", "Velocidad de Darcy", "m/día", v);
  r.da("v_real", "Velocidad en los poros", "m/día", v / d.num("porosidad"));
  r.paso("Velocidad de Darcy", "v = K·i", "v = " + cifra(d.num("K")) + "·" + cifra(d.num("i")) + " = " + cifra(v, 4) + " m/día");
  r.paso("Caudal", "Q = K·i·A", "Q = " + cifra(v, 4) + "·" + cifra(d.num("area")) + " = " + cifra(Q, 4) + " m³/día");
  r.paso("Velocidad en los poros", "v_r = v/n_e", "v_r = " + cifra(v, 4) + "/" + cifra(d.num("porosidad")) + " = " + cifra(v / d.num("porosidad"), 4) + " m/día");
  return r;
}
static Resultado thiem(const Datos& d, Contexto&) {
  Resultado r;
  double Q = d.num("caudal") * LS, r1 = d.num("r1"), r2 = d.num("r2");
  if (r2 <= r1) throw Error("dato", "El segundo pozo debe estar más lejos que el primero.", "r2");
  if (d.op("acuifero") == "confinado") {
    double s1 = d.num("s1"), s2 = d.num("s2");
    if (s1 <= s2) throw Error("dato", "El descenso debe ser mayor en el pozo más cercano.", "s1");
    double T = Q * std::log(r2 / r1) / (2 * PI * (s1 - s2));
    r.da("T", "Transmisividad", "m²/día", T);
    r.da("K", "Conductividad hidráulica", "m/día", T / d.num("espesor"));
    r.paso("Thiem", "T = Q·ln(r_2/r_1)/(2·π·(s_1 − s_2))", "T = " + cifra(Q) + "·ln(" + cifra(r2) + "/" + cifra(r1) + ")/(2·π·(" + cifra(s1) + " − " + cifra(s2) + ")) = " + cifra(T, 4) + " m²/día");
  } else {
    double H = d.num("espesor"), h1 = H - d.num("s1"), h2 = H - d.num("s2");
    if (h1 <= 0 || h2 <= h1)
      throw Error("dato", "Los descensos no son posibles en un acuífero libre de ese espesor.", "s1");
    double K = Q * std::log(r2 / r1) / (PI * (h2 * h2 - h1 * h1));
    r.da("K", "Conductividad hidráulica", "m/día", K);
    r.da("T", "Transmisividad", "m²/día", K * H);
    r.paso("Dupuit y Thiem", "K = Q·ln(r_2/r_1)/(π·(h_2^2 − h_1^2))", "K = " + cifra(Q) + "·ln(" + cifra(r2) + "/" + cifra(r1) + ")/(π·(" + cifra(h2) + "^2 − " + cifra(h1) + "^2)) = " + cifra(K, 4) + " m/día");
    if (d.num("s1") > .25 * H)
      r.avisa("aviso",
              "El descenso pasa de la cuarta parte del espesor: la hipótesis de flujo horizontal falla cerca del pozo.",
              "s1");
  }
  return r;
}
static Resultado theis_m(const Datos& d, Contexto&) {
  Resultado r;
  double Q = d.num("caudal") * LS, T = d.num("T"), S = d.num("S"), x = d.num("r"), t = d.num("tiempo") / 24,
         u = x * x * S / (4 * T * t), s = theis(Q, T, S, x, t);
  r.da("s", "Descenso", "m", s);
  r.da("u", "u", "", u);
  r.da("W", "W(u)", "", W(u));
  if (u < .05) r.da("s_cj", "Descenso con Cooper y Jacob", "m", Q / (4 * PI * T) * (-EULER - std::log(u)));
  auto& B = r.tabla("curva", "Descenso en el tiempo", {{"t", "Tiempo", "h"}, {"s", "Descenso", "m"}});
  for (int i = 0; i <= 40; i++) {
    double q = 24 * t * std::pow(10, -3 + 3 * i / 40.0);
    B.filas.push_back({q, theis(Q, T, S, x, q / 24)});
  }
  r.graficos.push_back({"Descenso en el tiempo", "curva", "t", "log", {{"s", "linea"}}});
  r.paso("Argumento", "u = r^2·S/(4·T·t)", "u = " + cifra(x) + "^2·" + cifra(S) + "/(4·" + cifra(T) + "·" + cifra(t, 4) + ") = " + cifra(u, 4));
  r.paso("Descenso de Theis", "s = Q/(4·π·T)·W(u)", "s = " + cifra(Q) + "/(4·π·" + cifra(T) + ")·" + cifra(W(u), 4) + " = " + cifra(s, 4) + " m");
  return r;
}
static void ensayo(const Datos& d, const char* k, Vec& t, Vec& s) {
  for (auto& f : d.tabla(k)) {
    if (std::isnan(f[0]) || std::isnan(f[1])) continue;
    if (f[0] <= 0) throw Error("dato", "Los tiempos deben ser mayores que cero.", k);
    if (!t.empty() && f[0] / 1440 <= t.back()) throw Error("dato", "Los tiempos deben crecer fila a fila.", k);
    t.push_back(f[0] / 1440);
    s.push_back(f[1]);
  }
  if (t.size() < 5) throw Error("pocos_datos", "Hacen falta al menos 5 lecturas.", k);
}
static Resultado bombeo(const Datos& d, Contexto&) {
  Resultado r;
  double Q = d.num("caudal") * LS, x = d.num("r"), T, S;
  Vec t, s;
  ensayo(d, "lecturas", t, s);
  const double corte = d.num("hasta", INF) / 1440;
  while (!t.empty() && t.back() > corte) t.pop_back(), s.pop_back();
  if (t.size() < 4) throw Error("pocos_datos", "Quedan menos de 4 lecturas antes del tiempo indicado.", "hasta");
  const size_t n = t.size();
  auto cj = [&](size_t i0) {
    Vec X, Y;
    for (size_t i = i0; i < n; i++) {
      X.push_back(std::log10(t[i]));
      Y.push_back(s[i]);
    }
    return recta(X, Y);
  };
  size_t i0 = 0;
  bool jacob = d.op("metodo") == "cooper_jacob";
  if (jacob) {
    double m = d.num("desde") / 1440;
    while (i0 < n && t[i0] < m) i0++;
  } else
    i0 = n / 2;
  if (n - i0 < 3) throw Error("pocos_datos", "Hacen falta al menos 3 lecturas después del tiempo indicado.", "desde");
  Recta l = cj(i0);
  if (l.b <= 0) throw Error("dato", "El descenso no crece con el tiempo.", "lecturas");
  T = std::log(10.0) * Q / (4 * PI * l.b);
  S = 4 * std::exp(-EULER) * T * std::pow(10, -l.a / l.b) / (x * x);
  if (!jacob) {
    auto f = [&](const Vec& p) {
      double e = 0;
      for (size_t i = 0; i < n; i++) e += std::pow(s[i] - theis(Q, std::exp(p[0]), std::exp(p[1]), x, t[i]), 2);
      return e;
    };
    Vec p{std::log(T), std::log(std::max(S, 1e-9))};
    for (int k = 0; k < 3; k++) p = simplex(f, p, {.3, .5}, 4000, 1e-15);
    T = std::exp(p[0]);
    S = std::exp(p[1]);
  }
  double e = 0;
  auto& B =
      r.tabla("ajuste", "Lecturas y ajuste", {{"t", "Tiempo", "min"}, {"s", "Medido", "m"}, {"e", "Ajuste", "m"}});
  for (size_t i = 0; i < n; i++) {
    double q = jacob ? l.a + l.b * std::log10(t[i]) : theis(Q, T, S, x, t[i]);
    if (i >= (jacob ? i0 : 0)) e += std::pow(s[i] - q, 2);
    B.filas.push_back({t[i] * 1440, s[i], q});
  }
  r.da("T", "Transmisividad", "m²/día", T);
  r.da("S", "Coeficiente de almacenamiento", "", S);
  r.da("error", "Error cuadrático medio", "m", std::sqrt(e / (n - (jacob ? i0 : 0))));
  if (jacob) {
    r.da("ds", "Descenso por ciclo", "m", l.b);
    double u = x * x * S / (4 * T * t[i0]);
    r.da("u_max", "u de la primera lectura usada", "", u);
    if (u > .05)
      r.avisa("aviso", "En la primera lectura usada u = " + cifra(u, 3) + ", mayor que 0.05. Empiece más tarde.",
              "desde");
  }
  if (S > .3 || S < 1e-6)
    r.avisa("aviso",
            "El almacenamiento sale fuera de lo habitual (0.000001 a 0.3). Revise caudal, distancia y unidades.");
  r.graficos.push_back({"Ensayo de bombeo", "ajuste", "t", "log", {{"s", "puntos"}, {"e", "linea"}}});
  r.paso(jacob ? "Cooper y Jacob" : "Theis",
         jacob ? "T = 2.303Q/(4πΔs);  S = 2.246·T·t₀/r²" : "Mínimos cuadrados sobre s = Q/(4πT)·W(u)");
  return r;
}
static Resultado recuperacion(const Datos& d, Contexto&) {
  Resultado r;
  double Q = d.num("caudal") * LS, tb = d.num("bombeo") / 1440;
  Vec t, s, X;
  ensayo(d, "lecturas", t, s);
  for (double v : t) X.push_back(std::log10((tb + v) / v));
  Recta l = recta(X, s);
  if (l.b <= 0) throw Error("dato", "El descenso residual no baja con el tiempo.", "lecturas");
  r.da("T", "Transmisividad", "m²/día", std::log(10.0) * Q / (4 * PI * l.b));
  r.da("ds", "Descenso residual por ciclo", "m", l.b);
  r.da("corte", "t/t′ donde la recta llega a cero", "", std::pow(10, -l.a / l.b));
  r.da("r2", "R²", "", l.r2);
  auto& B = r.tabla("ajuste", "Lecturas y ajuste", {{"x", "t/t′", ""}, {"s", "Medido", "m"}, {"e", "Ajuste", "m"}});
  for (size_t i = t.size(); i-- > 0;) B.filas.push_back({std::pow(10, X[i]), s[i], l.a + l.b * X[i]});
  r.graficos.push_back({"Recuperación", "ajuste", "x", "log", {{"s", "puntos"}, {"e", "linea"}}});
  r.paso("Recuperación de Theis", "T = 2.303·Q/(4·π·Δs)", "T = 2.303·" + cifra(Q) + "/(4·π·" + cifra(l.b, 4) + ") = " + cifra(std::log(10.0) * Q / (4 * PI * l.b), 4) + " m²/día");
  r.avisa("nota", "La recuperación no da el coeficiente de almacenamiento.");
  return r;
}
static Resultado recarga(const Datos& d, Contexto&) {
  Resultado r;
  double s = 0;
  for (double v : d.lista("subidas"))
    if (!std::isnan(v)) s += v;
  r.da("recarga", "Recarga", "mm", 1000 * s * d.num("sy"));
  r.da("subida", "Suma de subidas", "m", s);
  r.paso("Fluctuación del nivel", "R = S_y·ΣΔh", "R = " + cifra(d.num("sy")) + "·" + cifra(s, 4) + " m = " + cifra(1000 * s * d.num("sy"), 4) + " mm");
  r.avisa("aviso", "Cada subida se mide desde la recesión que habría seguido sin lluvia, no desde el punto más bajo.",
          "subidas");
  return r;
}

void inscribe_groundwater(Registro& R) {
  const std::string M = "Agua subterránea";
  const auto Q = numero("caudal", "Caudal de bombeo", "L/s", 25, 0.001, 10000);
  const std::vector<Columna> C{{"t", "Tiempo", "min"}, {"s", "Descenso", "m"}};
  R.inscribe({"sub.darcy",
              "Ley de Darcy",
              M,
              "Flujo",
              "Caudal y velocidad del agua a través de una sección de acuífero.",
              "Q = K·i·A",
              {numero("K", "Conductividad hidráulica", "m/día", 12, 1e-9, 1e5).exige_origen(),
               numero("i", "Gradiente hidráulico", "", 0.008, 0, 5), numero("area", "Sección", "m²", 4000, 0.001, 1e9),
               numero("porosidad", "Porosidad eficaz", "", 0.2, 0.001, 0.7)},
              {"Flujo laminar en medio poroso saturado."},
              {"No vale en karst ni en fracturas grandes."},
              {CHOW, {"Darcy, H. (1856). Les fontaines publiques de la ville de Dijon. Dalmont, París.", ""}}},
             darcy);
  R.inscribe({"sub.thiem",
              "Pozo en régimen permanente: Thiem y Dupuit",
              M,
              "Pozos",
              "Conductividad y transmisividad desde el descenso estable en dos pozos de observación.",
              "Confinado: T = Q·ln(r₂/r₁)/[2π(s₁ − s₂)];  libre: K = Q·ln(r₂/r₁)/[π(h₂² − h₁²)]",
              {opcion("acuifero", "Acuífero", {{"confinado", "Confinado"}, {"libre", "Libre"}}), Q,
               numero("espesor", "Espesor saturado", "m", 30, 0.1, 2000),
               numero("r1", "Distancia al pozo cercano", "m", 20, 0.01, 1e5),
               numero("s1", "Descenso en el cercano", "m", 2.4, 0, 1000),
               numero("r2", "Distancia al pozo lejano", "m", 80, 0.01, 1e5),
               numero("s2", "Descenso en el lejano", "m", 1.1, 0, 1000)},
              {"Acuífero homogéneo, horizontal y sin recarga.", "El descenso ya no cambia."},
              {"El régimen permanente tarda días en alcanzarse."},
              {{"Thiem, G. (1906). Hydrologische Methoden. Gebhardt, Leipzig.", ""}, KRU, CHOW}},
             thiem);
  R.inscribe({"sub.theis",
              "Descenso de Theis",
              M,
              "Pozos",
              "Descenso que causa un pozo a una distancia y un tiempo dados.",
              "s = Q/(4πT)·W(u);  u = r²S/(4Tt)",
              {Q, numero("T", "Transmisividad", "m²/día", 500, 0.001, 1e6).exige_origen(),
               numero("S", "Coeficiente de almacenamiento", "", 0.0002, 1e-8, 0.5).exige_origen(),
               numero("r", "Distancia al pozo", "m", 100, 0.01, 1e5),
               numero("tiempo", "Tiempo de bombeo", "h", 24, 0.0001, 1e6)},
              {"Acuífero confinado, homogéneo y sin límites.", "Caudal constante."},
              {"En acuífero libre solo vale si el descenso es pequeño frente al espesor."},
              {THEIS, KRU}},
             theis_m);
  R.inscribe({"sub.bombeo",
              "Ensayo de bombeo: Theis y Cooper-Jacob",
              M,
              "Pozos",
              "Transmisividad y almacenamiento desde las lecturas de un pozo de observación.",
              "Cooper-Jacob: T = 2.303Q/(4πΔs);  S = 2.246·T·t₀/r²",
              {opcion("metodo", "Método",
                      {{"theis", "Theis, por mínimos cuadrados"}, {"cooper_jacob", "Cooper y Jacob, por la recta"}}),
               Q, numero("r", "Distancia al pozo de observación", "m", 60, 0.01, 1e5),
               tabla("lecturas", "Lecturas", C,
                     {{1, 0.26},
                      {2, 0.42},
                      {4, 0.61},
                      {8, 0.81},
                      {15, 1.00},
                      {30, 1.22},
                      {60, 1.43},
                      {120, 1.65},
                      {240, 1.86},
                      {480, 2.08},
                      {1000, 2.32}}),
               numero("desde", "Usar lecturas desde", "min", 15, 0, 1e6).si("metodo=cooper_jacob"),
               numero("hasta", "Usar lecturas hasta", "min", 1000, 0.01, 1e7)
                   .puede_faltar()
                   .nota("Deje fuera el final si un límite o una recarga cambia la pendiente.")},
              {"Acuífero confinado, homogéneo y sin límites.", "Caudal constante."},
              {"Cooper y Jacob pide u menor que 0.05.", "En el propio pozo de bombeo el almacenamiento no es fiable."},
              {THEIS, CJ, KRU}},
             bombeo);
  R.inscribe({"sub.recuperacion",
              "Ensayo de recuperación",
              M,
              "Pozos",
              "Transmisividad desde la subida del nivel al parar la bomba.",
              "s′ = 2.303Q/(4πT)·log(t/t′)",
              {Q, numero("bombeo", "Tiempo que se bombeó", "min", 1440, 0.1, 1e7),
               tabla("lecturas", "Tiempo desde la parada y descenso residual", C,
                     {{1, 2.28},
                      {2, 2.07},
                      {5, 1.79},
                      {10, 1.57},
                      {20, 1.36},
                      {60, 1.02},
                      {120, 0.81},
                      {300, 0.55},
                      {600, 0.39},
                      {1200, 0.25}})},
              {"Mismos supuestos que Theis."},
              {"No da el coeficiente de almacenamiento."},
              {THEIS, KRU}},
             recuperacion);
  R.inscribe(
      {"sub.recarga",
       "Recarga por fluctuación del nivel",
       M,
       "Recarga",
       "Recarga de un acuífero libre desde las subidas del nivel en un piezómetro.",
       "R = Sy·ΣΔh",
       {lista("subidas", "Subidas del nivel", "m", {0.35, 0.62, 0.18, 0.41}, 0, 200),
        numero("sy", "Rendimiento específico Sy", "", 0.12, 0.001, 0.4).exige_origen()},
       {"La subida se debe solo a la recarga."},
       {"No vale con bombeo cercano ni en acuífero confinado.", "Sy manda en el resultado y casi nunca se mide."},
       {{"Healy, R. W. y Cook, P. G. (2002). Using groundwater levels to estimate recharge. Hydrogeol. J., 10, 91-109.",
         "10.1007/s10040-001-0178-0"}}},
      recarga);
}
}  // namespace ys
