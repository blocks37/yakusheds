// YakuSheds · Balance de la cuenca, caudal ecológico, demandas, reservorios y sedimentos.
#include "../core/numerico.h"
#include "../core/registro.h"
#include "../data/fechas.h"
#include "../statistics/distribuciones.h"
namespace ys {
namespace {
const char* M = "Hidrología";
double o0(double v) { return std::isnan(v) ? 0 : v; }

// ---------- Balance de la cuenca
Resultado balance(const Datos& d, Contexto&) {
  Resultado r;
  const double A = d.num("area"), w = d.num("w");
  auto& T = r.tabla("meses", "Balance de cada mes", {{"i", "Mes", ""}, {"p", "Precipitación", "mm"}, {"e", "Evapotranspiración", "mm"}, {"q", "Escorrentía", "mm"}, {"tr", "Trasvases y usos", "mm"}, {"ds", "Cambio de almacenamiento", "mm"}, {"acum", "Almacenamiento acumulado", "mm"}});
  double sp = 0, se = 0, sq = 0, st = 0, sep = 0, ac = 0, dias = 0;
  int i = 0;
  bool etp = true;
  for (auto& f : d.tabla("meses")) {
    if (!(f[0] > 0) || std::isnan(f[1]) || std::isnan(f[2]) || std::isnan(f[3])) throw Error("dato", "Cada mes necesita días, precipitación, evapotranspiración real y caudal.", "meses");
    const double k = f[0] * 86.4 / A, q = f[3] * k, t = o0(f[4]) * k, ds = f[1] - f[2] - q - t;  // m³/s a mm
    ac += ds;
    T.filas.push_back({++i + 0.0, f[1], f[2], q, t, ds, ac});
    sp += f[1], se += f[2], sq += q, st += t, dias += f[0];
    if (std::isnan(f[5])) etp = false;
    else sep += f[5];
  }
  const double cam = d.num("almacenamiento", NaN), err = sp - se - sq - st - (std::isnan(cam) ? 0 : cam), a = dias / 365.25;
  r.da("p", "Precipitación", "mm", sp);
  r.da("et", "Evapotranspiración real", "mm", se);
  r.da("q", "Escorrentía", "mm", sq);
  if (st != 0) r.da("tr", "Trasvases y usos", "mm", st);
  r.da("coeficiente", "Coeficiente de escorrentía", "", sq / sp);
  r.da("rendimiento", "Rendimiento", "L/s/km²", sq / (dias * 86.4) * 1000);
  r.da("cierre", "Lo que no cierra", "mm", err);
  r.da("cierre_p", "Lo que no cierra, de la precipitación", "%", 100 * err / sp);
  r.principal = "cierre_p";
  if (etp && sep > 0) {
    const double x = sep / sp, e = sp * (1 + x - std::pow(1 + std::pow(x, w), 1 / w));  // Fu
    r.da("aridez", "Índice de aridez ETP/P", "", x);
    r.da("et_fu", "Evapotranspiración según Budyko y Fu", "mm", e);
    r.da("q_fu", "Escorrentía según Budyko y Fu", "mm", sp - e);
    r.paso("Budyko y Fu", "ET/P = 1 + φ − (1 + φʷ)^(1/w)", "φ = " + cifra(x, 4) + "; w = " + cifra(w, 3));
  }
  if (std::fabs(err / sp) > .1) r.avisa("aviso", "El balance no cierra por más del 10 % de la precipitación. Lo más común es que la lluvia de las zonas altas esté mal medida.", "meses");
  if (a < 1) r.avisa("aviso", "Con menos de un año el agua que guarda la cuenca puede pesar tanto como la que sale.", "meses");
  if (se + sq > sp * 1.02) r.avisa("nota", "Sale más agua de la que llueve: revise la lluvia, el deshielo o un aporte de agua subterránea de otra cuenca.");
  r.graficos.push_back({"Balance de cada mes", "meses", "i", "clases", {{"p", "barras"}, {"e", "linea"}, {"q", "linea"}}});
  r.graficos.push_back({"Almacenamiento acumulado", "meses", "i", "lineal", {{"acum", "area"}}});
  r.paso("Balance", "ΔS = P − ET − Q − T", "Q (mm) = Q (m³/s) · días · 86.4 / A");
  return r;
}

// ---------- Caudal ecológico
Resultado ecologico(const Datos& d, Contexto&) {
  Resultado r;
  int f = d.ent("inicio");
  if (!fecha_valida(f)) throw Error("dato", "La fecha de inicio debe ser AAAAMMDD, por ejemplo 19810101.", "inicio");
  Vec q = d.lista("caudales");
  const long z = dia_corrido(f / 10000, f / 100 % 100, f % 100);
  if (q.size() < 3 * 365) throw Error("pocos_datos", "Hacen falta al menos 3 años de caudal diario.", "caudales");
  std::vector<Vec> m(12);
  Vec todo;
  for (size_t i = 0; i < q.size(); i++) {
    if (std::isnan(q[i])) continue;
    Fecha c = fecha(z + (long)i);
    m[c.m - 1].push_back(q[i]);
    todo.push_back(q[i]);
  }
  Vec med(12), q95(12);
  for (int i = 0; i < 12; i++) {
    if (m[i].size() < 28) throw Error("pocos_datos", "Falta caudal en algún mes del año.", "caudales");
    med[i] = media(m[i]), q95[i] = cuantil(m[i], .05);
  }
  const double Q = media(todo);
  // Meses húmedos: los que pasan de la media anual, salvo que se den a mano
  std::vector<bool> hum(12);
  if (d.tiene("humedos")) {
    for (double v : d.lista("humedos")) {
      if (v < 1 || v > 12) throw Error("dato", "Los meses húmedos van de 1 a 12.", "humedos");
      hum[(int)std::lround(v) - 1] = true;
    }
  } else
    for (int i = 0; i < 12; i++) hum[i] = med[i] >= Q;
  const double pa = d.num("parte_avenida") / 100, pe = d.num("parte_estiaje") / 100;
  // 7Q10: mínimo anual de la media de 7 días, con periodo de retorno de 10 años
  std::map<int, double> mn;
  std::map<int, int> nd;
  double s = 0;
  int falta = 0;
  for (size_t i = 0; i < q.size(); i++) {
    s += o0(q[i]), falta += std::isnan(q[i]);
    if (i >= 7) s -= o0(q[i - 7]), falta -= std::isnan(q[i - 7]);
    if (i < 6 || falta) continue;
    const int a = fecha(z + (long)i).a;
    nd[a]++;
    if (!mn.count(a) || s / 7 < mn[a]) mn[a] = s / 7;
  }
  Vec y;
  for (auto& [a, v] : mn)
    if (nd[a] >= 340) y.push_back(v);
  double q710 = NaN;
  if (y.size() >= 8 && *std::min_element(y.begin(), y.end()) > 0) {
    const Distribucion D = distribucion("log_pearson3");
    q710 = D.cuantil(.1, D.ajusta("momentos", y));
    if (y.size() < 20) r.avisa("aviso", "El 7Q10 sale de " + std::to_string(y.size()) + " años; se recomiendan 20.", "caudales");
  } else
    r.avisa("nota", "No hay años completos suficientes para el 7Q10, o el río llega a secarse.");
  auto& T = r.tabla("meses", "Caudal ecológico de cada mes", {{"mes", "Mes", ""}, {"medio", "Caudal medio", "m³/s"}, {"parte", "Parte del caudal medio", "m³/s"}, {"q95", "Q95 del mes", "m³/s"}, {"tennant", "Tennant, condición buena", "m³/s"}, {"minimo", "Tennant, mínimo", "m³/s"}, {"humedo", "Mes húmedo", ""}});
  double sm = 0, sd = 0;
  for (int i = 0; i < 12; i++) {
    const double e = med[i] * (hum[i] ? pa : pe), D = dias_mes(2023, i + 1);
    T.filas.push_back({i + 1.0, med[i], e, q95[i], Q * (hum[i] ? .4 : .2), Q * .1, hum[i] ? 1.0 : 0.0});
    r.da("m" + std::to_string(i + 1), "Mes " + std::to_string(i + 1), "m³/s", e);
    sm += e * D * .0864, sd += D;
  }
  r.da("medio", "Caudal medio anual", "m³/s", Q);
  r.da("volumen", "Volumen ecológico del año", "hm³", sm);
  r.da("parte", "Parte del agua del río", "%", 100 * sm / (Q * sd * .0864));
  r.da("q95", "Q95 de todos los días", "m³/s", cuantil(todo, .05));
  r.da("q7_10", "7Q10", "m³/s", q710);
  r.principal = "volumen";
  r.graficos.push_back({"Caudal medio y ecológico", "meses", "mes", "clases", {{"medio", "barras"}, {"parte", "linea"}, {"q95", "linea"}, {"tennant", "linea"}}});
  r.avisa("aviso", "En el Perú el caudal ecológico lo aprueba la ANA con su metodología vigente (R. J. 267-2019-ANA). Los porcentajes son un punto de partida: confirme la norma y el estudio que pide su autoridad local del agua.");
  r.paso("Parte del caudal medio", "Qₑ = p · Q̄ₘ", "p = " + cifra(100 * pa) + " % en meses húmedos y " + cifra(100 * pe) + " % en secos");
  return r;
}

// ---------- Oferta y demanda
Resultado oferta(const Datos& d, Contexto&) {
  Resultado r;
  auto t = d.tabla("meses");
  if (t.size() != 12) throw Error("dato", "Hacen falta los doce meses, de enero a diciembre.", "meses");
  auto E = d.tiene("escenarios") ? d.tabla("escenarios") : std::vector<Vec>{};
  E.insert(E.begin(), {0, 0, 0, 0});
  auto& T = r.tabla("meses", "Balance de cada mes", {{"mes", "Mes", ""}, {"oferta", "Oferta", "hm³"}, {"eco", "Ecológico", "hm³"}, {"dem", "Demanda", "hm³"}, {"da", "Entregado", "hm³"}, {"def", "Falta", "hm³"}, {"sobra", "Sobra", "hm³"}});
  auto& S = r.tabla("escenarios", "Escenarios", {{"n", "Escenario", ""}, {"oferta", "Oferta", "hm³"}, {"demanda", "Demanda", "hm³"}, {"falta", "Falta", "hm³"}, {"cubre", "Demanda cubierta", "%"}, {"meses", "Meses con falta", ""}});
  S.rotulos.push_back("Hoy");
  const char* U[4] = {"poblacional", "agraria", "industrial", "otra"};
  double base[4] = {0, 0, 0, 0}, dada[4] = {0, 0, 0, 0};
  for (size_t e = 0; e < E.size(); e++) {
    const double fo = 1 + o0(E[e][0]) / 100, fp = 1 + o0(E[e][1]) / 100, fa = 1 + o0(E[e][2]) / 100, ef = o0(E[e][3]);
    double so = 0, sd = 0, sf = 0;
    int mf = 0;
    for (int m = 0; m < 12; m++) {
      const double k = dias_mes(2023, m + 1) * .0864, o = o0(t[m][0]) * k * fo, eco = o0(t[m][1]) * k, D[4] = {o0(t[m][2]) * k * fp, o0(t[m][3]) * k * fa * (1 - ef / 100), o0(t[m][4]) * k * fp, o0(t[m][5]) * k};
      double q = std::max(0.0, o - eco), dem = 0, da = 0;
      for (int j = 0; j < 4; j++) {  // por prioridad
        const double x = std::min(q, D[j]);
        q -= x, da += x, dem += D[j];
        if (!e) base[j] += D[j], dada[j] += x;
      }
      so += o, sd += dem, sf += dem - da, mf += dem - da > 1e-9;
      if (!e) T.filas.push_back({m + 1.0, o, eco, dem, da, dem - da, q});
    }
    S.filas.push_back({(double)e, so, sd, sf, sd > 0 ? 100 * (1 - sf / sd) : 100, (double)mf});
    if (e) S.rotulos.push_back("Escenario " + std::to_string(e));
    if (!e) {
      r.da("oferta", "Oferta del año", "hm³", so);
      r.da("demanda", "Demanda del año", "hm³", sd);
      r.da("falta", "Agua que falta", "hm³", sf);
      r.da("cubre", "Demanda cubierta", "%", sd > 0 ? 100 * (1 - sf / sd) : 100);
      r.da("meses", "Meses con falta de agua", "", mf);
    }
  }
  for (int j = 0; j < 4; j++)
    if (base[j] > 0) r.da(std::string("u_") + U[j], std::string("Demanda ") + U[j] + " cubierta", "%", 100 * dada[j] / base[j]);
  r.principal = "cubre";
  if (r.valores[2].v > 0) r.avisa("aviso", "Falta agua en " + cifra(r.valores[4].v) + " meses. Para guardar la que sobra en los otros, pruebe la operación de un reservorio.");
  r.graficos.push_back({"Oferta y demanda", "meses", "mes", "clases", {{"oferta", "barras"}, {"dem", "linea"}, {"eco", "linea"}}});
  r.graficos.push_back({"Demanda cubierta en cada escenario", "escenarios", "n", "clases", {{"cubre", "barras"}}});
  r.paso("Reparto", "Primero el caudal ecológico; después las demandas en el orden de la tabla");
  return r;
}

// ---------- Operación de un reservorio
struct Curva {
  Vec z, a, v;  // m, km², hm³
};
struct Oper {
  double pedido = 0, dado = 0, eva = 0, inf = 0, reb = 0, eco_falta = 0, entra = 0;
  int fallas = 0, rachas = 0, peor = 0, n = 0;
  double mayor = 0, vmin = 1e18;
  std::vector<Vec> filas;
};
Oper opera(const std::vector<Vec>& t, const Curva& c, double cap, double vm, double v0, double inf, double fo, double fd, const Vec& regla, bool guarda) {
  Oper r;
  double V = std::min(v0, cap);
  int racha = 0;
  for (size_t i = 0; i < t.size(); i++) {
    const double dias = t[i][0], k = dias * .0864, E = o0(t[i][1]) * k * fo, D = o0(t[i][2]) * k * fd, eco = std::min(o0(t[i][3]) * k, E), ev = o0(t[i][4]) / 1000;
    double V2 = V, Ev = 0, In = 0, Q = 0, Rb = 0;
    const double nivel = cap > vm ? (V - vm) / (cap - vm) : 0;
    double rac = 1;  // racionamiento: si el volumen baja de la regla, se entrega menos desde el inicio
    if (!regla.empty() && nivel < regla[0]) rac = regla[1] + (1 - regla[1]) * std::max(0.0, nivel / regla[0]);
    const double q = D * rac;
    for (int it = 0; it < 60; it++) {  // la evaporación depende del área media del mes
      const double a = interpola((V + V2) / 2, c.v, c.a);
      Ev = ev * a, In = inf * (V + V2) / 2 * dias / 30.4;
      double x = V + E - eco - Ev - In;
      if (x < 0) {
        const double s = Ev + In;
        if (s > 0) Ev *= std::max(0.0, 1 + x / s), In *= std::max(0.0, 1 + x / s);
        x = std::max(0.0, V + E - eco - Ev - In);
      }
      Q = std::clamp(x - vm, 0.0, q);
      x -= Q;
      Rb = std::max(0.0, x - cap);
      x -= Rb;
      if (std::fabs(x - V2) < 1e-10) {
        V2 = x;
        break;
      }
      V2 = x;
    }
    r.pedido += D, r.dado += Q, r.eva += Ev, r.inf += In, r.reb += Rb, r.entra += E, r.n++;
    if (D - Q > 1e-6 * std::max(1.0, D)) {
      r.fallas++;
      if (!racha) r.rachas++;
      r.peor = std::max(r.peor, ++racha);
      r.mayor = std::max(r.mayor, (D - Q) / D);
    } else
      racha = 0;
    V = V2;
    r.vmin = std::min(r.vmin, V);
    if (guarda) r.filas.push_back({i + 1.0, E, D, Q, D - Q, eco, Ev, In, Rb, V, interpola(V, c.v, c.z)});
  }
  return r;
}
Resultado operacion(const Datos& d, Contexto& ctx) {
  Resultado r;
  Curva c;
  for (auto& f : d.tabla("curva")) {
    if (!c.z.empty() && !(f[0] > c.z.back() && f[1] >= c.a.back() && f[2] > c.v.back())) throw Error("dato", "Cota, área y volumen deben crecer fila a fila.", "curva");
    c.z.push_back(f[0]), c.a.push_back(f[1]), c.v.push_back(f[2]);
  }
  auto t = d.tabla("meses");
  for (auto& f : t)
    if (!(f[0] > 0) || std::isnan(f[1])) throw Error("dato", "Cada mes necesita días y caudal de entrada.", "meses");
  const double cap = d.num("capacidad"), vm = d.num("muerto"), inf = d.num("infiltracion") / 100;
  if (cap > c.v.back() + 1e-9) throw Error("fuera_de_intervalo", "La capacidad pasa del último volumen de la curva.", "capacidad");
  if (vm >= cap) throw Error("dato", "El volumen muerto debe ser menor que la capacidad.", "muerto");
  const Vec regla = d.op("regla") == "raciona" ? Vec{d.num("nivel_regla") / 100, d.num("entrega_minima") / 100} : Vec{};
  const double v0 = vm + (cap - vm) * d.num("inicial") / 100, meta = d.num("garantia");
  Oper o = opera(t, c, cap, vm, v0, inf, 1, 1, regla, true);
  auto& T = r.tabla("meses", "Mes a mes", {{"i", "Mes", ""}, {"e", "Entra", "hm³"}, {"dem", "Demanda", "hm³"}, {"q", "Entregado", "hm³"}, {"def", "Falta", "hm³"}, {"eco", "Caudal ecológico", "hm³"}, {"ev", "Evapora", "hm³"}, {"inf", "Infiltra", "hm³"}, {"reb", "Rebosa", "hm³"}, {"v", "Volumen", "hm³"}, {"z", "Nivel", "m"}});
  T.filas = o.filas;
  auto gt = [](const Oper& x) { return 100.0 * (x.n - x.fallas) / x.n; };
  auto gv = [](const Oper& x) { return x.pedido > 0 ? 100 * x.dado / x.pedido : 100; };
  r.da("g_tiempo", "Meses sin falta (garantía en el tiempo)", "%", gt(o));
  r.da("g_volumen", "Demanda entregada (garantía en volumen)", "%", gv(o));
  r.da("resiliencia", "Resiliencia", "", o.fallas ? (double)o.rachas / o.fallas : 1);
  r.da("vulnerabilidad", "Mayor falta en un mes", "%", 100 * o.mayor);
  r.da("racha", "Meses seguidos con falta, los más", "", o.peor);
  r.da("evapora", "Se evapora", "hm³", o.eva);
  r.da("infiltra", "Se infiltra", "hm³", o.inf);
  r.da("rebosa", "Rebosa", "hm³", o.reb);
  r.da("minimo", "Volumen más bajo", "hm³", o.vmin);
  // Capacidad que haría falta para la garantía pedida, y demanda que se puede atender con esta
  auto& G = r.tabla("capacidades", "Garantía según la capacidad", {{"cap", "Capacidad", "hm³"}, {"g", "Meses sin falta", "%"}, {"gv", "Demanda entregada", "%"}});
  for (int i = 1; i <= 30; i++) {
    ctx.informa(i / 40.0);
    const double C = vm + (c.v.back() - vm) * i / 30;
    Oper x = opera(t, c, C, vm, vm + (C - vm) * d.num("inicial") / 100, inf, 1, 1, regla, false);
    G.filas.push_back({C, gt(x), gv(x)});
  }
  auto cumple = [&](double C) { return gt(opera(t, c, C, vm, vm + (C - vm) * d.num("inicial") / 100, inf, 1, 1, regla, false)) >= meta; };
  double nec = NaN;
  if (cumple(c.v.back())) {
    double lo = vm, hi = c.v.back();
    for (int i = 0; i < 50; i++) {
      const double x = (lo + hi) / 2;
      (cumple(x) ? hi : lo) = x;
    }
    nec = hi;
  }
  r.da("necesaria", "Capacidad para la garantía pedida", "hm³", nec);
  double lo = 0, hi = 1;
  auto sirve = [&](double f) { return gt(opera(t, c, cap, vm, v0, inf, 1, f, regla, false)) >= meta; };
  while (sirve(hi) && hi < 64) hi *= 2;
  for (int i = 0; i < 50; i++) {
    const double x = (lo + hi) / 2;
    (sirve(x) ? lo : hi) = x;
  }
  r.da("demanda_garantizada", "Demanda que atiende con esa garantía", "% de la pedida", 100 * lo);
  auto& S = r.tabla("escenarios", "Escenarios", {{"n", "Escenario", ""}, {"g", "Meses sin falta", "%"}, {"gv", "Demanda entregada", "%"}, {"reb", "Rebosa", "hm³"}, {"min", "Volumen más bajo", "hm³"}});
  S.filas.push_back({0, gt(o), gv(o), o.reb, o.vmin});
  S.rotulos.push_back("Hoy");
  if (d.tiene("escenarios")) {
    int n = 0;
    for (auto& f : d.tabla("escenarios")) {
      const double C = cap * (1 + o0(f[2]) / 100);
      if (C > c.v.back() + 1e-9 || C <= vm) throw Error("fuera_de_intervalo", "Un escenario pide una capacidad fuera de la curva.", "escenarios");
      Oper x = opera(t, c, C, vm, vm + (C - vm) * d.num("inicial") / 100, inf, 1 + o0(f[0]) / 100, 1 + o0(f[1]) / 100, regla, false);
      S.filas.push_back({++n + 0.0, gt(x), gv(x), x.reb, x.vmin});
      S.rotulos.push_back("Escenario " + std::to_string(n));
    }
  }
  if (t.size() < 240) r.avisa("aviso", "La serie tiene " + cifra(t.size() / 12.0, 3) + " años. Para dar una garantía se recomiendan 20 o más.", "meses");
  if (std::isnan(nec)) r.avisa("aviso", "Ni con toda la curva se llega a la garantía pedida: al río le falta agua.", "garantia");
  r.graficos.push_back({"Volumen y entregas", "meses", "i", "lineal", {{"v", "area"}, {"q", "linea2"}, {"dem", "linea2"}}});
  r.graficos.push_back({"Garantía según la capacidad", "capacidades", "cap", "lineal", {{"g", "linea"}, {"gv", "linea"}}});
  if (S.filas.size() > 1) r.graficos.push_back({"Garantía en cada escenario", "escenarios", "n", "clases", {{"g", "barras"}, {"gv", "barras"}}});
  r.paso("Balance", "V₂ = V₁ + E − Qₑ − Ev(Ā) − I − Q − rebose", "con el área media del mes, repetido hasta que no cambia");
  r.paso("Garantía", "en el tiempo = meses sin falta/meses;  en volumen = entregado/pedido");
  return r;
}

// ---------- Curva de gasto sólido
Resultado gasto_solido(const Datos& d, Contexto&) {
  Resultado r;
  Vec q, s;
  const bool conc = d.op("dato") == "concentracion";
  for (auto& f : d.tabla("aforos"))
    if (f[0] > 0 && f[1] > 0) q.push_back(f[0]), s.push_back(conc ? f[1] * f[0] * .0864 : f[1]);  // mg/L y m³/s → t/día
  const int n = q.size();
  if (n < 6) throw Error("pocos_datos", "Hacen falta al menos 6 aforos con caudal y sedimento mayores que cero.", "aforos");
  Vec x, y;
  for (int i = 0; i < n; i++) x.push_back(std::log(q[i])), y.push_back(std::log(s[i]));
  Recta k = recta(x, y);
  double e2 = 0, sm = 0;
  Vec e;
  for (int i = 0; i < n; i++) e.push_back(y[i] - k.a - k.b * x[i]), e2 += e[i] * e[i], sm += std::exp(e[i]) / n;
  const double s2 = e2 / (n - 2), fe = std::exp(s2 / 2), F = d.op("correccion") == "duan" ? sm : d.op("correccion") == "ferguson" ? fe : 1, a = std::exp(k.a);
  auto qs = [&](double Q) { return Q > 0 ? F * a * std::pow(Q, k.b) : 0; };
  r.da("a", "Coeficiente a", "", a);
  r.da("b", "Exponente b", "", k.b);
  r.da("r2", "R² en logaritmos", "", k.r2);
  r.da("duan", "Corrección de Duan", "", sm);
  r.da("ferguson", "Corrección de Ferguson", "", fe);
  if (d.tiene("caudales")) {
    Vec c = d.lista("caudales");
    double t = 0, m = 0, sup = 0;
    int v = 0;
    const double qm = *std::max_element(q.begin(), q.end());
    Vec Q;
    for (double u : c)
      if (!std::isnan(u)) t += qs(u), m = std::max(m, qs(u)), v++, Q.push_back(qs(u)), sup += u > qm ? qs(u) : 0;
    if (!v) throw Error("falta_dato", "La serie de caudales está vacía.", "caudales");
    r.da("anual", "Sedimento de un año medio", "t/año", t / v * 365.25);
    if (d.tiene("area")) r.da("especifico", "Por área", "t/km²/año", t / v * 365.25 / d.num("area"));
    std::sort(Q.rbegin(), Q.rend());
    double u = 0;
    int j = 0;
    while (j < (int)Q.size() && u < .5 * t) u += Q[j++];
    r.da("mitad", "Días al año que mueven la mitad", "", 365.25 * j / v);
    r.principal = "anual";
    if (sup > .2 * t) r.avisa("aviso", "El " + cifra(100 * sup / t, 3) + " % del sedimento sale de caudales mayores que el mayor aforo: ahí la curva se extrapola.", "aforos");
  }
  if (k.r2 < .6) r.avisa("aviso", "La relación es débil (R² = " + cifra(k.r2, 3) + "). Pruebe separar crecidas y estiaje.", "aforos");
  auto& T = r.tabla("curva", "Aforos y curva", {{"q", "Caudal", "m³/s"}, {"s", "Medido", "t/día"}, {"c", "Curva", "t/día"}});
  for (int i = 0; i < n; i++) T.filas.push_back({q[i], s[i], qs(q[i])});
  std::sort(T.filas.begin(), T.filas.end());
  r.graficos.push_back({"Curva de gasto sólido", "curva", "q", "loglog", {{"s", "puntos"}, {"c", "linea"}}});
  r.paso("Curva", "Qₛ = F·a·Qᵇ", "F = " + cifra(F, 4));
  r.paso("Por qué se corrige", "La recta en logaritmos da de menos al volver a toneladas; F lo compensa");
  return r;
}

// ---------- Arrastre de fondo
Resultado arrastre(const Datos& d, Contexto&) {
  Resultado r;
  constexpr double g = 9.80665, rho = 1000, nu = 1.1e-6;
  const double S = d.num("pendiente"), B = d.num("ancho"), dm = d.num("d50") / 1000, d90 = d.num("d90") / 1000, gs = d.num("densidad"), n = d.num("n"), R = gs / rho - 1;
  if (d90 < dm) throw Error("dato", "El D90 no puede ser menor que el D50.", "d90");
  const double ds = dm * std::cbrt(R * g / (nu * nu)), tc = .3 / (1 + 1.2 * ds) + .055 * (1 - std::exp(-.02 * ds));  // Soulsby
  auto& T = r.tabla("caudales", "Arrastre para cada caudal", {{"q", "Caudal", "m³/s"}, {"h", "Calado", "m"}, {"tau", "Esfuerzo en el fondo", "N/m²"}, {"shields", "Shields", ""}, {"mpm", "Meyer-Peter y Müller", "t/día"}, {"wp", "Wong y Parker", "t/día"}, {"vr", "van Rijn", "t/día"}});
  double m = 0;
  for (double Q : d.lista("caudales")) {
    if (!(Q > 0)) continue;
    double hi = 1;
    auto f = [&](double h) { return std::sqrt(S) / n * B * h * std::pow(B * h / (B + 2 * h), 2.0 / 3) - Q; };
    while (f(hi) < 0) hi *= 2;
    const double h = raiz(f, 0, hi, 1e-12), Rh = B * h / (B + 2 * h), tau = rho * g * Rh * S, k = std::pow(std::min(1.0, std::pow(d90, 1.0 / 6) / 26 / n), 1.5), t0 = tau / ((gs - rho) * g * dm), te = k * t0;
    const double e = std::sqrt(R * g * dm) * dm * B * gs * 86.4;  // de Φ a t/día
    const double q1 = 8 * std::pow(std::max(0.0, te - .047), 1.5) * e, q2 = 3.97 * std::pow(std::max(0.0, t0 - .0495), 1.5) * e;
    const double v = Q / (B * h), C = 18 * std::log10(12 * Rh / (3 * d90)), u = std::sqrt(g) * v / C, uc = std::sqrt(tc * R * g * dm), X = std::max(0.0, u * u / (uc * uc) - 1);
    const double q3 = dm >= .0002 && dm <= .002 ? .053 * std::sqrt(R * g) * std::pow(dm, 1.5) * std::pow(X, 2.1) / std::pow(ds, .3) * B * gs * 86.4 : NaN;
    T.filas.push_back({Q, h, tau, t0, q1, q2, q3});
    if (q1 >= m) m = q1;
    r.valores.clear();
    r.da("mpm", "Arrastre, Meyer-Peter y Müller", "t/día", q1);
    r.da("wp", "Arrastre, Wong y Parker", "t/día", q2);
    r.da("vr", "Arrastre, van Rijn", "t/día", q3);
    r.da("shields", "Número de Shields", "", t0);
    r.da("critico", "Shields que empieza a mover el fondo", "", tc);
    r.da("calado", "Calado", "m", h);
  }
  if (T.filas.empty()) throw Error("falta_dato", "Dé al menos un caudal mayor que cero.", "caudales");
  std::sort(T.filas.begin(), T.filas.end());
  r.avisa("aviso", "Las fórmulas de arrastre pueden errar de 0.5 a 2 veces, y más en ríos de montaña con piedras grandes. Úselas para comparar, no como una medida.");
  if (dm > .002) r.avisa("nota", "La fórmula de van Rijn vale para arenas de 0.2 a 2 mm: aquí no se usa.", "d50");
  r.graficos.push_back({"Arrastre según el caudal", "caudales", "q", "lineal", {{"mpm", "linea"}, {"wp", "linea"}, {"vr", "linea"}}});
  r.paso("Meyer-Peter y Müller", "Φ = 8·(μθ − 0.047)^1.5, con μ = (n′/n)^1.5 y n′ = D₉₀^(1/6)/26");
  r.paso("Wong y Parker", "Φ = 3.97·(θ − 0.0495)^1.5");
  return r;
}

// ---------- Colmatación
Resultado colmatacion(const Datos& d, Contexto&) {
  Resultado r;
  const double V0 = d.num("capacidad"), I = d.num("entrada"), G = d.num("sedimento"), gf = 1 + d.num("fondo") / 100, cr = d.num("crece") / 100, pc = d.num("arcilla") / 100, pm = d.num("limo") / 100, ps = 1 - pc - pm;
  if (ps < -1e-9) throw Error("dato", "Arcilla y limo no pueden sumar más de 100 %.", "limo");
  static const double W[4][3] = {{416, 1120, 1550}, {561, 1140, 1550}, {641, 1150, 1550}, {961, 1170, 1550}}, K[4][3] = {{256, 91, 0}, {135, 29, 0}, {0, 0, 0}, {0, 0, 0}};
  const std::string o = d.op("operacion");
  const int j = o == "lleno" ? 0 : o == "moderado" ? 1 : o == "vacio" ? 2 : 3;
  const double w1 = W[j][0] * pc + W[j][1] * pm + W[j][2] * ps, k = K[j][0] * pc + K[j][1] * pm;  // Lara y Pemberton; Lane y Koelzer
  auto brune = [&](double ci) {  // Gill (1979)
    if (ci <= 0) return 0.0;
    const std::string e = d.op("curva");
    const double x = ci;
    double t = e == "gruesa" ? x * x / (.994701 * x * x + .006297 * x + .3e-5) : e == "fina" ? x * x * x / (1.02655 * x * x * x + .02621 * x * x - .133e-3 * x + .1e-5) : x / (.012 + 1.02 * x);
    return std::clamp(t, 0.0, 1.0);
  };
  double V = V0, masa = 0, util = NaN, mitad = NaN;
  std::vector<std::pair<int, double>> dep;
  auto& T = r.tabla("anios", "Año por año", {{"anio", "Año", ""}, {"v", "Capacidad que queda", "hm³"}, {"p", "Capacidad perdida", "%"}, {"te", "Sedimento atrapado", "%"}, {"d", "Depósito del año", "t"}, {"w", "Peso del depósito", "kg/m³"}});
  T.filas.push_back({0, V0, 0, 100 * brune(V0 / I), 0, NaN});
  const int N = d.ent("anios");
  const double lim = d.num("limite") / 100;
  double t50 = NaN, p50 = NaN;
  for (int y = 1; y <= std::max(N, 1000); y++) {
    const double te = brune(V / I), m = G * gf * std::pow(1 + cr, y - 1) * te;
    dep.push_back({y, m}), masa += m;
    // Peso medio del depósito tras T años (Miller, 1953)
    const double w = w1 + (y > 1 ? .4343 * k * (y / (y - 1.0) * std::log((double)y) - 1) : 0), vol = masa * 1000 / w / 1e6, V2 = std::max(0.0, V0 - vol);
    if (std::isnan(util) && V0 - V2 >= lim * V0) util = y - 1 + (V > V2 ? (V - (1 - lim) * V0) / (V - V2) : 0);
    if (std::isnan(mitad) && V2 <= .5 * V0) mitad = y;
    V = V2;
    if (y <= N) T.filas.push_back({(double)y, V, 100 * (1 - V / V0), 100 * te, m, w});
    if (y == N) t50 = V, p50 = 100 * (1 - V / V0);
    if (V <= 0 || (y >= N && !std::isnan(util))) {
      if (y < N) continue;
      break;
    }
  }
  r.da("perdida", "Capacidad perdida al final", "%", p50);
  r.da("queda", "Capacidad que queda", "hm³", t50);
  r.da("vida", "Años hasta perder el límite", "", util);
  r.da("atrapa", "Sedimento atrapado al empezar", "%", 100 * brune(V0 / I));
  r.da("relacion", "Capacidad entre entrada anual", "", V0 / I);
  r.da("peso", "Peso del depósito nuevo", "kg/m³", w1);
  r.graficos.push_back({"Capacidad que queda", "anios", "anio", "lineal", {{"v", "area"}, {"te", "linea2"}}});
  if (std::isnan(util)) r.avisa("nota", "En 1000 años no se llega al límite de pérdida.");
  if (V0 / I < .002) r.avisa("aviso", "El vaso es muy chico para el río: la curva de Brune casi no vale por debajo de 0.002.", "capacidad");
  r.avisa("aviso", "El sedimento que entra es el dato que más pesa. Si sale de una curva de gasto sólido, use también un valor alto y uno bajo.", "sedimento");
  r.paso("Sedimento atrapado", "TE = f(C/I), curva de Brune con la ecuación de Gill");
  r.paso("Peso del depósito", "W = W₁ + 0.4343·K·[T/(T − 1)·ln T − 1]", "W₁ = " + cifra(w1, 5) + " kg/m³; K = " + cifra(k, 4));
  return r;
}
}  // namespace

void inscribe_gestion(Registro& R) {
  std::vector<Vec> B, O, E;
  Azar g(6);
  Vec Q;
  for (int i = 0; i < 24; i++) {
    const double e = std::cos(2 * PI * (i % 12 - 1) / 12);
    const int D = dias_mes(2021 + i / 12, i % 12 + 1);
    B.push_back({(double)D, std::round(62 + 60 * e), std::round(34 + 24 * e), std::round(100 * (3.8 + 3.1 * std::cos(2 * PI * (i % 12 - 2) / 12))) / 100, NaN, std::round(100 + 12 * e)});
  }
  for (int i = 0; i < 12; i++) {
    const double e = std::cos(2 * PI * (i - 1.5) / 12);
    O.push_back({std::round(100 * (5.2 + 4.6 * e)) / 100, std::round(100 * (.6 + .4 * e)) / 100, .25, std::round(100 * (1.9 - .9 * std::cos(2 * PI * (i - 2) / 12))) / 100, .1, NaN});
  }
  for (int i = 0; i < 300; i++) {
    const double e = std::cos(2 * PI * (i % 12 - 1.5) / 12);
    E.push_back({(double)dias_mes(1990 + i / 12, i % 12 + 1), std::round(100 * std::max(.3, (4.4 + 4 * e) * (1 + .3 * g.n()))) / 100, std::round(100 * (3.1 - 1.1 * e)) / 100, .4, std::round(110 - 15 * e)});
  }
  for (int i = 0; i < 3650; i++) Q.push_back(std::round(1000 * (4.5 + 4 * std::cos(2 * PI * (i - 50) / 365.0)) * (1 + .25 * std::sin(i / 90.0)) * (1 + .1 * g.n())) / 1000);
  const Fuente MMC{"Vogel, R. M. y Stedinger, J. R. (1987). Generalized storage-reliability-yield relationships. J. Hydrol., 89, 303-327.", ""};
  auto falta = [](Entrada e) { return e.puede_faltar(); };
  R.inscribe({"hid.balance_cuenca", "Balance hídrico de la cuenca", M, "Régimen", "Compara lo que llueve con lo que se evapora y lo que sale por el río, mes a mes, y dice cuánto no cierra.", "P = ET + Q + T + ΔS",
              {numero("area", "Área de la cuenca", "km²", 375, .01, 1e7), tabla("meses", "Meses", {{"d", "Días", ""}, {"p", "Precipitación", "mm"}, {"e", "Evapotranspiración real", "mm"}, {"q", "Caudal medio", "m³/s"}, {"t", "Trasvases y usos que salen", "m³/s"}, {"etp", "ETP (opcional)", "mm"}}, B),
               falta(numero("almacenamiento", "Cambio medido de almacenamiento", "mm", 0, -5000, 5000).nota("Lagunas, nieve o acuífero, si lo midió.")), numero("w", "Parámetro w de Fu", "", 2.6, 1.05, 10).usual()},
              {"Todo el periodo tiene datos."}, {"La evapotranspiración real casi nunca se mide: suele salir de un modelo.", "En pocos años el almacenamiento no se puede despreciar."},
              {{"Budyko, M. I. (1974). Climate and Life. Academic Press, Nueva York.", ""}, {"Zhang, L., Hickel, K., Dawes, W. R., Chiew, F. H. S., Western, A. W. y Briggs, P. R. (2004). A rational function approach for estimating mean annual evapotranspiration. Water Resour. Res., 40, W02502.", "10.1029/2003WR002710"}}},
             balance);
  R.inscribe({"hid.caudal_ecologico", "Caudal ecológico", M, "Régimen", "Caudal que debe quedar en el río cada mes, con varios métodos hidrológicos a la vez.", "Qₑ = p·Q̄ₘ;  Q95;  Tennant;  7Q10",
              {entero("inicio", "Fecha del primer dato", "AAAAMMDD", 20100101, 15000101, 23001231), lista("caudales", "Caudal diario", "m³/s", Q, 0, 1e6), numero("parte_avenida", "Parte del caudal medio en meses húmedos", "%", 10, 0, 100).usual(), numero("parte_estiaje", "Parte del caudal medio en meses secos", "%", 15, 0, 100).usual(),
               [] { auto e = lista("humedos", "Meses húmedos", "", {}, 1, 12); e.ejemplo = nullptr; e.puede_faltar(); e.nota("Vacío: los meses que pasan del caudal medio anual."); return e; }()},
              {"El caudal es natural: sin represas ni tomas aguas arriba."}, {"Son métodos hidrológicos: no miran peces, profundidad ni calidad del agua.", "La norma vigente la define la ANA."},
              {{"Tennant, D. L. (1976). Instream flow regimens for fish, wildlife, recreation and related environmental resources. Fisheries, 1, 6-10.", ""}, {"Autoridad Nacional del Agua (2019). Resolución Jefatural 267-2019-ANA. Lima.", ""},
               {"Smakhtin, V. U. (2001). Low flow hydrology: a review. J. Hydrol., 240, 147-186.", "10.1016/S0022-1694(00)00340-1"}}},
             ecologico);
  R.inscribe({"hid.oferta_demanda", "Oferta y demanda de agua, con escenarios", M, "Régimen", "Reparte el agua de cada mes entre el caudal ecológico y las demandas, y prueba qué pasa si cambian.", "falta = máx(0, demanda − (oferta − Qₑ))",
              {tabla("meses", "De enero a diciembre", {{"o", "Oferta (por ejemplo Q75)", "m³/s"}, {"e", "Ecológico", "m³/s"}, {"p", "Poblacional", "m³/s"}, {"a", "Agraria", "m³/s"}, {"i", "Industrial", "m³/s"}, {"x", "Otra", "m³/s"}}, O),
               falta(tabla("escenarios", "Escenarios", {{"o", "Cambio de la oferta", "%"}, {"p", "Cambio de la demanda poblacional e industrial", "%"}, {"a", "Cambio del área de riego", "%"}, {"e", "Ahorro por riego más eficiente", "%"}}, {{-15, 20, 0, 0}, {-15, 20, 10, 0}, {-15, 20, 10, 25}}))},
              {"El agua que sobra en un mes no se guarda."}, {"Las demandas se atienden en el orden de la tabla."}, {{"Loucks, D. P. y van Beek, E. (2017). Water Resource Systems Planning and Management. Springer.", "10.1007/978-3-319-44234-1"}}},
             oferta);
  R.inscribe({"hid.reservorio", "Operación de un reservorio: balance, garantía y escenarios", M, "Embalses", "Simula el reservorio mes a mes con evaporación, infiltración y reglas; da la garantía, la capacidad que haría falta y compara escenarios.", "V₂ = V₁ + E − Qₑ − Ev − I − Q − rebose",
              {tabla("curva", "Curva del vaso", {{"z", "Cota", "m"}, {"a", "Área", "km²"}, {"v", "Volumen", "hm³"}}, {{3900, 0, 0}, {3905, .35, .7}, {3910, .9, 3.8}, {3915, 1.6, 10}, {3920, 2.4, 20}, {3925, 3.1, 33.7}, {3930, 3.9, 51}}),
               tabla("meses", "Serie mensual", {{"d", "Días", ""}, {"q", "Entrada", "m³/s"}, {"dem", "Demanda", "m³/s"}, {"eco", "Ecológico", "m³/s"}, {"ev", "Evaporación", "mm"}}, E), numero("capacidad", "Capacidad total", "hm³", 28, 1e-4, 1e6), numero("muerto", "Volumen muerto", "hm³", 2, 0, 1e6),
               numero("inicial", "Llenado al empezar", "%", 50, 0, 100), numero("infiltracion", "Infiltración al mes, del volumen", "%", .5, 0, 50), opcion("regla", "Regla", {{"normal", "Entregar todo lo que se pueda"}, {"raciona", "Racionar cuando baja el nivel"}}), numero("nivel_regla", "Racionar por debajo de", "% del volumen útil", 40, 1, 100).si("regla=raciona"),
               numero("entrega_minima", "Entrega con el reservorio vacío", "%", 50, 0, 100).si("regla=raciona"), numero("garantia", "Garantía que se busca", "% de los meses", 90, 50, 100).usual(),
               falta(tabla("escenarios", "Escenarios", {{"q", "Cambio de la entrada", "%"}, {"d", "Cambio de la demanda", "%"}, {"c", "Cambio de la capacidad", "%"}}, {{-15, 0, 0}, {-15, 15, 0}, {-15, 15, 25}}))},
              {"Las reglas se aplican igual en todos los años."}, {"La garantía vale para la serie dada, no para el futuro."},
              {MMC, {"Hashimoto, T., Stedinger, J. R. y Loucks, D. P. (1982). Reliability, resiliency and vulnerability criteria for water resource system performance evaluation. Water Resour. Res., 18, 14-20.", "10.1029/WR018i001p00014"}, {"McMahon, T. A. y Adeloye, A. J. (2005). Water Resources Yield. Water Resources Publications, Littleton.", ""}}},
             operacion);
  std::vector<Vec> AF;
  for (int i = 0; i < 24; i++) {
    const double q = std::exp(std::log(1.5) + (std::log(90) - std::log(1.5)) * i / 23);
    AF.push_back({std::round(q * 100) / 100, std::round(6 * std::pow(q, 1.2) * std::exp(.35 * g.n()))});
  }
  R.inscribe({"hid.gasto_solido", "Curva de gasto sólido y sedimento del año", M, "Erosión", "Relación entre el caudal y el sedimento en suspensión, con la corrección que casi siempre se olvida, y las toneladas de un año.", "Qₛ = F·a·Qᵇ",
              {tabla("aforos", "Aforos", {{"q", "Caudal", "m³/s"}, {"s", "Sedimento", ""}}, AF), opcion("dato", "El sedimento está en", {{"concentracion", "mg/L"}, {"gasto", "t/día"}}), opcion("correccion", "Corrección al volver de logaritmos", {{"duan", "Duan (no supone una distribución)"}, {"ferguson", "Ferguson (errores normales)"}, {"ninguna", "Ninguna"}}),
               [&] { auto e = lista("caudales", "Caudal diario (opcional)", "m³/s", Q, 0, 1e6); e.puede_faltar(); return e; }(), falta(numero("area", "Área de la cuenca (opcional)", "km²", 230, .01, 1e7))},
              {"La relación no cambia con los años."}, {"Solo cuenta el sedimento en suspensión.", "Las crecidas suelen traer más sedimento al subir que al bajar."},
              {{"Ferguson, R. I. (1986). River loads underestimated by rating curves. Water Resour. Res., 22, 74-76.", "10.1029/WR022i001p00074"}, {"Duan, N. (1983). Smearing estimate: a nonparametric retransformation method. J. Am. Stat. Assoc., 78, 605-610.", "10.1080/01621459.1983.10478017"}}},
             gasto_solido);
  R.inscribe({"hid.arrastre", "Arrastre de fondo", M, "Erosión", "Arena y grava que el río mueve por el fondo con cada caudal, con tres fórmulas.", "Φ = 8(μθ − 0.047)^1.5",
              {lista("caudales", "Caudales", "m³/s", {20, 40, 80, 120}, 0, 1e6), numero("ancho", "Ancho del cauce", "m", 25, .1, 5000), numero("pendiente", "Pendiente", "m/m", .006, 1e-6, .3), numero("n", "Rugosidad de Manning", "", .035, .008, .3).exige_origen(), numero("d50", "D50 del fondo", "mm", 18, .05, 1000).exige_origen(), numero("d90", "D90 del fondo", "mm", 60, .05, 2000).exige_origen(),
               numero("densidad", "Densidad del sedimento", "kg/m³", 2650, 1500, 5000).usual()},
              {"Cauce rectangular y ancho.", "El río tiene todo el sedimento que puede mover."}, {"Con acorazamiento el arrastre real es menor."},
              {{"Meyer-Peter, E. y Müller, R. (1948). Formulas for bed-load transport. Proc. 2nd Meeting IAHR, Estocolmo, 39-64.", ""}, {"Wong, M. y Parker, G. (2006). Reanalysis and correction of bed-load relation of Meyer-Peter and Müller using their own database. J. Hydraul. Eng., 132, 1159-1168.", "10.1061/(ASCE)0733-9429(2006)132:11(1159)"},
               {"van Rijn, L. C. (1984). Sediment transport, part I: bed load transport. J. Hydraul. Eng., 110, 1431-1456.", "10.1061/(ASCE)0733-9429(1984)110:10(1431)"}}},
             arrastre);
  R.inscribe({"hid.colmatacion", "Colmatación de un reservorio", M, "Erosión", "Cómo pierde capacidad un reservorio con los años por el sedimento que atrapa.", "V(T) = V₀ − ΣG·TE/W(T)",
              {numero("capacidad", "Capacidad inicial", "hm³", 28, 1e-4, 1e6), numero("entrada", "Agua que entra al año", "hm³/año", 140, 1e-3, 1e7), numero("sedimento", "Sedimento en suspensión que entra", "t/año", 180000, 0, 1e10).exige_origen(), numero("fondo", "Arrastre de fondo, además", "% del suspendido", 15, 0, 300).usual(), numero("crece", "Cambio anual del sedimento", "%", 0, -20, 20).usual(),
               numero("arcilla", "Arcilla", "%", 30, 0, 100), numero("limo", "Limo", "%", 45, 0, 100), opcion("operacion", "Cómo se opera", {{"lleno", "Casi siempre lleno"}, {"moderado", "Baja a medias"}, {"vacio", "Casi siempre vacío"}, {"rio", "Sedimento de lecho de río"}}),
               opcion("curva", "Curva de Brune", {{"media", "Media"}, {"gruesa", "Sedimento grueso"}, {"fina", "Sedimento fino"}}), entero("anios", "Años", "", 50, 1, 500), numero("limite", "Pérdida límite", "%", 50, 1, 99).usual()},
              {"El sedimento entra parejo cada año."}, {"No dice dónde se deposita.", "No vale para reservorios con purga de fondo."},
              {{"Brune, G. M. (1953). Trap efficiency of reservoirs. Trans. AGU, 34, 407-418.", "10.1029/TR034i003p00407"}, {"Gill, M. A. (1979). Sedimentation and useful life of reservoirs. J. Hydrol., 44, 89-95.", ""}, {"Strand, R. I. y Pemberton, E. L. (1982). Reservoir sedimentation. U. S. Bureau of Reclamation, Denver.", ""}, {"Miller, C. R. (1953). Determination of the unit weight of sediment for use in sediment volume computations. U. S. Bureau of Reclamation, Denver.", ""}}},
             colmatacion);
}
}  // namespace ys
