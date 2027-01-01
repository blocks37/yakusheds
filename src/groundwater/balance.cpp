// YakuSheds · Recarga por balance de suelo, por cloruros, y relación del acuífero con el río.
#include "../core/numerico.h"
#include "../core/registro.h"
#include "../hydrology/hidro.h"
namespace ys {
namespace {
const char* M = "Agua subterránea";
double o0(double v) { return std::isnan(v) ? 0 : v; }

Resultado recarga(const Datos& d, Contexto&) {
  Resultado r;
  if (d.op("metodo") == "cloruros") {
    const double P = d.num("lluvia"), cp = d.num("cl_lluvia"), cs = d.num("cl_agua"), Q = d.num("escorrentia"), cq = d.num("cl_rio");
    if (cs <= cp) throw Error("dato", "El agua subterránea debe tener más cloruro que la lluvia.", "cl_agua");
    const double R = (P * cp - Q * cq) / cs;
    r.da("recarga", "Recarga", "mm/año", std::max(0.0, R));
    r.da("parte", "Parte de la lluvia", "%", 100 * std::max(0.0, R) / P);
    if (R < 0) r.avisa("grave", "Sale más cloruro por el río del que trae la lluvia: hay otra fuente y el método no vale aquí.", "cl_rio");
    r.avisa("aviso", "No use este método si hay aguas termales, sal, riego o desagües: agregan cloruro.");
    r.paso("Cloruros", "R = (P·Clₚ − Q·Cl_q)/Cl_s");
    return r;
  }
  const double nc = d.num("nc"), cap = d.num("capacidad"), p = d.num("p"), kc = d.num("kc");
  double W = cap * d.num("inicial") / 100, W0 = W, sp = 0, sq = 0, se = 0, sr = 0, sg = 0;
  std::vector<double> mes;
  auto& T = r.tabla("dias", "Día a día", {{"dia", "Día", ""}, {"p", "Lluvia y riego", "mm"}, {"q", "Escorrentía", "mm"}, {"et", "Evapotranspiración", "mm"}, {"w", "Agua en el suelo", "mm"}, {"r", "Recarga", "mm"}});
  int i = 0;
  // Número de curva según la humedad del suelo, como en SWAT
  const double S2 = retencion_nc(nc), S1 = retencion_nc(nc_humedad(nc, "seca")), S3 = retencion_nc(nc_humedad(nc, "humeda"));
  for (auto& f : d.tabla("dias")) {
    const double P = o0(f[0]), E = o0(f[1]) * kc, I = o0(f[2]), h = W / cap, S = h < .5 ? S1 + (S2 - S1) * h / .5 : S2 + (S3 - S2) * (h - .5) / .5;
    const double Q = P > .2 * S ? std::pow(P - .2 * S, 2) / (P + .8 * S) : 0;
    W += P - Q + I;
    const double ks = std::min(1.0, std::min(W, cap) / ((1 - p) * cap)), et = std::min(W, E * ks);
    W -= et;
    const double R = std::max(0.0, W - cap);
    W -= R;
    T.filas.push_back({++i + 0.0, P + I, Q, et, W, R});
    sp += P, sg += I, sq += Q, se += et, sr += R;
  }
  r.da("recarga", "Recarga", "mm", sr);
  r.da("parte", "Parte de la lluvia y el riego", "%", sp + sg > 0 ? 100 * sr / (sp + sg) : 0);
  r.da("escorrentia", "Escorrentía", "mm", sq);
  r.da("et", "Evapotranspiración real", "mm", se);
  r.da("anual", "Recarga al año", "mm/año", sr / i * 365.25);
  r.da("cierre", "Error del balance", "mm", sp + sg - sq - se - sr - (W - W0));
  r.graficos.push_back({"Lluvia, agua en el suelo y recarga", "dias", "dia", "lineal", {{"r", "barras"}, {"w", "linea2"}}});
  if (i < 365) r.avisa("aviso", "Con menos de un año no se ve toda la temporada.", "dias");
  r.paso("Balance del suelo", "R = máx(0, W + P + I − Q − ET − capacidad)", "el número de curva cambia con la humedad: de " + cifra(nc_humedad(nc, "seca"), 3) + " a " + cifra(nc_humedad(nc, "humeda"), 3));
  return r;
}

Resultado rio(const Datos& d, Contexto&) {
  Resultado r;
  if (d.op("calculo") == "pozo") {  // Glover y Balmer (1954); Hunt (1999) si el lecho es poco permeable
    const double x = d.num("distancia"), T = d.num("transmisividad"), S = d.num("almacenamiento"), Q = d.num("bombeo"), t1 = d.num("tiempo"), la = d.num("lecho_conductancia", INF);
    auto f = [&](double t) {
      if (t <= 0) return 0.0;
      const double u = std::sqrt(S * x * x / (4 * T * t));
      if (std::isinf(la)) return std::erfc(u);
      const double a = la * la * t / (4 * S * T) + la * x / (2 * T), b = std::sqrt(la * la * t / (4 * S * T)) + u;
      const double e = b < 25 ? std::exp(a) * std::erfc(b) : std::exp(a - b * b) / (b * std::sqrt(PI)) * (1 - 1 / (2 * b * b));
      return std::erfc(u) - e;
    };
    const double q = f(t1);
    r.da("parte", "Parte del bombeo que sale del río", "%", 100 * q);
    r.da("caudal", "Agua que pierde el río", "L/s", Q * q);
    r.da("factor", "Factor de agotamiento S·x²/T", "días", S * x * x / T);
    auto& G = r.tabla("tiempo", "Con los días de bombeo", {{"t", "Tiempo", "días"}, {"q", "Pérdida del río", "L/s"}, {"p", "Parte del bombeo", "%"}, {"d", "Si se apaga en ese tiempo", "L/s"}});
    for (int i = 0; i <= 120; i++) {
      const double t = 2 * t1 * i / 120;
      G.filas.push_back({t, Q * f(t), 100 * f(t), Q * (f(t) - f(t - t1))});
    }
    r.graficos.push_back({"Agua que el pozo le quita al río", "tiempo", "t", "lineal", {{"q", "linea"}, {"d", "linea"}}});
    r.avisa("nota", "La línea «si se apaga» muestra que el río sigue perdiendo agua después de apagar el pozo.");
    r.paso(std::isinf(la) ? "Glover y Balmer" : "Hunt", std::isinf(la) ? "q/Q = erfc(√(x²S/(4Tt)))" : "q/Q = erfc(u) − e^(λ²t/(4ST) + λx/(2T))·erfc(√(λ²t/(4ST)) + u)");
    return r;
  }
  // Acuífero como un depósito unido al río por su lecho
  const double A = d.num("area") * 1e6, Sy = d.num("almacenamiento"), hr0 = d.num("nivel_rio"), C = d.num("k_lecho") * d.num("largo_rio") * 1000 * d.num("ancho_rio") / d.num("espesor_lecho"), fondo = d.num("fondo_lecho");
  double h = d.num("nivel"), h0 = h, sr = 0, sb = 0, sx = 0, sl = 0;
  if (fondo > hr0) throw Error("dato", "El fondo del lecho no puede estar más alto que el nivel del río.", "fondo_lecho");
  auto& T = r.tabla("meses", "Mes a mes", {{"i", "Mes", ""}, {"rec", "Recarga", "hm³"}, {"bom", "Bombeo", "hm³"}, {"lat", "Entrada lateral", "hm³"}, {"rio", "Del río al acuífero", "hm³"}, {"h", "Nivel del acuífero", "m"}, {"hr", "Nivel del río", "m"}});
  int i = 0;
  double mn = h;
  for (auto& f : d.tabla("meses")) {
    const double D = f[0], R = o0(f[1]) / 1000 * A, B = o0(f[2]) * 86.4 * D, L = o0(f[3]) * 86.4 * D, hr = std::isnan(f[4]) ? hr0 : f[4];
    if (!(D > 0)) throw Error("dato", "Cada mes necesita días.", "meses");
    const int n = 100;
    double x = 0;
    for (int j = 0; j < n; j++) {  // solución exacta en cada tramo de tiempo
      const double t = D / n, N = (R + L - B) / D;
      if (h >= fondo) {
        const double k = C / (Sy * A), eq = hr + N / C, h2 = C > 0 ? eq + (h - eq) * std::exp(-k * t) : h + N * t / (Sy * A);
        x += Sy * A * (h2 - h) - N * t, h = h2;
      } else {  // el río queda colgado: la pérdida ya no crece
        const double q = C * (hr - fondo);
        x += q * t, h += (N + q) * t / (Sy * A);
      }
    }
    T.filas.push_back({++i + 0.0, R / 1e6, B / 1e6, L / 1e6, x / 1e6, h, hr});
    sr += R, sb += B, sl += L, sx += x, mn = std::min(mn, h);
  }
  r.da("cambio", "Cambio del nivel", "m", h - h0);
  r.da("rio", "Del río al acuífero", "hm³", sx / 1e6);
  r.da("recarga", "Recarga", "hm³", sr / 1e6);
  r.da("bombeo", "Bombeo", "hm³", sb / 1e6);
  r.da("minimo", "Nivel más bajo", "m", mn);
  r.da("conductancia", "Conductancia del lecho", "m²/día", C);
  r.da("cierre", "Error del balance", "hm³", (sr + sl - sb + sx - Sy * A * (h - h0)) / 1e6);
  if (sx > 0) r.avisa("nota", "En conjunto el río alimenta al acuífero.");
  else r.avisa("nota", "En conjunto el acuífero alimenta al río.");
  if (h < h0 - .5 && sb > sr + sl) r.avisa("aviso", "Se bombea más de lo que entra: el nivel seguirá bajando hasta que el río ponga la diferencia.");
  r.principal = "cambio";
  r.graficos.push_back({"Nivel del acuífero y del río", "meses", "i", "lineal", {{"h", "linea"}, {"hr", "linea"}, {"rio", "barras2"}}});
  r.paso("Intercambio", "Q = K·L·W/M·(h_río − h)", "K·L·W/M = " + cifra(C) + " m²/día");
  return r;
}
}  // namespace

void inscribe_balance_sub(Registro& R) {
  std::vector<Vec> D, S;
  Azar g(8);
  for (int i = 0; i < 730; i++) {
    const double e = std::cos(2 * PI * (i - 40) / 365.0);
    D.push_back({g.u() < .32 + .28 * e ? std::round(10 * -std::log(g.u()) * (8 + 5 * e)) / 10 : 0, std::round(10 * (3.4 + .4 * e)) / 10, 0});
  }
  for (int i = 0; i < 36; i++) {
    const double e = std::cos(2 * PI * (i % 12 - 1) / 12);
    S.push_back({30.4, std::round(std::max(0.0, 14 + 18 * e)), std::round(85 - 25 * e), 20, 102 + .4 * e});
  }
  R.inscribe({"sub.recarga_balance", "Recarga por balance del suelo o por cloruros", M, "Recarga", "Agua que pasa de las raíces al acuífero, con lluvia diaria o con el cloruro del agua.", "R = P + I − Q − ET − ΔW;  R = P·Clₚ/Cl_s",
              {opcion("metodo", "Método", {{"suelo", "Balance diario del suelo"}, {"cloruros", "Balance de cloruros"}}), tabla("dias", "Cada día", {{"p", "Lluvia", "mm"}, {"e", "ETo", "mm"}, {"i", "Riego", "mm"}}, D).si("metodo=suelo"), numero("nc", "Número de curva", "", 74, 30, 100).si("metodo=suelo").exige_origen(),
               numero("capacidad", "Agua que guardan las raíces", "mm", 90, 5, 1000).si("metodo=suelo"), numero("p", "Parte fácil de tomar", "", .5, .1, .9).si("metodo=suelo"), numero("kc", "Kc de la cubierta", "", .8, .1, 1.5).si("metodo=suelo"), numero("inicial", "Llenado al empezar", "%", 50, 0, 100).si("metodo=suelo"),
               numero("lluvia", "Lluvia anual", "mm/año", 780, 1, 12000).si("metodo=cloruros"), numero("cl_lluvia", "Cloruro de la lluvia", "mg/L", .6, .01, 100).si("metodo=cloruros").exige_origen(), numero("cl_agua", "Cloruro del agua subterránea", "mg/L", 8, .01, 1e4).si("metodo=cloruros").exige_origen(),
               numero("escorrentia", "Escorrentía directa", "mm/año", 0, 0, 12000).si("metodo=cloruros"), numero("cl_rio", "Cloruro de la escorrentía", "mg/L", .8, 0, 1e4).si("metodo=cloruros")},
              {"Lo que pasa de las raíces llega al acuífero."}, {"El balance del suelo da un valor posible, no medido: compárelo con la fluctuación del nivel."},
              {{"Scanlon, B. R., Healy, R. W. y Cook, P. G. (2002). Choosing appropriate techniques for quantifying groundwater recharge. Hydrogeol. J., 10, 18-39.", "10.1007/s10040-001-0176-2"}, {"Eriksson, E. y Khunakasem, V. (1969). Chloride concentration in groundwater, recharge rate and rate of deposition of chloride in the Israel Coastal Plain. J. Hydrol., 7, 178-197.", ""}}},
             recarga);
  auto m = [](Entrada e) { return e.si("calculo=balance"); };
  auto p = [](Entrada e) { return e.si("calculo=pozo"); };
  R.inscribe({"sub.rio", "Acuífero y río: balance e intercambio", M, "Acuífero y río", "Nivel de un acuífero unido a un río con recarga y bombeo, o cuánta agua le quita un pozo al río.", "Q = K·L·W/M·(h_río − h);  q/Q = erfc(√(x²S/4Tt))",
              {opcion("calculo", "Qué calcular", {{"balance", "Balance del acuífero mes a mes"}, {"pozo", "Agua que un pozo le quita al río"}}), numero("almacenamiento", "Coeficiente de almacenamiento", "", .12, 1e-6, .5).exige_origen(),
               m(tabla("meses", "Meses", {{"d", "Días", ""}, {"r", "Recarga", "mm"}, {"b", "Bombeo", "L/s"}, {"l", "Entrada lateral", "L/s"}, {"h", "Nivel del río", "m"}}, S)), m(numero("area", "Área del acuífero", "km²", 24, .001, 1e6)), m(numero("nivel", "Nivel del acuífero al empezar", "m", 103, -500, 7000)),
               m(numero("nivel_rio", "Nivel del río si falta en la tabla", "m", 102, -500, 7000)), m(numero("fondo_lecho", "Fondo del lecho del río", "m", 100, -500, 7000)), m(numero("k_lecho", "Conductividad del lecho", "m/día", .3, 0, 1e4)).exige_origen(), m(numero("largo_rio", "Largo del río sobre el acuífero", "km", 6, .001, 1e4)), m(numero("ancho_rio", "Ancho del río", "m", 12, .1, 1e4)),
               m(numero("espesor_lecho", "Espesor del lecho", "m", 1, .01, 100)), p(numero("transmisividad", "Transmisividad", "m²/día", 600, .01, 1e6)).exige_origen(), p(numero("distancia", "Distancia del pozo al río", "m", 250, .1, 1e6)), p(numero("bombeo", "Caudal del pozo", "L/s", 30, .001, 1e5)), p(numero("tiempo", "Días de bombeo", "días", 120, .01, 1e6)),
               p(numero("lecho_conductancia", "Conductancia del lecho por metro de río λ", "m/día", 5, 1e-6, 1e6)).puede_faltar().nota("Vacío: río bien conectado (Glover y Balmer). Con valor: Hunt.")},
              {"El acuífero tiene un solo nivel en el balance.", "Para el pozo: acuífero extenso, parejo y río recto."}, {"No reemplaza a un modelo por celdas cuando hay varios pozos o capas."},
              {{"Glover, R. E. y Balmer, G. G. (1954). River depletion resulting from pumping a well near a river. Trans. AGU, 35, 468-470.", "10.1029/TR035i003p00468"}, {"Hunt, B. (1999). Unsteady stream depletion from ground water pumping. Ground Water, 37, 98-102.", "10.1111/j.1745-6584.1999.tb00962.x"}}},
             rio);
}
}  // namespace ys
