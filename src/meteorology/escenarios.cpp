// YakuSheds · Satélite contra estaciones, corrección de sesgo, cambio climático, El Niño y sequía de la lluvia al río.
#include <set>
#include "../core/apoyo.h"
#include "../data/fechas.h"
#include "../statistics/distribuciones.h"
namespace ys {
namespace {
const std::string M = "Meteorología";
const Fuente KLING{"Kling, H., Fuchs, M. y Paulin, M. (2012). Runoff conditions in the upper Danube basin under an ensemble of climate change scenarios. J. Hydrol., 424-425, 264-277.", "10.1016/j.jhydrol.2012.01.011"};
struct Lluvias {
  double kge, r, beta, gamma, rmse, pbias;
};
Lluvias kling(const Vec& o, const Vec& s) {
  const double mo = media(o), ms = media(s), r = correlacion(o, s), b = ms / mo, g = (desviacion(s) / ms) / (desviacion(o) / mo);
  double e = 0;
  for (size_t i = 0; i < o.size(); i++) e += std::pow(s[i] - o[i], 2);
  return {1 - std::sqrt((r - 1) * (r - 1) + (b - 1) * (b - 1) + (g - 1) * (g - 1)), r, b, g, std::sqrt(e / o.size()), 100 * (ms - mo) / mo};
}
// ---------- Producto de satélite o rejilla contra la estación
Resultado satelite(const Datos& d, Contexto&) {
  Resultado r;
  Vec o, s;
  int h = 0;
  for (auto& f : d.tabla("pares"))
    if (std::isnan(f[0]) || std::isnan(f[1])) h++;
    else {
      if (f[0] < 0 || f[1] < 0) throw Error("dato", "Hay una lluvia negativa.", "pares");
      o.push_back(f[0]), s.push_back(f[1]);
    }
  if (o.size() < 20) throw Error("pocos_datos", "Hacen falta al menos 20 días con los dos datos.", "pares");
  if (!(media(o) > 0 && media(s) > 0)) throw Error("dato", "Una de las dos series no tiene lluvia.", "pares");
  if (h) r.avisa("nota", "No entran " + std::to_string(h) + " días sin alguno de los dos datos.", "pares");
  const Lluvias k = kling(o, s);
  double ma = 0;
  for (size_t i = 0; i < o.size(); i++) ma += std::fabs(s[i] - o[i]) / o.size();
  auto& T = r.tabla("umbrales", "Acierto según la lluvia", {{"u", "Umbral", "mm"}, {"a", "Aciertos", "días"}, {"f", "Falsas alarmas", "días"}, {"p", "Perdidos", "días"}, {"pod", "Detecta, POD", ""}, {"far", "Falsa alarma, FAR", ""}, {"csi", "Éxito, CSI", ""}, {"b", "Frecuencia", ""}});
  auto cuenta = [&](double u) {
    double a = 0, f = 0, p = 0;
    for (size_t i = 0; i < o.size(); i++) a += o[i] >= u && s[i] >= u, f += o[i] < u && s[i] >= u, p += o[i] >= u && s[i] < u;
    return Vec{u, a, f, p, a + p > 0 ? a / (a + p) : NaN, a + f > 0 ? f / (a + f) : NaN, a + f + p > 0 ? a / (a + f + p) : NaN, a + p > 0 ? (a + f) / (a + p) : NaN};
  };
  const Vec q = cuenta(d.num("umbral"));
  std::set<double> U{.1, 1, 2, 5, 10, 20, d.num("umbral")};
  for (double u : U) T.filas.push_back(cuenta(u));
  r.da("kge", "KGE de 2012", "", k.kge);
  r.da("r", "Correlación de Pearson", "", k.r);
  r.da("beta", "Razón de medias β", "", k.beta);
  r.da("gamma", "Razón de variaciones γ", "", k.gamma);
  r.da("pbias", "Sesgo", "%", k.pbias);
  r.da("rmse", "RMSE", "mm", k.rmse);
  r.da("mae", "Error absoluto medio", "mm", ma);
  r.da("pod", "Detecta los días de lluvia, POD", "", q[4]);
  r.da("far", "Falsas alarmas, FAR", "", q[5]);
  r.da("csi", "Índice de éxito, CSI", "", q[6]);
  r.da("n", "Días comparados", "", o.size());
  if (k.kge < 1 - std::sqrt(2.)) r.avisa("grave", "El KGE es peor que usar el promedio de la estación: el producto no sirve así en este lugar.", "pares");
  else if (std::fabs(k.pbias) > 20) r.avisa("aviso", "El producto " + std::string(k.pbias > 0 ? "da de más" : "da de menos") + " un " + cifra(std::fabs(k.pbias), 3) + " %. Corrija el sesgo antes de usarlo.", "pares");
  r.avisa("nota", "Si la estación entró en la construcción del producto, como pasa con PISCO y las del SENAMHI, el acierto sale mejor de lo que es lejos de ella.");
  auto& P = r.tabla("pares", "Estación y producto", {{"o", "Estación", "mm"}, {"s", "Producto", "mm"}, {"u", "Iguales", "mm"}});
  for (size_t i = 0; i < o.size(); i++) P.filas.push_back({o[i], s[i], o[i]});
  r.paso("KGE", "1 − √[(r − 1)² + (β − 1)² + (γ − 1)²], con γ = (σs/μs)/(σo/μo)");
  r.paso("Días de lluvia", "POD = A/(A + P);  FAR = F/(A + F);  CSI = A/(A + F + P)");
  r.graficos.push_back({"Estación y producto", "pares", "o", "lineal", {{"s", "puntos"}, {"u", "linea"}}, {}, {}, "Producto"});
  r.graficos.push_back({"Acierto según la lluvia", "umbrales", "u", "log", {{"pod", "linea"}, {"far", "linea"}, {"csi", "linea"}}});
  return r;
}

// ---------- Corrección de sesgo
double cuantil_en(const Vec& s, double p) {  // s ordenada; posiciones (i + 0.5)/n
  const double q = p * s.size() - .5;
  if (q <= 0) return s.front();
  if (q >= s.size() - 1.) return s.back();
  return s[(size_t)q] + (q - std::floor(q)) * (s[(size_t)q + 1] - s[(size_t)q]);
}
double prob_en(const Vec& s, double x) {
  const auto a = std::lower_bound(s.begin(), s.end(), x), b = std::upper_bound(s.begin(), s.end(), x);
  const double n = s.size();
  if (a != b) return ((a - s.begin()) + (b - s.begin())) / 2. / n;
  if (a == s.begin()) return .5 / n;
  if (a == s.end()) return 1 - .5 / n;
  return ((a - s.begin()) - .5 + (x - *(a - 1)) / (*a - *(a - 1))) / n;
}
struct Ajuste {  // lo que se aprende de un mes
  bool lluvia = true;
  Vec o, m, f;  // ordenadas: estación, modelo y futuro del modelo
  double mo = 0, mm = 0, so = 0, sm = 0, a = 1, b = 1, corte = 0;
  Vec go, gm;  // gamma de los días con lluvia
};
Ajuste aprende(Vec o, Vec m, Vec f, bool lluvia) {
  Ajuste A;
  A.lluvia = lluvia;
  A.mo = media(o), A.mm = media(m), A.so = desviacion(o), A.sm = desviacion(m);
  std::sort(o.begin(), o.end()), std::sort(m.begin(), m.end()), std::sort(f.begin(), f.end());
  A.o = o, A.m = m, A.f = f;
  if (!lluvia) return A;
  // Potencia a·x^b que iguala la media y el coeficiente de variación (Leander y Buishand, 2007)
  if (A.mo > 0 && A.mm > 0) {
    auto cv = [&](double b) {
      Vec q;
      for (double x : m) q.push_back(std::pow(x, b));
      return desviacion(q) / media(q);
    };
    const double c = A.so / A.mo;
    if (cv(.1) < c && cv(5) > c) A.b = raiz([&](double b) { return cv(b) - c; }, .1, 5, 1e-12);
    Vec q;
    for (double x : m) q.push_back(std::pow(x, A.b));
    A.a = A.mo / media(q);
  }
  // Días de lluvia: el corte que deja en el modelo la misma parte de días con lluvia que en la estación
  const double um = .1;
  Vec ho, hm;
  for (double x : o)
    if (x >= um) ho.push_back(x);
  const size_t k = ho.size();
  A.corte = k == 0 ? INF : k >= m.size() ? 0 : std::max(0.0, (m[m.size() - k] + m[m.size() - k - 1]) / 2);
  for (double x : m)
    if (x > A.corte) hm.push_back(x);
  auto gam = [](const Vec& h) { return h.size() >= 8 && desviacion(h) > 0 ? distribucion("gamma").ajusta("momentos_l", h) : Vec{}; };
  A.go = gam(ho), A.gm = gam(hm);
  return A;
}
const char* const MET_S[] = {"escala", "variancia", "cuantiles", "gamma", "qdm"};
const char* const NOM_S[] = {"Escala lineal", "Media y variancia", "Cuantiles empíricos", "Cuantiles de gamma", "QDM, guarda el cambio"};
double corrige(const Ajuste& A, int k, double x) {
  if (std::isnan(x)) return NaN;
  if (k == 0) return A.lluvia ? (A.mm > 0 ? x * A.mo / A.mm : x) : x + A.mo - A.mm;
  if (k == 1) return A.lluvia ? A.a * std::pow(x, A.b) : A.mo + (x - A.mm) * (A.sm > 0 ? A.so / A.sm : 1);
  if (k == 2) {
    if (x > A.m.back()) return A.lluvia ? (A.m.back() > 0 ? x * A.o.back() / A.m.back() : x) : x + A.o.back() - A.m.back();
    if (x < A.m.front()) return A.lluvia ? 0 : x + A.o.front() - A.m.front();
    return cuantil_en(A.o, prob_en(A.m, x));
  }
  if (k == 3) {
    if (!A.lluvia) return corrige(A, 1, x);
    if (x <= A.corte) return 0;
    if (A.go.empty() || A.gm.empty()) return corrige(A, 0, x);
    const Distribucion& G = distribucion("gamma");
    return G.cuantil(std::clamp(G.cdf(x, A.gm), 1e-9, 1 - 1e-7), A.go);
  }
  const double t = prob_en(A.f, x), m = cuantil_en(A.m, t), o = cuantil_en(A.o, t);
  return A.lluvia ? (m > 0 ? o * x / m : o) : o + x - m;
}
Resultado sesgo(const Datos& d, Contexto&) {
  Resultado r;
  const bool ll = d.op("variable") == "lluvia", pm = d.op("por_mes") == "si";
  const int ini = d.ent("inicio");
  if (!fecha_valida(ini)) throw Error("dato", "La fecha de inicio no existe. Escríbala como AAAAMMDD.", "inicio");
  const Vec O = d.lista("estacion"), X = d.lista("modelo");
  if (O.size() != X.size()) throw Error("dato", "La estación tiene " + std::to_string(O.size()) + " días y el modelo " + std::to_string(X.size()) + ". Deben empezar y acabar el mismo día.", "modelo");
  const long z0 = dia_corrido(ini / 10000, ini / 100 % 100, ini % 100);
  auto mes = [&](long z) { return pm ? fecha(z).m - 1 : 0; };
  const bool hay = d.tiene("aplicar");
  const Vec F = hay ? d.lista("aplicar") : X;
  long zf = z0;
  if (hay) {
    const int i2 = d.ent("inicio_aplicar");
    if (!fecha_valida(i2)) throw Error("dato", "La fecha no existe. Escríbala como AAAAMMDD.", "inicio_aplicar");
    zf = dia_corrido(i2 / 10000, i2 / 100 % 100, i2 % 100);
  }
  auto aprende_todo = [&](size_t a, size_t b, const Vec& fu, long zfu, size_t fa, size_t fb) {  // entrena con los días de [a, b)
    std::vector<Ajuste> A;
    for (int k = 0; k < (pm ? 12 : 1); k++) {
      Vec o, m, f;
      for (size_t i = a; i < b; i++)
        if (mes(z0 + (long)i) == k && !std::isnan(O[i]) && !std::isnan(X[i])) o.push_back(O[i]), m.push_back(X[i]);
      for (size_t i = fa; i < fb; i++)
        if (mes(zfu + (long)i) == k && !std::isnan(fu[i])) f.push_back(fu[i]);
      if (o.size() < 20) throw Error("pocos_datos", pm ? std::string("El mes de ") + MES3[k] + " tiene menos de 20 días para aprender." : "Hacen falta al menos 20 días para aprender.", "estacion");
      A.push_back(aprende(o, m, f.empty() ? m : f, ll));
    }
    return A;
  };
  // Prueba en dos bloques: se aprende en una mitad y se comprueba en la otra
  const size_t n = O.size(), mid = n / 2;
  const auto A1 = aprende_todo(0, mid, X, z0, mid, n), A2 = aprende_todo(mid, n, X, z0, 0, mid);
  auto& T = r.tabla("metodos", "Prueba con días que no se usaron para aprender", {{"kge", "KGE", ""}, {"pbias", "Sesgo", ll ? "%" : "°C"}, {"rmse", "RMSE", ll ? "mm" : "°C"}, {"d", "Diferencia de distribuciones", ""}});
  auto mide = [&](const Vec& c) {
    Vec o, s;
    for (size_t i = 0; i < n; i++)
      if (!std::isnan(O[i]) && !std::isnan(c[i])) o.push_back(O[i]), s.push_back(c[i]);
    const Bondad b = bondad(o, s);
    Vec so = o, ss = s;
    std::sort(so.begin(), so.end()), std::sort(ss.begin(), ss.end());
    double q = 0;
    for (size_t i = 0; i < so.size(); i++) q += std::fabs(so[i] - ss[i]) / so.size();
    return Vec{b.kge, ll ? -b.pbias : media(s) - media(o), b.rmse, q};
  };
  T.filas.push_back(mide(X)), T.rotulos.push_back("Sin corregir");
  int mejor = 0;
  double md = INF;
  for (int k = 0; k < 5; k++) {
    Vec c(n);
    for (size_t i = 0; i < n; i++) c[i] = corrige((i < mid ? A2 : A1)[mes(z0 + (long)i)], k, X[i]);
    const Vec f = mide(c);
    T.filas.push_back(f), T.rotulos.push_back(NOM_S[k]);
    if (f[3] < md) md = f[3], mejor = k;
  }
  const std::string pide = d.op("metodo");
  int k = mejor;
  for (int i = 0; i < 5; i++)
    if (pide == MET_S[i]) k = i;
  const auto A = aprende_todo(0, n, F, zf, 0, F.size());
  auto& S = r.tabla("corregida", "Serie corregida", {{"f", "Fecha", ""}, {"x", "Sin corregir", ll ? "mm" : "°C"}, {"c", "Corregida", ll ? "mm" : "°C"}});
  Vec C;
  for (size_t i = 0; i < F.size(); i++) {
    const Fecha q = fecha(zf + (long)i);
    C.push_back(corrige(A[mes(zf + (long)i)], k, F[i]));
    S.filas.push_back({q.a * 10000. + q.m * 100 + q.d, F[i], C.back()});
  }
  r.da("media_estacion", "Media de la estación", ll ? "mm/día" : "°C", media(sin_nan(O)));
  r.da("media_modelo", "Media del modelo en los mismos días", ll ? "mm/día" : "°C", media(sin_nan(X)));
  r.da("media_sin", "Media de la serie sin corregir", ll ? "mm/día" : "°C", media(sin_nan(F)));
  r.da("media_con", "Media de la serie corregida", ll ? "mm/día" : "°C", media(sin_nan(C)));
  r.da("kge_antes", "KGE sin corregir", "", T.filas[0][0]);
  r.da("kge_despues", "KGE en la prueba", "", T.filas[k + 1][0]);
  r.da("sesgo_antes", "Sesgo sin corregir", ll ? "%" : "°C", T.filas[0][1]);
  r.da("sesgo_despues", "Sesgo en la prueba", ll ? "%" : "°C", T.filas[k + 1][1]);
  r.principal = "media_con";
  r.avisa("nota", std::string("Método: ") + NOM_S[k] + ".");
  if (hay && k != 4) r.avisa("nota", "Para escenarios futuros conviene QDM: los demás métodos cambian la señal de cambio del modelo.", "metodo");
  if (n < 3650) r.avisa("aviso", "Hay menos de 10 años en común. Los extremos corregidos son poco fiables.", "estacion");
  auto& D = r.tabla("cuantiles", "Distribución antes y después", {{"p", "Probabilidad", "%"}, {"o", "Estación", ll ? "mm" : "°C"}, {"m", "Modelo", ll ? "mm" : "°C"}, {"c", "Corregido, mismos días", ll ? "mm" : "°C"}});
  {
    Vec so = sin_nan(O), sm = sin_nan(X), sc;
    const auto B = aprende_todo(0, n, X, z0, 0, n);
    for (size_t i = 0; i < n; i++)
      if (!std::isnan(X[i])) sc.push_back(corrige(B[mes(z0 + (long)i)], k, X[i]));
    for (double p : {5., 10., 25., 50., 75., 90., 95., 98., 99., 99.5}) D.filas.push_back({p, cuantil(so, p / 100), cuantil(sm, p / 100), cuantil(sc, p / 100)});
  }
  r.paso("Escala lineal", ll ? "x′ = x·μo/μm" : "x′ = x + μo − μm");
  r.paso("Cuantiles", "x′ = Fo⁻¹(Fm(x))");
  r.paso("QDM", ll ? "x′ = Fo⁻¹(τ)·x/Fm⁻¹(τ), con τ = Ff(x)" : "x′ = Fo⁻¹(τ) + x − Fm⁻¹(τ), con τ = Ff(x)");
  r.graficos.push_back({"Distribución antes y después", "cuantiles", "p", "lineal", {{"o", "puntos"}, {"m", "linea"}, {"c", "linea"}}, {}, {}, ll ? "Lluvia" : "Temperatura"});
  return r;
}

// ---------- Cambio climático: cambio por mes y método delta
Resultado cambio(const Datos& d, Contexto&) {
  Resultado r;
  std::map<int, std::vector<Vec>> G;  // modelo → 12 filas
  for (auto& f : filas(d, "modelos", 12)) {
    const int k = (int)std::lround(f[0]), m = (int)std::lround(f[1]);
    if (m < 1 || m > 12) throw Error("dato", "El mes va de 1 a 12.", "modelos");
    auto& v = G[k];
    v.resize(12);
    if (!v[m - 1].empty()) throw Error("dato", "El modelo " + std::to_string(k) + " repite el mes " + std::to_string(m) + ".", "modelos");
    if (f[2] < 0 || f[3] < 0) throw Error("dato", "La lluvia no puede ser negativa.", "modelos");
    v[m - 1] = Vec(f.begin() + 2, f.end());
  }
  for (auto& [k, v] : G)
    for (int m = 0; m < 12; m++)
      if (v[m].empty()) throw Error("falta_dato", "Al modelo " + std::to_string(k) + " le falta el mes " + std::to_string(m + 1) + ".", "modelos");
  auto& T = r.tabla("cambio", "Cambio de cada mes", {{"m", "Mes", ""}, {"p", "Lluvia, mediana", "%"}, {"pa", "Lluvia, menor", "%"}, {"pb", "Lluvia, mayor", "%"}, {"ac", "Modelos con el mismo signo", "%"}, {"t", "Temperatura, mediana", "°C"}, {"ta", "Temperatura, menor", "°C"}, {"tb", "Temperatura, mayor", "°C"}});
  Vec fp(12), ft(12);
  const double tope = d.num("tope") / 100;
  bool seco = false;
  for (int m = 0; m < 12; m++) {
    Vec p, t;
    for (auto& [k, v] : G) {
      const Vec& q = v[m];
      if (q[0] < 1) seco = true;
      p.push_back(100 * std::clamp(q[0] > 0 ? q[1] / q[0] - 1 : 0, -1.0, tope)), t.push_back(q[3] - q[2]);
    }
    const double md = cuantil(p, .5), mt = cuantil(t, .5);
    double ac = 0;
    for (double x : p) ac += (x > 0) == (md > 0);
    fp[m] = 1 + md / 100, ft[m] = mt;
    T.filas.push_back({m + 1., md, *std::min_element(p.begin(), p.end()), *std::max_element(p.begin(), p.end()), 100 * ac / p.size(), mt, *std::min_element(t.begin(), t.end()), *std::max_element(t.begin(), t.end())});
    T.rotulos.push_back(MES3[m]);
  }
  Vec ap, at;
  auto& Q = r.tabla("modelos", "Cambio anual de cada modelo", {{"k", "Modelo", ""}, {"p", "Lluvia", "%"}, {"t", "Temperatura", "°C"}});
  for (auto& [k, v] : G) {
    double a = 0, b = 0, t = 0;
    for (auto& q : v) a += q[0], b += q[1], t += (q[3] - q[2]) / 12;
    if (!(a > 0)) throw Error("dato", "El modelo " + std::to_string(k) + " no tiene lluvia en el periodo de base.", "modelos");
    ap.push_back(100 * (b / a - 1)), at.push_back(t);
    Q.filas.push_back({(double)k, ap.back(), t});
  }
  r.da("lluvia", "Cambio de la lluvia anual, mediana", "%", cuantil(ap, .5));
  r.da("lluvia_min", "El modelo más seco", "%", *std::min_element(ap.begin(), ap.end()));
  r.da("lluvia_max", "El modelo más húmedo", "%", *std::max_element(ap.begin(), ap.end()));
  r.da("temperatura", "Cambio de la temperatura, mediana", "°C", cuantil(at, .5));
  r.da("modelos", "Modelos", "", G.size());
  if (G.size() < 5) r.avisa("aviso", "Con menos de 5 modelos no se ve cuánto discrepan entre sí.", "modelos");
  if (*std::min_element(ap.begin(), ap.end()) < 0 && *std::max_element(ap.begin(), ap.end()) > 0) r.avisa("aviso", "Los modelos no coinciden ni en el signo del cambio de lluvia. Use los extremos como escenarios, no solo la mediana.", "modelos");
  if (seco) r.avisa("nota", "En meses con menos de 1 mm el cambio en porcentaje no dice nada: se limita a " + cifra(100 * tope) + " %.", "tope");
  const int ini = d.tiene("inicio") ? d.ent("inicio") : 0;
  if (d.tiene("lluvia") || d.tiene("temperatura")) {
    if (!fecha_valida(ini)) throw Error("dato", "Escriba la fecha del primer dato como AAAAMMDD.", "inicio");
    const long z = dia_corrido(ini / 10000, ini / 100 % 100, ini % 100);
    const Vec P = d.tiene("lluvia") ? d.lista("lluvia") : Vec{}, Te = d.tiene("temperatura") ? d.lista("temperatura") : Vec{};
    const size_t n = std::max(P.size(), Te.size());
    auto& S = r.tabla("futuro", "Series con el cambio puesto", {{"f", "Fecha de la serie medida", ""}, {"p", "Lluvia", "mm"}, {"pf", "Lluvia futura", "mm"}, {"t", "Temperatura", "°C"}, {"tf", "Temperatura futura", "°C"}});
    double a = 0, b = 0;
    for (size_t i = 0; i < n; i++) {
      const Fecha q = fecha(z + (long)i);
      const double p = i < P.size() ? P[i] : NaN, t = i < Te.size() ? Te[i] : NaN;
      S.filas.push_back({q.a * 10000. + q.m * 100 + q.d, p, p * fp[q.m - 1], t, t + ft[q.m - 1]});
      if (!std::isnan(p)) a += p, b += p * fp[q.m - 1];
    }
    if (a > 0) r.da("serie", "Cambio de la lluvia en su serie", "%", 100 * (b / a - 1));
  }
  r.paso("Cambio", "ΔP = (P futura/P base − 1)·100;  ΔT = T futura − T base, por mes y por modelo");
  r.paso("Método delta", "P′ = P·(1 + ΔP/100);  T′ = T + ΔT, con la mediana de los modelos en cada mes");
  r.graficos.push_back({"Cambio de la lluvia", "cambio", "m", "lineal", {{"pa", "banda_inf"}, {"pb", "banda_sup"}, {"p", "linea"}}, {}, {}, "Cambio"});
  r.graficos.push_back({"Cambio de la temperatura", "cambio", "m", "lineal", {{"ta", "banda_inf"}, {"tb", "banda_sup"}, {"t", "linea"}}, {}, {}, "Cambio"});
  return r;
}

// ---------- El Niño y otros índices
Vec en_fila(const Datos& d, const std::string& k, int& a0) {
  std::map<int, Vec> G;
  for (auto& f : d.tabla(k)) {
    if (std::isnan(f[0])) throw Error("dato", "Hay una fila sin año.", k);
    if (!G.emplace((int)f[0], Vec(f.begin() + 1, f.end())).second) throw Error("anio_repetido", "El año " + cifra(f[0]) + " aparece dos veces.", k);
  }
  if (G.empty()) throw Error("falta_dato", "La tabla está vacía.", k);
  a0 = G.begin()->first;
  Vec v;
  for (int a = a0; a <= G.rbegin()->first; a++) {
    auto q = G.find(a);
    for (int i = 0; i < 12; i++) v.push_back(q == G.end() ? NaN : q->second[i]);
  }
  return v;
}
int categoria(double x) { return x < -1.4 ? -3 : x < -1.2 ? -2 : x < -1 ? -1 : x <= .4 ? 0 : x <= 1 ? 1 : x <= 1.7 ? 2 : x <= 3 ? 3 : 4; }
const char* const CAT[] = {"fría fuerte", "fría moderada", "fría débil", "neutra", "cálida débil", "cálida moderada", "cálida fuerte", "cálida extraordinaria"};
Resultado el_nino(const Datos& d, Contexto& ctx) {
  Resultado r;
  int a0;
  Vec x = en_fila(d, "indice", a0), I(x.size(), NaN);
  if (d.op("dato") == "anomalia") {
    for (size_t i = 1; i + 1 < x.size(); i++) I[i] = (x[i - 1] + x[i] + x[i + 1]) / 3;
  } else
    I = x;
  auto nm = [&](int i) { return std::string(MES3[i % 12]) + " " + std::to_string(a0 + i / 12); };
  // Episodios: tres meses seguidos o más en condición cálida o fría
  auto& E = r.tabla("episodios", "Episodios", {{"a", "Empieza", ""}, {"b", "Termina", ""}, {"n", "Meses", ""}, {"s", "Signo", ""}, {"c", "Magnitud", ""}, {"x", "Valor extremo", "°C"}});
  std::vector<int> en(x.size(), 0);
  int nc = 0, nf = 0;
  for (size_t i = 0; i < I.size();) {
    const int s = std::isnan(I[i]) ? 0 : (categoria(I[i]) > 0) - (categoria(I[i]) < 0);
    size_t j = i;
    while (j + 1 < I.size() && !std::isnan(I[j + 1]) && (categoria(I[j + 1]) > 0) - (categoria(I[j + 1]) < 0) == s) j++;
    if (s && j - i >= 2) {
      std::vector<int> c;
      double ex = 0;
      for (size_t k = i; k <= j; k++) c.push_back(std::abs(categoria(I[k]))), en[k] = s, ex = std::fabs(I[k]) > std::fabs(ex) ? I[k] : ex;
      std::sort(c.rbegin(), c.rend());
      E.filas.push_back({a0 * 100. + (i / 12) * 100 + i % 12 + 1, a0 * 100. + (j / 12) * 100 + j % 12 + 1, j - i + 1., (double)s, (double)s * c[2], ex});  // la categoría que se alcanza o supera tres meses
      E.rotulos.push_back(std::string(s > 0 ? "El Niño costero" : "La Niña costera") + ", " + nm(i) + " a " + nm(j) + ", " + (CAT[3 + s * c[2]] + std::string(CAT[3 + s * c[2]]).find(' ') + 1));
      (s > 0 ? nc : nf)++;
    }
    i = j + 1;
  }
  r.da("calidos", "Episodios de El Niño costero", "", nc);
  r.da("frios", "Episodios de La Niña costera", "", nf);
  if (!I.empty()) {
    size_t u = I.size();
    while (u && std::isnan(I[u - 1])) u--;
    if (u) r.avisa("nota", "Último valor del índice: " + cifra(I[u - 1], 3) + " °C en " + nm(u - 1) + ", condición " + CAT[3 + categoria(I[u - 1])] + ".");
  }
  auto& N = r.tabla("indice", "Índice", {{"t", "Año", ""}, {"i", "Índice", "°C"}, {"c", "Cálido", "°C"}, {"f", "Frío", "°C"}});
  for (size_t i = 0; i < I.size(); i++) N.filas.push_back({a0 + i / 12 + (i % 12 + .5) / 12, I[i], .4, -1});
  Grafico g{"Índice", "indice", "t", "lineal", {{"i", "linea"}, {"c", "linea"}, {"f", "linea"}}};
  g.eje_y = "Anomalía";
  r.graficos.push_back(g);
  // Respuesta de una serie mensual: Spearman por mes y rezago, sin tendencia
  if (d.tiene("serie") && !d.tabla("serie").empty()) {
    int b0;
    const Vec S = en_fila(d, "serie", b0);
    const int L = d.ent("rezago");
    struct C { int m, l, n; double r, p; };
    std::vector<C> K;
    auto pares = [&](int m, int l, Vec& u, Vec& v) {
      Vec t;
      u.clear(), v.clear();
      for (size_t i = m; i < S.size(); i += 12) {
        const long j = ((long)b0 - a0) * 12 + (long)i - l;
        if (j >= 0 && j < (long)I.size() && !std::isnan(S[i]) && !std::isnan(I[j])) u.push_back(I[j]), v.push_back(S[i]), t.push_back(i);
      }
      if (u.size() < 10) return false;
      for (Vec* w : {&u, &v}) {
        const Recta q = recta(t, *w);
        for (size_t i = 0; i < t.size(); i++) (*w)[i] -= q.a + q.b * t[i];
      }
      return true;
    };
    Vec u, v;
    for (int m = 0; m < 12; m++)
      for (int l = 0; l <= L; l++)
        if (pares(m, l, u, v)) {
          const double c = correlacion(rangos(u), rangos(v)), n = u.size(), t = c * std::sqrt((n - 3) / std::max(1e-12, 1 - c * c));  // un grado menos por la tendencia
          K.push_back({m, l, (int)n, c, 2 * (1 - t_cdf(std::fabs(t), n - 3))});
        }
    if (K.empty()) throw Error("pocos_datos", "La serie y el índice tienen menos de 10 años en común.", "serie");
    // Falsos descubrimientos (Benjamini y Hochberg)
    std::vector<size_t> o(K.size());
    std::iota(o.begin(), o.end(), 0);
    std::sort(o.begin(), o.end(), [&](size_t a, size_t b) { return K[a].p < K[b].p; });
    Vec q(K.size());
    double mn = 1;
    for (int i = (int)o.size() - 1; i >= 0; i--) mn = std::min(mn, K[o[i]].p * K.size() / (i + 1)), q[o[i]] = mn;
    auto& T = r.tabla("relacion", "Relación por mes y rezago", {{"m", "Mes", ""}, {"l", "Meses de aviso", ""}, {"n", "Años", ""}, {"r", "Spearman", ""}, {"p", "Valor p", ""}, {"q", "p corregido", ""}});
    int sig = 0;
    for (size_t i = 0; i < K.size(); i++) T.filas.push_back({K[i].m + 1., (double)K[i].l, (double)K[i].n, K[i].r, K[i].p, q[i]}), T.rotulos.push_back(MES3[K[i].m]), sig += q[i] < .05;
    const C& b = *std::max_element(K.begin(), K.end(), [](const C& a, const C& b) { return std::fabs(a.r) < std::fabs(b.r); });
    // Permutaciones por años enteros: ¿qué correlación máxima saldría por azar?
    Azar az(ctx.semilla);
    const int NP = d.ent("permutaciones");
    int pasa = 0;
    std::vector<std::pair<Vec, Vec>> Z;  // rangos ya sin tendencia
    for (auto& c : K) pares(c.m, c.l, u, v), Z.push_back({rangos(u), rangos(v)});
    for (int k = 0; k < NP; k++) {
      if (k % 50 == 0) ctx.informa((double)k / NP);
      double mx = 0;
      std::map<size_t, std::vector<size_t>> orden;  // el mismo desorden de años para todos los meses con igual número de años
      for (auto& [a, c] : Z) {
        auto& w = orden[a.size()];
        if (w.empty()) {
          w.resize(a.size());
          std::iota(w.begin(), w.end(), 0);
          for (size_t i = w.size() - 1; i > 0; i--) std::swap(w[i], w[az.entero((int)i + 1)]);
        }
        Vec e(a.size());
        for (size_t i = 0; i < a.size(); i++) e[i] = c[w[i]];
        mx = std::max(mx, std::fabs(correlacion(a, e)));
      }
      pasa += mx >= std::fabs(b.r);
    }
    const double pg = (pasa + 1.) / (NP + 1);
    r.da("mejor", "Correlación mayor", "", b.r);
    r.da("mejor_mes", "Mes de esa correlación", "", b.m + 1);
    r.da("mejor_rezago", "Meses de aviso", "", b.l);
    r.da("p_global", "Probabilidad de verla por azar", "", pg);
    r.da("significativas", "Relaciones que pasan la corrección", "", sig);
    if (pg > .05) r.avisa("aviso", "Una correlación así sale por azar con frecuencia: no hay prueba de que la serie responda al índice.", "serie");
  }
  // Máximas anotadas con su episodio
  if (d.tiene("maximos") && !d.tabla("maximos").empty()) {
    auto& T = r.tabla("maximos", "Máximas y su episodio", {{"f", "Fecha", ""}, {"x", "Valor", ""}, {"i", "Índice de ese mes", "°C"}, {"s", "Episodio (1 cálido, −1 frío)", ""}});
    Vec c, o;
    int nn = 0, fu = 0;
    for (auto& f : d.tabla("maximos")) {
      if (std::isnan(f[0]) || std::isnan(f[1])) continue;
      const int a = (int)f[0] / 10000, m = (int)f[0] / 100 % 100;
      if (!fecha_valida((int)f[0])) throw Error("dato", "La fecha " + cifra(f[0], 8) + " no existe. Escríbala como AAAAMMDD.", "maximos");
      const long j = (long)(a - a0) * 12 + m - 1;
      const bool en_ = j >= 0 && j < (long)I.size() && !std::isnan(I[j]);
      T.filas.push_back({f[0], f[1], en_ ? I[j] : NaN, en_ ? (double)en[j] : NaN});
      if (!en_) fu++;
      else if (en[j] > 0) c.push_back(f[1]), nn++;
      else o.push_back(f[1]);
    }
    r.da("maximos_nino", "Máximas que cayeron en El Niño costero", "", nn);
    if (!c.empty()) r.da("media_nino", "Media de esas máximas", "", media(c));
    if (!o.empty()) r.da("media_otras", "Media de las demás", "", media(o));
    if (fu) r.avisa("nota", std::to_string(fu) + " máximas quedan fuera de las fechas del índice.", "maximos");
    if (nn >= 3 && o.size() >= 3 && media(c) > 1.5 * media(o)) r.avisa("aviso", "Las máximas de El Niño son de otra magnitud: puede haber dos poblaciones mezcladas en el análisis de frecuencia.", "maximos");
  }
  r.paso("Episodio", "Tres meses seguidos o más con ICEN > 0.4 °C (cálido) o < −1.0 °C (frío)");
  r.paso("Magnitud", "La mayor categoría que se alcanza o supera en tres meses del episodio");
  r.paso("Relación", "Correlación de Spearman de cada mes con el índice de 0 a n meses antes, sin la tendencia; p corregido por Benjamini y Hochberg");
  return r;
}

// ---------- Sequía de la lluvia al río
Resultado propaga(const Datos& d, Contexto& ctx) {
  Resultado r;
  int a1, a2;
  const Vec P0 = en_fila(d, "lluvia", a1), Q0 = en_fila(d, "caudal", a2);
  const int a = std::max(a1, a2), b = std::min(a1 + (int)P0.size() / 12, a2 + (int)Q0.size() / 12);
  if (b - a < 10) throw Error("pocos_datos", "La lluvia y el caudal necesitan al menos 10 años en común.", "caudal");
  auto corta = [&](const Vec& v, int c, const char* k) {
    Vec o(v.begin() + 12 * (a - c), v.begin() + 12 * (b - c));
    for (size_t i = 0; i < o.size(); i++)
      if (std::isnan(o[i])) throw Error("falta_dato", std::string("Falta ") + MES3[i % 12] + " de " + std::to_string(a + i / 12) + ". Rellene antes los huecos.", k);
    return o;
  };
  Vec P = corta(P0, a1, "lluvia");
  const Vec Q = corta(Q0, a2, "caudal");
  const bool spei = d.tiene("etp") && !d.tabla("etp").empty();
  Vec E;
  if (spei) {
    int a3;
    const Vec e = en_fila(d, "etp", a3);
    if (a3 > a || a3 + (int)e.size() / 12 < b) throw Error("pocos_datos", "La ETP debe cubrir los mismos años que la lluvia y el caudal.", "etp");
    E = corta(e, a3, "etp");
  }
  auto indice = [&](const Vec& v, const char* cual, int k) {
    json q{{"serie", v}, {"mes_inicial", 1}, {"escala", k}, {"indice", cual}, {"distribucion", "propia"}, {"umbral", 1}};
    if (std::string(cual) == "spei") q["etp"] = E;
    const json z = Registro::uno().ejecuta("met.sequia", q);
    Vec o(v.size(), NaN);
    for (auto& t : z["tablas"])
      if (t["id"] == "indice") {
        int c = -1;
        for (size_t i = 0; i < t["columnas"].size(); i++)
          if (t["columnas"][i]["id"] == "z") c = i;
        for (auto& f : t["filas"])
          if (const int i = (int)f[0].get<double>() - 1; f[c].is_number()) o[i] = f[c];
      }
    return o;
  };
  const Vec S = indice(Q, "ssi", 1);
  auto& T = r.tabla("escalas", "Correlación según los meses de lluvia acumulada", {{"k", "Meses acumulados", ""}, {"r", "Correlación", ""}, {"l", "Mejor retraso", "meses"}, {"rl", "Correlación con ese retraso", ""}});
  double mx = -2;
  int kb = 1, lb = 0;
  Vec Zb;
  const int KM = d.ent("escala_maxima");
  for (int k = 1; k <= KM; k++) {
    ctx.informa((double)k / KM);
    const Vec Z = indice(P, spei ? "spei" : "spi", k);
    auto co = [&](int l) {
      Vec u, v;
      for (size_t i = std::max(KM - 1, l); i < S.size(); i++)
        if (!std::isnan(Z[i - l]) && !std::isnan(S[i]) && (int)i - l >= k - 1) u.push_back(Z[i - l]), v.push_back(S[i]);
      return correlacion(u, v);
    };
    double rb = -2;
    int l = 0;
    for (int q = 0; q <= 6; q++)
      if (const double c = co(q); c > rb + 1e-9) rb = c, l = q;
    const double c0 = co(0);
    T.filas.push_back({(double)k, c0, (double)l, rb});
    if (c0 > mx) mx = c0, kb = k, lb = l, Zb = Z;
  }
  // Rachas de sequía: el índice por debajo de −umbral, desde que baja de cero hasta que vuelve a subir
  const double um = -d.num("umbral");
  struct Racha { int a, b; double s, m; };
  auto rachas = [&](const Vec& z) {
    std::vector<Racha> R;
    for (size_t i = 0; i < z.size();) {
      if (std::isnan(z[i]) || z[i] >= 0) {
        i++;
        continue;
      }
      size_t j = i;
      double s = 0, m = 0;
      for (; j < z.size() && !std::isnan(z[j]) && z[j] < 0; j++) s -= z[j], m = std::min(m, z[j]);
      if (m <= um) R.push_back({(int)i, (int)j - 1, s, m});
      i = j;
    }
    return R;
  };
  const auto RP = rachas(Zb), RQ = rachas(S);
  auto& W = r.tabla("sequias", "Sequías del río", {{"a", "Empieza", ""}, {"b", "Termina", ""}, {"n", "Meses", ""}, {"s", "Severidad", ""}, {"m", "Índice menor", ""}, {"c", "Empezó antes en la lluvia", "meses"}});
  Vec ade;
  for (auto& q : RQ) {
    double c = NaN;  // la sequía de lluvia que se cruza con esta, la primera
    for (auto& p : RP)
      if (p.a <= q.b && p.b >= q.a - 3) {
        c = q.a - p.a;
        break;
      }
    if (!std::isnan(c)) ade.push_back(c);
    W.filas.push_back({a * 100. + q.a / 12 * 100 + q.a % 12 + 1, a * 100. + q.b / 12 * 100 + q.b % 12 + 1, q.b - q.a + 1., q.s, q.m, c});
  }
  r.da("meses", "Meses de lluvia que mejor explican el río", "", kb);
  r.da("correlacion", "Correlación", "", mx);
  r.da("retraso", "Mejor retraso con esa acumulación", "meses", lb);
  r.da("sequias_rio", "Sequías en el río", "", RQ.size());
  r.da("sequias_lluvia", "Sequías en la lluvia", "", RP.size());
  if (!RP.empty()) r.da("llegan", "Parte de las del río con sequía de lluvia", "%", RQ.empty() ? NaN : 100. * ade.size() / RQ.size());
  if (!ade.empty()) r.da("aviso", "La lluvia avisa antes, mediana", "meses", cuantil(ade, .5));
  if (mx < .4) r.avisa("aviso", "La relación es débil. Puede haber embalses, tomas, deshielo o agua subterránea que separan el río de la lluvia.", "caudal");
  auto& N = r.tabla("indices", "Índices", {{"t", "Año", ""}, {"p", spei ? "SPEI" : "SPI", ""}, {"q", "Caudal normalizado", ""}});
  for (size_t i = 0; i < S.size(); i++) N.filas.push_back({a + i / 12 + (i % 12 + .5) / 12, Zb[i], S[i]});
  r.paso("Índices", std::string(spei ? "SPEI" : "SPI") + " con la lluvia acumulada de 1 a " + std::to_string(KM) + " meses; caudal normalizado por mes con posiciones de Gringorten");
  r.paso("Propagación", "La acumulación con mayor correlación con el caudal del mismo mes");
  r.graficos.push_back({"Correlación según la acumulación", "escalas", "k", "lineal", {{"r", "linea"}}, {}, {}, "Correlación"});
  r.graficos.push_back({"Índices", "indices", "t", "lineal", {{"p", "linea"}, {"q", "linea"}}, {}, {}, "Índice"});
  return r;
}
std::vector<Columna> doce() {
  std::vector<Columna> c{{"a", "Año", ""}};
  for (int i = 0; i < 12; i++) c.push_back({"m" + std::to_string(i + 1), MES3[i], ""});
  return c;
}
}  // namespace
void inscribe_escenarios(Registro& R) {
  // Series inventadas para los ejemplos
  Azar g(42);
  std::vector<Vec> pa;
  Vec eo, em;
  for (int i = 0; i < 730; i++) {
    const double es = .5 + .45 * std::cos(2 * PI * (i - 40) / 365.25), u = g.u(), v = g.u();
    const double o = u < .15 + .5 * es ? -std::log(1 - v) * (2 + 6 * es) : 0, s = g.u() < .88 ? (o > 0 ? o * (.55 + .7 * g.u()) : g.u() < .1 ? 1.5 * g.u() : 0) : 0;
    const double a = std::round(10 * o) / 10, b = std::round(10 * s) / 10;
    if (i < 365) pa.push_back({a, b});
    eo.push_back(a), em.push_back(b);
  }
  R.inscribe({"met.satelite", "Satélite o rejilla contra la estación", M, "Lluvia", "Mide qué tan bien repite la lluvia de una estación un producto como PISCO, CHIRPS, IMERG o ERA5-Land.", "KGE = 1 − √[(r − 1)² + (β − 1)² + (γ − 1)²]",
              {tabla("pares", "Lluvia del mismo día", {{"o", "Estación", "mm"}, {"s", "Producto", "mm"}}, pa), numero("umbral", "Un día es de lluvia desde", "mm", 1, .01, 100).usual()}, {"Los dos datos son del mismo día y cubren las mismas 24 horas."}, {"Una estación es un punto y la celda del producto puede cubrir más de 100 km²."}, {KLING, {"Ebert, E. E., Janowiak, J. E. y Kidd, C. (2007). Comparison of near-real-time precipitation estimates from satellite observations and numerical models. BAMS, 88, 47-64.", "10.1175/BAMS-88-1-47"}}}, satelite);
  R.inscribe({"met.sesgo", "Corregir el sesgo de una serie", M, "Lluvia", "Acerca a la estación la lluvia o la temperatura de un satélite o de un modelo climático. Compara cinco métodos con días que no se usaron para aprender.", "x′ = Fo⁻¹(Fm(x))",
              {opcion("variable", "Variable", {{"lluvia", "Lluvia"}, {"temperatura", "Temperatura"}}), entero("inicio", "Primer día, AAAAMMDD", "", 20100101, 15000101, 23001231), lista("estacion", "Estación", "", eo), lista("modelo", "Modelo o satélite, los mismos días", "", em),
               lista("aplicar", "Serie que se quiere corregir, si es otra", "", {}).puede_faltar().nota("Por ejemplo, el futuro del mismo modelo."), entero("inicio_aplicar", "Primer día de esa serie", "", 20400101, 15000101, 23001231).puede_faltar(),
               opcion("metodo", "Método", {{"mejor", "El que mejor sale en la prueba"}, {"escala", "Escala lineal"}, {"variancia", "Media y variancia"}, {"cuantiles", "Cuantiles empíricos"}, {"gamma", "Cuantiles de gamma"}, {"qdm", "QDM, guarda el cambio"}}).usual(), opcion("por_mes", "Aprender cada mes por separado", {{"si", "Sí"}, {"no", "No"}}).usual()},
              {"El error del modelo es el mismo en los dos periodos."}, {"No arregla el orden de los días: un modelo climático no sabe qué día llovió."},
              {{"Teutschbein, C. y Seibert, J. (2012). Bias correction of regional climate model simulations for hydrological climate-change impact studies. J. Hydrol., 456-457, 12-29.", "10.1016/j.jhydrol.2012.05.052"}, {"Cannon, A. J., Sobie, S. R. y Murdock, T. Q. (2015). Bias correction of GCM precipitation by quantile mapping. J. Climate, 28, 6938-6959.", "10.1175/JCLI-D-14-00754.1"}, {"Leander, R. y Buishand, T. A. (2007). Resampling of regional climate model output for the simulation of extreme river flows. J. Hydrol., 332, 487-496.", "10.1016/j.jhydrol.2006.08.006"}}}, sesgo);
  std::vector<Vec> mo;
  {
    const double P0[] = {98, 112, 105, 38, 9, 3, 2, 6, 18, 33, 37, 72}, T0[] = {11.2, 11.1, 11, 10.8, 10.1, 9.3, 9, 9.8, 10.7, 11.2, 11.4, 11.4};
    for (int k = 1; k <= 5; k++)
      for (int m = 0; m < 12; m++) {
        const double s = .8 + .1 * k, c = -.18 + .09 * k + .06 * std::cos(2 * PI * (m - k) / 12);
        mo.push_back({(double)k, m + 1., std::round(10 * P0[m] * s) / 10, std::round(10 * P0[m] * s * (1 + c)) / 10, T0[m] - 1 + .3 * k, std::round(100 * (T0[m] - 1 + .3 * k + 1.1 + .25 * k + .15 * std::sin(m))) / 100});
      }
  }
  R.inscribe({"met.cambio_climatico", "Cambio climático: método delta", M, "Lluvia", "Cuánto cambian la lluvia y la temperatura de cada mes según varios modelos, y la serie medida con ese cambio puesto.", "P′ = P·(1 + ΔP);  T′ = T + ΔT",
              {tabla("modelos", "Medias de cada modelo climático", {{"k", "Modelo", ""}, {"m", "Mes", ""}, {"p0", "Lluvia de base", "mm/mes"}, {"p1", "Lluvia futura", "mm/mes"}, {"t0", "Temperatura de base", "°C"}, {"t1", "Temperatura futura", "°C"}}, mo).nota("Las da Cuenca, Lluvia de una rejilla, con el NetCDF de cada modelo."),
               numero("tope", "Mayor aumento de lluvia que se acepta en un mes", "%", 200, 10, 1000).usual(), entero("inicio", "Primer día de sus series, AAAAMMDD", "", 20100101, 15000101, 23001231).puede_faltar(), lista("lluvia", "Su lluvia diaria", "mm", Vec(eo.begin(), eo.begin() + 365), 0, 2000).puede_faltar(), lista("temperatura", "Su temperatura diaria", "°C", {}, -60, 60).puede_faltar()},
              {"Los días de lluvia del futuro caen en las mismas fechas que los medidos."}, {"No cambia cuántos días llueve ni cuánto duran las sequías.", "El resultado depende del escenario de emisiones y del periodo."}, {{"Anandhi, A. et al. (2011). Examination of change factor methodologies for climate change impact assessment. Water Resour. Res., 47, W03501.", "10.1029/2010WR009104"}}}, cambio);
  std::vector<Vec> ic, se, ca;
  {
    Azar q(9);
    double z = 0, s = 0;
    for (int a = 0; a < 32; a++) {
      Vec f{1985. + a}, l{1985. + a}, c{1985. + a};
      for (int m = 0; m < 12; m++) {
        z = .9 * z + .36 * q.n();
        const double e = .5 + .5 * std::cos(2 * PI * (m - 1.5) / 12), p = std::max(0.0, (4 + 100 * e) * std::exp(.28 * z * e + .35 * q.n() - .1));
        s = .72 * s + .16 * p;
        f.push_back(std::round(100 * z) / 100), l.push_back(std::round(10 * p) / 10), c.push_back(std::round(100 * (1.1 + .09 * s + .25 * q.u())) / 100);
      }
      ic.push_back(f), se.push_back(l), ca.push_back(c);
    }
  }
  R.inscribe({"met.el_nino", "El Niño y otros índices", M, "Sequías", "Busca los episodios en un índice del mar, mide si su lluvia o su río responden y marca las máximas que cayeron en El Niño.", "ICEN = media de 3 meses de la anomalía en Niño 1+2",
              {opcion("dato", "El índice es", {{"anomalia", "Anomalía mensual: se promedia en 3 meses"}, {"icen", "ICEN u otro índice ya promediado"}}), tabla("indice", "Índice", doce(), ic).nota("El ICEN se descarga de la página del IGP; las anomalías de Niño 1+2, de la NOAA. El ejemplo es inventado."), tabla("serie", "Serie mensual que podría responder", doce(), se).puede_faltar(),
               entero("rezago", "Meses de aviso que se prueban", "", 6, 0, 12).usual(), entero("permutaciones", "Permutaciones", "", 500, 99, 10000).usual(), tabla("maximos", "Máximas anuales con su fecha", {{"f", "Fecha, AAAAMMDD", ""}, {"x", "Valor", ""}}, {{19870212, 24.1}, {19920305, 31.8}, {19980218, 52.6}, {20030127, 22.4}, {20110209, 19.5}}).puede_faltar()},
              {"Umbrales del ENFEN (2012) para el ICEN."}, {"Con otro índice, las categorías no son las oficiales.", "Una correlación no prueba la causa."}, {{"ENFEN (2012). Definición operacional de los eventos El Niño y La Niña y sus magnitudes en la costa del Perú. Nota técnica.", ""}, {"Takahashi, K., Mosquera, K. y Reupo, J. (2014). El Índice Costero El Niño (ICEN): historia y actualización. Boletín técnico IGP, 1(2).", ""}, {"Benjamini, Y. y Hochberg, Y. (1995). Controlling the false discovery rate. J. R. Stat. Soc. B, 57, 289-300.", "10.1111/j.2517-6161.1995.tb02031.x"}}}, el_nino);
  R.inscribe({"met.sequia_rio", "Sequía de la lluvia al río", M, "Sequías", "Cuántos meses de lluvia escasa hacen bajar el río, y con cuánto aviso.", "máx r[SPIₖ(t), SSI(t)], k = 1 a 24",
              {tabla("lluvia", "Lluvia mensual", doce(), se), tabla("caudal", "Caudal mensual", doce(), ca), tabla("etp", "ETP mensual, para usar SPEI", doce(), {}).puede_faltar(), entero("escala_maxima", "Mayor acumulación que se prueba", "meses", 24, 2, 48).usual(), numero("umbral", "Hay sequía por debajo de menos", "", 1, .1, 3).usual()},
              {"El río no está regulado."}, {"Correlación no es causa: las tomas y los embalses cambian la respuesta."}, {{"Barker, L. J., Hannaford, J., Chiverton, A. y Svensson, C. (2016). From meteorological to hydrological drought using standardised indicators. Hydrol. Earth Syst. Sci., 20, 2483-2505.", "10.5194/hess-20-2483-2016"}, {"McKee, T. B., Doesken, N. J. y Kleist, J. (1993). The relationship of drought frequency and duration to time scales. 8th Conf. Applied Climatology, AMS.", ""}}}, propaga);
}
}  // namespace ys
