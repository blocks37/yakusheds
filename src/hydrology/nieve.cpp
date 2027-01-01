// YakuSheds · Nieve, glaciares, bofedales y siembra de agua.
#include "nieve.h"
#include "../core/registro.h"
#include "../meteorology/eto.h"
#include "hidro.h"
namespace ys {
SalidaNieve nieve(const Vec& P, const Vec& T, double z_ref, const std::vector<Franja>& f, const ParNieve& p) {
  const int n = P.size(), k = f.size();
  double A = 0;
  for (auto& q : f) A += q.a;
  SalidaNieve r{Vec(n, 0), Vec(n, 0), Vec(n, 0), {}};
  for (int j = 0; j < k; j++) {
    const double w = f[j].a / A, dt = p.grad_t * (f[j].z - z_ref) / 1000, fp = std::exp(p.grad_p / 100 * (f[j].z - z_ref) / 100);
    double G = 0, L = 0, e = 0, umbral = 0;
    Vec s(n);
    if (p.cemaneige) {
      double a = 0;
      for (int i = 0; i < n; i++) a += P[i] * fp * std::clamp(1 - (T[i] + dt + 1) / 4, 0.0, 1.0);
      umbral = .9 * a / n * 365.25;
    }
    for (int i = 0; i < n; i++) {
      const double t = T[i] + dt, q = P[i] * fp;
      double sol, m, sale;
      if (p.cemaneige) {
        sol = q * std::clamp(1 - (t + 1) / 4, 0.0, 1.0);
        G += sol;
        e = std::min(0.0, p.inercia * e + (1 - p.inercia) * t);
        const double pot = e == 0 && t > 0 ? std::min(G, p.k * t) : 0, c = umbral > 0 ? std::min(1.0, G / umbral) : 0;
        m = (.9 * c + .1) * pot;
        G -= m;
        sale = q - sol + m;
        r.cubierta[i] += w * (umbral > 0 ? std::min(1.0, G / umbral) : 0);
      } else {  // grados-día con agua retenida en la nieve (como en HBV)
        sol = t < p.t_nieve ? q : 0;
        G += sol;
        m = std::min(G, p.factor * std::max(0.0, t - p.t_fusion));
        const double hielo = std::min(L, p.recongela * p.factor * std::max(0.0, p.t_fusion - t));
        G += hielo - m;
        L += m - hielo + (q - sol);
        sale = std::max(0.0, L - .1 * G);
        L -= sale;
        r.cubierta[i] += w * (G > 0);
      }
      s[i] = G + L;
      r.agua[i] += w * sale, r.manto[i] += w * s[i];
      r.nevada += w * sol, r.fusion += w * m, r.lluvia += w * q;
    }
    r.por_franja.push_back(s);
  }
  return r;
}

namespace {
const char* M = "Hidrología";
std::vector<Franja> franjas(const Datos& d) {
  std::vector<Franja> f;
  for (auto& q : d.tabla("franjas")) {
    if (!(q[1] > 0) || std::isnan(q[0])) throw Error("dato", "Cada franja necesita altitud y un área mayor que cero.", "franjas");
    f.push_back({q[0], q[1]});
  }
  return f;
}

Resultado nieve_m(const Datos& d, Contexto&) {
  Resultado r;
  Vec P, T;
  for (auto& f : d.tabla("dias")) {
    if (std::isnan(f[1])) throw Error("dato", "Falta la temperatura del día " + std::to_string(T.size() + 1) + ".", "dias");
    P.push_back(std::isnan(f[0]) ? 0 : f[0]), T.push_back(f[1]);
  }
  ParNieve p;
  p.cemaneige = d.op("metodo") == "cemaneige";
  p.grad_t = d.num("grad_t"), p.grad_p = d.num("grad_p");
  if (p.cemaneige) p.inercia = d.num("ctg"), p.k = d.num("kf");
  else p.t_nieve = d.num("t_nieve"), p.t_fusion = d.num("t_fusion"), p.factor = d.num("factor"), p.recongela = d.num("recongela");
  auto f = franjas(d);
  auto s = nieve(P, T, d.num("z"), f, p);
  auto& Q = r.tabla("dias", "Día a día, media de la cuenca", {{"dia", "Día", ""}, {"p", "Precipitación medida", "mm"}, {"agua", "Lluvia y deshielo", "mm"}, {"manto", "Agua en la nieve", "mm"}, {"cub", "Parte cubierta", "%"}});
  double mx = 0, sa = 0, dias = 0;
  for (size_t i = 0; i < P.size(); i++) {
    Q.filas.push_back({i + 1.0, P[i], s.agua[i], s.manto[i], 100 * s.cubierta[i]});
    mx = std::max(mx, s.manto[i]), sa += s.agua[i], dias += s.manto[i] > 1;
  }
  r.da("agua", "Lluvia y deshielo", "mm", sa);
  r.da("nevada", "Nieve caída", "mm", s.nevada);
  r.da("fusion", "Nieve derretida", "mm", s.fusion);
  r.da("parte", "Nieve en la precipitación", "%", s.lluvia > 0 ? 100 * s.nevada / s.lluvia : 0);
  r.da("maximo", "Mayor agua en la nieve", "mm", mx);
  r.da("dias", "Días con nieve en el suelo", "", dias);
  r.da("cierre", "Error del balance", "mm", s.lluvia - sa - s.manto.back());
  auto& W = r.tabla("franjas", "Por franja", {{"z", "Altitud", "m"}, {"max", "Mayor agua en la nieve", "mm"}, {"dias", "Días con nieve", ""}});
  for (size_t j = 0; j < f.size(); j++) {
    double m = 0, c = 0;
    for (double v : s.por_franja[j]) m = std::max(m, v), c += v > 1;
    W.filas.push_back({f[j].z, m, c});
  }
  r.graficos.push_back({"Nieve en el suelo", "dias", "dia", "lineal", {{"manto", "area"}, {"agua", "barras2"}}});
  if (s.nevada < .02 * s.lluvia) r.avisa("nota", "Casi no nieva con estos datos.");
  r.avisa("aviso", "En los Andes tropicales el sol derrite más que el calor del aire: el factor grados-día cambia con la estación y pide calibrarse.");
  return r;
}

// ---------- Glaciar
Resultado glaciar(const Datos& d, Contexto&) {
  Resultado r;
  auto t = d.tabla("pasos");
  auto f = franjas(d);
  std::sort(f.begin(), f.end(), [](auto& a, auto& b) { return a.z < b.z; });
  const bool rad = d.op("metodo") == "radiacion";
  const double z = d.num("z"), gt = d.num("grad_t") / 1000, gp = d.num("grad_p") / 10000, tn = d.num("t_nieve"), sg = d.num("sigma"), fn = d.num("f_nieve"), fh = d.num("f_hielo");
  const double an = rad ? d.num("a_nieve") : 0, ah = rad ? d.num("a_hielo") : 0, fr = rad ? d.num("f_radiacion") : 0;
  double A = 0, anios = 0;
  for (auto& q : f) A += q.a;
  const size_t k = f.size();
  Vec nv(k, 0), bal(k, 0), acu(k, 0), abl(k, 0);
  auto grados = [&](double T, double D) {  // suma de grados-día positivos con temperatura que varía dentro del paso
    if (sg <= 0) return D * std::max(0.0, T);
    return D * (sg / std::sqrt(2 * PI) * std::exp(-T * T / (2 * sg * sg)) + T * normal_cdf(T / sg));
  };
  auto& Q = r.tabla("pasos", "Paso a paso", {{"i", "Paso", ""}, {"acu", "Nieve caída", "mm"}, {"abl", "Se derrite", "mm"}, {"bal", "Balance", "mm"}, {"q", "Caudal del glaciar", "m³/s"}});
  double tm = 0, hielo = 0;
  int i = 0;
  for (auto& w : t) {
    const double D = w[0];
    if (!(D > 0) || std::isnan(w[2])) throw Error("dato", "Cada paso necesita días y temperatura.", "pasos");
    if (rad && std::isnan(w[3])) throw Error("dato", "Con este método cada paso necesita la radiación solar.", "pasos");
    double sa = 0, sb = 0, ll = 0;
    for (size_t j = 0; j < k; j++) {
      const double T = w[2] + gt * (f[j].z - z), P = w[1] * std::max(0.0, 1 + gp * (f[j].z - z)), s = sg > 0 ? normal_cdf((tn - T) / sg) : T < tn ? 1.0 : 0.0, G = grados(T, D);
      nv[j] += P * s;
      auto pot = [&](double ft, double al) { return ft * G + (rad ? fr * (1 - al) * w[3] * D * (sg > 0 ? normal_cdf(T / sg) : T > 0 ? 1.0 : 0.0) : 0); };
      const double pn = pot(fn, an), mn = std::min(nv[j], pn), mh = pn > 0 ? (1 - mn / pn) * pot(fh, ah) : 0;
      nv[j] -= mn;
      acu[j] += P * s, abl[j] += mn + mh, bal[j] += P * s - mn - mh;
      sa += f[j].a / A * P * s, sb += f[j].a / A * (mn + mh), ll += f[j].a / A * P * (1 - s), hielo += f[j].a / A * mh;
    }
    anios += D / 365.25;
    tm += sb;
    Q.filas.push_back({++i + 0.0, sa, sb, sa - sb, (sb + ll) * A * 1000 / (D * 86400)});
  }
  double B = 0;
  auto& W = r.tabla("franjas", "Balance por altitud", {{"z", "Altitud", "m"}, {"area", "Área", "km²"}, {"acu", "Acumulación", "mm/año"}, {"abl", "Ablación", "mm/año"}, {"bal", "Balance", "mm/año"}});
  for (size_t j = 0; j < k; j++) {
    W.filas.push_back({f[j].z, f[j].a, acu[j] / anios, abl[j] / anios, bal[j] / anios});
    B += f[j].a / A * bal[j] / anios;
  }
  double ela = NaN;
  for (size_t j = 1; j < k; j++)
    if (bal[j - 1] < 0 && bal[j] >= 0) ela = f[j - 1].z + (f[j].z - f[j - 1].z) * -bal[j - 1] / (bal[j] - bal[j - 1]);
  double ac = 0;
  for (size_t j = 0; j < k; j++) ac += bal[j] > 0 ? f[j].a / A : 0;
  r.da("balance", "Balance de masa", "mm/año", B);
  r.da("ela", "Altitud de la línea de equilibrio", "m", ela);
  r.da("aar", "Parte del glaciar que gana masa", "%", 100 * ac);
  r.da("deshielo", "Agua de deshielo", "mm/año", tm / anios);
  r.da("hielo", "De ella, hielo que no vuelve", "mm/año", hielo / anios);
  r.da("caudal", "Caudal medio de deshielo", "m³/s", tm / anios * A * 1000 / (365.25 * 86400));
  const double c = d.num("c_volumen"), g = 1.375, V = c * std::pow(A, g);  // km³
  r.da("volumen", "Volumen del glaciar", "km³", V);
  r.da("volumen_agua", "Agua guardada", "hm³", V * 900);
  auto& Y = r.tabla("futuro", "Área si el balance se mantiene", {{"anio", "Años", ""}, {"area", "Área", "km²"}, {"v", "Volumen", "km³"}});
  double v = V, a = A;
  for (int y = 0; y <= d.ent("anios"); y++) {
    Y.filas.push_back({(double)y, a, v});
    v = std::max(0.0, v + B / 900 * a / 1000);
    a = std::pow(v / c, 1 / g);
  }
  r.da("area_final", "Área al final de los años pedidos", "km²", Y.filas.back()[1]);
  if (std::isnan(ela)) r.avisa("nota", B < 0 ? "Todo el glaciar pierde masa, o la línea de equilibrio queda fuera de las franjas." : "Ninguna franja pierde masa con estos datos.");
  r.avisa("aviso", "El volumen sale de una relación estadística entre muchos glaciares: para uno solo puede errar más de 30 %.", "c_volumen");
  r.graficos.push_back({"Balance por altitud", "franjas", "z", "lineal", {{"bal", "barras"}, {"acu", "linea"}, {"abl", "linea"}}});
  r.graficos.push_back({"Área si nada cambia", "futuro", "anio", "lineal", {{"area", "linea"}}});
  r.paso("Fusión", rad ? "M = F·T⁺ + Fr·(1 − α)·G" : "M = F·ΣT⁺, primero la nieve y después el hielo");
  r.paso("Volumen", "V = c·A^1.375", "V = " + cifra(V) + " km³");
  return r;
}

// ---------- Balance de energía de la nieve o el hielo
Resultado energia(const Datos& d, Contexto&) {
  Resultado r;
  constexpr double SB = 5.670374e-8, k = .41, Lv = 2.834e6, Lf = 3.337e5, cp = 1005, g = 9.80665;
  const double zm = d.num("z_medida"), z0 = d.num("rugosidad") / 1000, alt = d.num("z"), al0 = d.num("albedo"), eps = .98, h = d.num("paso") * 3600, gs = d.num("flujo_suelo");
  const double Pa = 101325 * std::pow((293 - .0065 * alt) / 293, 5.26), CN = std::pow(k / std::log(zm / z0), 2);
  const bool viejo = d.op("albedo_cambia") == "si";
  double W = d.num("swe"), dias = 0, sm = 0, ss = 0, sn = 0, sl = 0, sh = 0, se = 0, frio = 0;
  auto esat = [](double T) { return 610.94 * std::exp((T >= 0 ? 17.625 : 22.587) * T / (T + (T >= 0 ? 243.04 : 273.86))); };
  auto& Q = r.tabla("pasos", "Paso a paso", {{"i", "Paso", ""}, {"rn", "Radiación neta", "W/m²"}, {"h", "Calor del aire", "W/m²"}, {"le", "Sublimación y rocío", "W/m²"}, {"q", "Energía para derretir", "W/m²"}, {"m", "Se derrite", "mm"}, {"s", "Sublima", "mm"}, {"w", "Agua en la nieve", "mm"}, {"ts", "Temperatura de la superficie", "°C"}});
  int i = 0;
  for (auto& f : d.tabla("pasos")) {
    for (int j = 0; j < 4; j++)
      if (std::isnan(f[j])) throw Error("dato", "Falta temperatura, humedad, viento o radiación en el paso " + std::to_string(i + 1) + ".", "pasos");
    const double T = f[0], ea = esat(T) * f[1] / 100, u = std::max(f[2], .1), S = f[3], P = std::isnan(f[5]) ? 0 : f[5], K = T + 273.15;
    const double Li = !std::isnan(f[4]) ? f[4] : 1.24 * std::pow(ea / 100 / K, 1.0 / 7) * (1 + .22 * std::pow(d.num("nubes"), 2)) * SB * std::pow(K, 4), rho = Pa / (287.05 * K);
    const bool nieva = P > 0 && T < 1;
    if (nieva) W += P, dias = 0;
    else dias += h / 86400;
    const double al = viejo ? .5 + (al0 - .5) * std::exp(-dias / d.num("envejece")) : al0;
    struct F {
      double rn, h, le;
    };
    auto flujos = [&](double Ts) {
      const double Ri = g * zm * (T - Ts) / (K * u * u), C = CN * (Ri >= 0 ? std::pow(std::max(0.0, 1 - 5 * std::min(Ri, .2)), 2) : std::pow(1 - 16 * Ri, .75));
      return F{(1 - al) * S + eps * Li - eps * SB * std::pow(Ts + 273.15, 4), rho * cp * C * u * (T - Ts), rho * Lv * .622 / Pa * C * u * (ea - esat(Ts > -1e-9 ? -1e-9 : Ts))};
    };
    const double ll = nieva || T <= 0 ? 0 : 4186 * P / h * T;
    auto neto = [&](double Ts) {
      F q = flujos(Ts);
      return q.rn + q.h + q.le + ll + gs;
    };
    double Ts = 0, q = neto(0), m = 0;
    if (q < 0) {  // no alcanza: la superficie se enfría hasta quedar en equilibrio
      double lo = -5;
      while (neto(lo) < 0 && lo > -80) lo -= 5;
      Ts = neto(lo) >= 0 ? raiz(neto, lo, 0, 1e-9) : lo;
      frio = 2100 * std::min(W, d.num("capa")) * -Ts / Lf;  // frío que guarda la capa de arriba, en mm de agua
    } else if (W > 0) {
      m = q * h / Lf;
      const double c = std::min(frio, m);
      frio -= c, m = std::min(m - c, W);
    }
    F x = flujos(Ts);
    const double sub = W > 0 ? std::min(W - m, -x.le * h / Lv) : 0;
    W = std::max(0.0, W - m - sub);
    sm += m, ss += sub, sn += x.rn, sl += x.le, sh += x.h, se += std::max(0.0, q);
    Q.filas.push_back({++i + 0.0, x.rn, x.h, x.le, std::max(0.0, q), m, sub, W, Ts});
  }
  r.da("fusion", "Se derrite", "mm", sm);
  r.da("sublimacion", "Sublima", "mm", ss);
  r.da("queda", "Agua en la nieve al final", "mm", W);
  r.da("rn", "Radiación neta media", "W/m²", sn / i);
  r.da("h", "Calor del aire medio", "W/m²", sh / i);
  r.da("le", "Calor de sublimación medio", "W/m²", sl / i);
  r.graficos.push_back({"Energía en la superficie", "pasos", "i", "lineal", {{"rn", "linea"}, {"h", "linea"}, {"le", "linea"}}});
  r.graficos.push_back({"Fusión y sublimación", "pasos", "i", "lineal", {{"m", "barras"}, {"s", "linea"}, {"w", "linea2"}}});
  r.paso("Balance", "Qₘ = (1 − α)S + ε(L↓ − σTₛ⁴) + H + LE + Qₚ + G");
  r.paso("Turbulencia", "H = ρ·cₚ·C·u·(Tₐ − Tₛ), con C = [k/ln(z/z₀)]² corregido por el número de Richardson");
  r.avisa("aviso", "La rugosidad y el albedo mandan en el resultado: si no los midió, haga el cálculo con varios valores.", "rugosidad");
  return r;
}

// ---------- Bofedal
Resultado bofedal(const Datos& d, Contexto&) {
  Resultado r;
  const double A = d.num("area"), Ac = d.num("aporte"), C = d.num("c_aporte"), cap = d.num("profundidad") * 1000 * d.num("porosidad"), kc = d.num("kc"), qs = d.num("manantial"), K = d.num("k"), crit = .5;
  double S = cap * d.num("inicial") / 100, S0 = S, sp = 0, se = 0, si = 0, ss = 0, sr = 0, sg = 0;
  auto& T = r.tabla("pasos", "Paso a paso", {{"i", "Paso", ""}, {"entra", "Entra", "mm"}, {"et", "Evapotranspiración", "mm"}, {"s", "Agua guardada", "mm"}, {"base", "Sale despacio", "mm"}, {"reb", "Rebosa", "mm"}, {"q", "Caudal que sale", "L/s"}});
  int i = 0;
  Vec ent, sal;
  for (auto& f : d.tabla("pasos")) {
    const double D = f[0], P = f[1], E = f[2];
    if (!(D > 0) || std::isnan(P) || std::isnan(E)) throw Error("dato", "Cada paso necesita días, lluvia y ETP.", "pasos");
    const double in = P * (1 + C * Ac / A), man = qs * 86.4 * D / (A * 10000) * 1000;  // L/s a mm sobre el bofedal
    double et = 0, base = 0, reb = 0;
    const int n = std::max(1, (int)std::ceil(D));
    for (int j = 0; j < n; j++) {  // paso de un día o menos
      const double h = D / n;
      S += (in + man) / n;
      if (S > cap) reb += S - cap, S = cap;
      const double e = std::min(S, kc * E / n * std::min(1.0, S / (crit * cap)));
      S -= e, et += e;
      const double b = S * (1 - std::exp(-h / K));
      S -= b, base += b;
    }
    const double q = (base + reb) * A * 10 / (D * 86.4);
    T.filas.push_back({++i + 0.0, in + man, et, S, base, reb, q});
    ent.push_back((in + man) / D), sal.push_back((base + reb) / D);
    sp += P, si += in - P, sg += man, se += et, ss += base, sr += reb;
  }
  r.da("sale", "Sale despacio", "mm", ss);
  r.da("rebosa", "Rebosa", "mm", sr);
  r.da("et", "Evapotranspiración", "mm", se);
  r.da("guardada", "Agua guardada al final", "mm", S);
  r.da("volumen", "Agua que puede guardar", "m³", cap * A * 10);
  r.da("reparte", "Variación del caudal que sale entre la del que entra", "", desviacion(sal) / media(sal) / (desviacion(ent) / media(ent)));
  r.da("cierre", "Error del balance", "mm", sp + si + sg - se - ss - sr - (S - S0));
  r.principal = "reparte";
  r.avisa("grave", "Método experimental: no hay un cálculo aceptado para bofedales. Es un balance de agua con un embalse que se vacía despacio. Compruébelo con niveles medidos en piezómetros antes de usarlo en un estudio.");
  r.graficos.push_back({"Agua guardada y caudal que sale", "pasos", "i", "lineal", {{"s", "area"}, {"q", "linea2"}}});
  r.paso("Balance", "S₂ = S₁ + P + aportes − ETP·Kc·f(S) − S(1 − e^(−Δt/k)) − rebose");
  return r;
}

// ---------- Qochas y zanjas de infiltración
Resultado qocha(const Datos& d, Contexto&) {
  Resultado r;
  const bool zanja = d.op("obra") == "zanja";
  const double Ac = d.num("aporte") * 1e4, nc = d.num("nc"), inf = d.num("infiltracion") / 1000, uso = d.num("uso");
  double Vm, Am = 0, H = 0, ex = 1, b = 0, L = 0, z = 0;
  if (zanja) {
    b = d.num("ancho"), H = d.num("alto"), z = d.num("talud"), L = d.num("largo");
    Vm = (b + z * H) * H * L;
  } else {
    Am = d.num("espejo") * 1e4, H = d.num("hondura"), ex = d.num("forma");
    Vm = Am * H / (ex + 1);  // A = Am·(h/H)^ex
  }
  auto nivel = [&](double V) { return V <= 0 ? 0 : zanja ? (z > 0 ? (-b + std::sqrt(b * b + 4 * z * V / L)) / (2 * z) : V / (b * L)) : H * std::pow(V / Vm, 1 / (ex + 1)); };
  auto espejo = [&](double h) { return h <= 0 ? 0 : zanja ? (b + 2 * z * h) * L : Am * std::pow(h / H, ex); };
  auto mojado = [&](double h) { return h <= 0 ? 0 : zanja ? (b + 2 * h * std::sqrt(1 + z * z)) * L : espejo(h); };
  auto& T = r.tabla("dias", "Día a día", {{"dia", "Día", ""}, {"entra", "Entra", "m³"}, {"inf", "Infiltra", "m³"}, {"eva", "Evapora", "m³"}, {"reb", "Rebosa", "m³"}, {"v", "Volumen", "m³"}, {"h", "Nivel", "m"}});
  double V = 0, se = 0, si = 0, sv = 0, sr = 0, su = 0, con = 0, lleno = 0;
  int n = 0;
  for (auto& f : d.tabla("dias")) {
    const double P = std::isnan(f[0]) ? 0 : f[0], E = std::isnan(f[1]) ? 0 : f[1];
    const double Atot = zanja ? (b + 2 * z * H) * L : Am;
    const double ent = lamina_nc(P, nc, .2) / 1000 * std::max(0.0, Ac - Atot) + P / 1000 * Atot;
    V += ent;
    double reb = std::max(0.0, V - Vm), di = 0, dv = 0, du = 0;
    V -= reb;
    lleno += reb > 0;
    for (int j = 0; j < 24 && V > 0; j++) {
      const double h = nivel(V);
      double a = inf * mojado(h) / 24, e = E / 1000 * espejo(h) / 24, u = uso / 24, s = a + e + u, k = s > V ? V / s : 1;
      di += a * k, dv += e * k, du += u * k;
      V = std::max(0.0, V - s * k);
    }
    con += V > .01 * Vm;
    T.filas.push_back({++n + 0.0, ent, di, dv, reb, V, nivel(V)});
    se += ent, si += di, sv += dv, sr += reb, su += du;
  }
  r.da("infiltrado", "Agua sembrada en el suelo", "m³", si);
  r.da("capacidad", "Capacidad", "m³", Vm);
  r.da("entra", "Agua que entra", "m³", se);
  r.da("evapora", "Se evapora", "m³", sv);
  r.da("rebosa", "Rebosa", "m³", sr);
  if (uso > 0) r.da("usada", "Agua usada", "m³", su);
  r.da("eficiencia", "Parte de lo que entra que se infiltra", "%", se > 0 ? 100 * si / se : 0);
  r.da("llenados", "Veces que se llena, en capacidades", "", se > 0 ? (se - sr) / Vm : 0);
  r.da("dias_agua", "Días con agua", "", con);
  r.da("queda", "Queda al final", "m³", V);
  if (sr > .5 * se) r.avisa("aviso", "Rebosa más de la mitad del agua: la obra es chica para el área que le aporta.", "aporte");
  r.avisa("nota", "El agua que se infiltra no es toda recarga: una parte la usan las plantas y otra vuelve al río aguas abajo. Para saberlo hacen falta manantiales aforados.");
  r.graficos.push_back({"Volumen guardado", "dias", "dia", "lineal", {{"v", "area"}, {"entra", "barras2"}}});
  r.paso("Balance", "V₂ = V₁ + E·A + P·Aₑ − f·Aₘ − E₀·Aₑ − rebose", zanja ? "sección trapecial" : "A = Am·(h/H)^p");
  return r;
}
}  // namespace

void inscribe_nieve(Registro& R) {
  std::vector<Vec> D, G, E, B, Q;
  Azar g(4);
  for (int i = 0; i < 730; i++) {
    const double e = std::cos(2 * PI * (i - 20) / 365.0);
    D.push_back({g.u() < .3 + .25 * e ? std::round(10 * -std::log(g.u()) * (5 + 3 * e)) / 10 : 0, std::round(10 * (4 + 2 * e + 1.5 * g.n())) / 10});
  }
  for (int i = 0; i < 36; i++) {
    const double e = std::cos(2 * PI * (i % 12 - 1) / 12);
    G.push_back({30.4, std::round(75 + 70 * e), std::round(10 * (1.6 + .7 * e)) / 10, std::round(230 + 15 * e)});
  }
  for (int i = 0; i < 72; i++) {
    const double s = std::max(0.0, std::sin(PI * (i % 24 - 6) / 12));
    E.push_back({std::round(10 * (-1 + 4 * s)) / 10, std::round(70 - 20 * s), std::round(10 * (1.5 + 2.5 * s)) / 10, std::round(950 * s), NaN, 0});
  }
  for (int i = 0; i < 36; i++) {
    const double e = std::cos(2 * PI * (i % 12 - 1) / 12);
    B.push_back({30.4, std::round(70 + 66 * e), std::round(105 + 12 * std::cos(2 * PI * (i % 12 - 10) / 12))});
  }
  for (int i = 0; i < 365; i++) Q.push_back({i < 120 && i % 4 == 1 ? 12.0 + i % 17 : 0, 3.6});
  const auto franja = [](std::vector<Vec> e, const char* u) { return tabla("franjas", "Franjas de altitud", {{"z", "Altitud media", "m"}, {"a", "Área", u}}, e); };
  const Entrada GT = numero("grad_t", "Cambio de temperatura con la altura", "°C/km", -6.5, -10, 2).usual();
  const Fuente HOCK{"Hock, R. (2003). Temperature index melt modelling in mountain areas. J. Hydrol., 282, 104-115.", "10.1016/S0022-1694(03)00257-9"};
  R.inscribe({"hid.nieve", "Nieve por grados-día o CemaNeige", M, "Nieve", "Separa la lluvia de la nieve por franjas de altitud, guarda la nieve y la derrite con el calor. El agua que da sirve de entrada a un modelo.", "M = F·(T − T₀)⁺",
              {tabla("dias", "Cada día", {{"p", "Precipitación", "mm"}, {"t", "Temperatura media", "°C"}}, D), numero("z", "Altitud de la estación", "m", 4400, 0, 7000), franja({{4500, 30}, {4800, 45}, {5100, 20}, {5400, 5}}, "km²"),
               opcion("metodo", "Método", {{"grados", "Grados-día"}, {"cemaneige", "CemaNeige"}}), numero("t_nieve", "Nieva por debajo de", "°C", 1, -3, 5).si("metodo=grados"), numero("t_fusion", "Se derrite por encima de", "°C", 0, -3, 5).si("metodo=grados"),
               numero("factor", "Factor grados-día", "mm/°C/día", 5, .5, 20).si("metodo=grados").exige_origen(), numero("recongela", "Parte que se vuelve a helar", "", .05, 0, .5).si("metodo=grados").usual(), numero("ctg", "Inercia del calor de la nieve, CTG", "", .3, 0, 1).si("metodo=cemaneige"),
               numero("kf", "Factor de fusión, Kf", "mm/°C/día", 4, .5, 20).si("metodo=cemaneige").exige_origen(), GT, numero("grad_p", "Cambio de precipitación con la altura", "%/100 m", 4, -10, 30).usual()},
              {"La temperatura baja en línea recta con la altura."}, {"El factor cambia con la estación y con la nieve vieja.", "No cuenta la sublimación, que en los Andes secos es grande."},
              {HOCK, {"Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187.", "10.1016/j.jhydrol.2014.04.058"}}},
             nieve_m);
  R.inscribe({"hid.glaciar", "Balance de masa de un glaciar", M, "Nieve", "Lo que gana y pierde un glaciar en cada franja de altitud, el agua que da y cómo cambiaría su área.", "b = C − A;  A = F·ΣT⁺ + Fr(1 − α)G",
              {tabla("pasos", "Meses o días", {{"d", "Días", ""}, {"p", "Precipitación", "mm"}, {"t", "Temperatura media", "°C"}, {"g", "Radiación solar (opcional)", "W/m²"}}, G), numero("z", "Altitud de la estación", "m", 4800, 0, 7000), franja({{4900, .4}, {5000, .8}, {5100, 1.2}, {5200, 1.1}, {5300, .9}, {5400, .5}, {5500, .2}}, "km²"),
               opcion("metodo", "Fusión", {{"temperatura", "Con la temperatura"}, {"radiacion", "Con la temperatura y el sol"}}), numero("f_nieve", "Factor de la nieve", "mm/°C/día", 5, 0, 20).exige_origen(), numero("f_hielo", "Factor del hielo", "mm/°C/día", 8, 0, 30).exige_origen(),
               numero("f_radiacion", "Factor de radiación", "mm/día por W/m²", .02, 0, .3).si("metodo=radiacion").exige_origen(), numero("a_nieve", "Albedo de la nieve", "", .75, .3, .95).si("metodo=radiacion"), numero("a_hielo", "Albedo del hielo", "", .35, .1, .7).si("metodo=radiacion"),
               numero("t_nieve", "Nieva por debajo de", "°C", 1, -3, 5).usual(), numero("sigma", "Variación diaria de la temperatura", "°C", 1.5, 0, 8).nota("Ponga 0 si los datos son diarios."), GT, numero("grad_p", "Cambio de precipitación con la altura", "%/100 m", 3, -10, 30).usual(),
               numero("c_volumen", "Coeficiente volumen-área", "", .034, .01, .1).usual(), entero("anios", "Años hacia adelante", "", 30, 1, 200).usual()},
              {"El hielo se derrite cuando ya no queda nieve del paso.", "El futuro supone que el clima no cambia."}, {"No ve la nieve que trae el viento ni los aludes.", "En los Andes tropicales la fusión depende más del sol y del albedo: use la opción con radiación si tiene el dato."},
              {HOCK, {"Pellicciotti, F., Brock, B., Strasser, U., Burlando, P., Funk, M. y Corripio, J. (2005). An enhanced temperature-index glacier melt model including the shortwave radiation balance. J. Glaciol., 51, 573-587.", "10.3189/172756505781829124"},
               {"Calov, R. y Greve, R. (2005). A semi-analytical solution for the positive degree-day model with stochastic temperature variations. J. Glaciol., 51, 173-175.", "10.3189/172756505781829601"},
               {"Bahr, D. B., Meier, M. F. y Peckham, S. D. (1997). The physical basis of glacier volume-area scaling. J. Geophys. Res., 102, 20355-20362.", "10.1029/97JB01696"}}},
             glaciar);
  R.inscribe({"hid.nieve_energia", "Balance de energía de la nieve o el hielo", M, "Nieve", "Fusión y sublimación en un punto con la radiación, el viento, la humedad y la temperatura.", "Qₘ = (1 − α)S + ε(L↓ − σTₛ⁴) + H + LE + Qₚ + G",
              {tabla("pasos", "Datos de cada paso", {{"t", "Temperatura", "°C"}, {"hr", "Humedad", "%"}, {"u", "Viento", "m/s"}, {"s", "Radiación solar", "W/m²"}, {"l", "Radiación del cielo (opcional)", "W/m²"}, {"p", "Precipitación", "mm"}}, E), numero("paso", "Duración del paso", "h", 1, .1, 24),
               numero("z", "Altitud", "m", 5000, 0, 7000), numero("swe", "Agua en la nieve al empezar", "mm", 250, 0, 1e5), numero("albedo", "Albedo", "", .8, .1, .95).exige_origen(), opcion("albedo_cambia", "El albedo baja con los días", {{"no", "No"}, {"si", "Sí"}}),
               numero("envejece", "Días en que envejece", "", 5, .5, 50).si("albedo_cambia=si"), numero("rugosidad", "Rugosidad de la superficie", "mm", 1, .01, 100).exige_origen(), numero("z_medida", "Altura de los sensores", "m", 2, .5, 20).usual(), numero("nubes", "Parte del cielo con nubes", "", .3, 0, 1).nota("Solo se usa si falta la radiación del cielo."),
               numero("flujo_suelo", "Calor desde el suelo", "W/m²", 0, -20, 20).usual(), numero("capa", "Agua de la capa que se enfría de noche", "mm", 30, 0, 500).usual()},
              {"La superficie está a 0 °C o en equilibrio con el aire.", "Los mismos coeficientes para el calor y la humedad."}, {"Es para un punto con estación, no para toda la cuenca."},
              {{"Oke, T. R. (1987). Boundary Layer Climates, 2.ª ed. Routledge, Londres.", ""}, {"Hock, R. (2005). Glacier melt: a review of processes and their modelling. Prog. Phys. Geogr., 29, 362-391.", "10.1191/0309133305pp453ra"},
               {"Brutsaert, W. (1975). On a derivable formula for long-wave radiation from clear skies. Water Resour. Res., 11, 742-744.", "10.1029/WR011i005p00742"}}},
             energia);
  R.inscribe({"hid.bofedal", "Balance de agua de un bofedal o humedal", M, "Nieve", "Cuánta agua guarda un bofedal y cuánto empareja el caudal que sale.", "dS/dt = entradas − ET − S/k",
              {tabla("pasos", "Meses o días", {{"d", "Días", ""}, {"p", "Lluvia", "mm"}, {"e", "ETP", "mm"}}, B), numero("area", "Área del bofedal", "ha", 40, .01, 1e5), numero("aporte", "Área que le aporta", "ha", 350, 0, 1e6), numero("c_aporte", "Coeficiente de escorrentía de esa área", "", .3, 0, 1), numero("manantial", "Manantiales que entran", "L/s", 4, 0, 1e5),
               numero("profundidad", "Profundidad de la turba", "m", 1.2, .05, 20), numero("porosidad", "Porosidad que drena", "", .35, .01, .9).exige_origen(), numero("k", "Constante de vaciado k", "días", 60, 1, 2000).exige_origen(), numero("kc", "Kc de la vegetación", "", 1, .3, 1.5), numero("inicial", "Llenado al empezar", "%", 60, 0, 100)},
              {"El bofedal es un solo embalse que se vacía en proporción a lo que guarda."}, {"Experimental: no hay método aceptado."},
              {{"Maillet, E. (1905). Essais d'hydraulique souterraine et fluviale. Hermann, París.", ""}, {"Acreman, M. y Holden, J. (2013). How wetlands affect floods. Wetlands, 33, 773-786.", "10.1007/s13157-013-0473-2"}}},
             bofedal);
  R.inscribe({"hid.qocha", "Siembra de agua: qochas y zanjas de infiltración", M, "Nieve", "Agua que una qocha o una zanja recoge, guarda e infiltra en el año.", "ΔV = escorrentía + lluvia − infiltración − evaporación − rebose",
              {tabla("dias", "Cada día", {{"p", "Lluvia", "mm"}, {"e", "Evaporación", "mm"}}, Q), opcion("obra", "Obra", {{"qocha", "Qocha o vaso natural"}, {"zanja", "Zanjas de infiltración"}}), numero("aporte", "Área que le aporta, con la obra", "ha", 12, .001, 1e5), numero("nc", "Número de curva de esa área", "", 80, 30, 100).exige_origen(),
               numero("infiltracion", "Velocidad de infiltración", "mm/día", 12, 0, 5000).exige_origen(), numero("espejo", "Espejo de agua lleno", "ha", .6, .001, 1e4).si("obra=qocha"), numero("hondura", "Hondura máxima", "m", 1.8, .1, 50).si("obra=qocha"),
               numero("forma", "Forma del vaso", "", 1, 0, 3).si("obra=qocha").nota("0, paredes rectas; 1, vaso redondeado; 2, cono."), numero("largo", "Largo total de zanjas", "m", 1200, 1, 1e6).si("obra=zanja"), numero("ancho", "Ancho del fondo", "m", .4, .1, 5).si("obra=zanja"),
               numero("alto", "Hondura de la zanja", "m", .4, .1, 3).si("obra=zanja"), numero("talud", "Talud, horizontal por 1 vertical", "", .25, 0, 3).si("obra=zanja"), numero("uso", "Agua que se saca", "m³/día", 0, 0, 1e6).usual()},
              {"La infiltración es la misma todo el año."}, {"La velocidad de infiltración baja con los años por el sedimento."},
              {{"USDA-SCS (1985). National Engineering Handbook, sección 4: Hydrology. Washington.", ""}, {"Ochoa-Tocachi, B. F., Bardales, J. D., Antiporta, J. y otros (2019). Potential contributions of pre-Inca infiltration infrastructure to Andean water security. Nature Sustainability, 2, 584-593.", "10.1038/s41893-019-0307-1"}}},
             qocha);
}
}  // namespace ys
