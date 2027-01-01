#include "estudio.h"
#include <algorithm>
#include <array>
#include <map>
#include "../core/numerico.h"
#include "../data/fechas.h"
#include "../data/reconoce.h"
namespace ys {
static double val(const json& r, const std::string& id) {
  for (auto& v : r["valores"])
    if (v["id"] == id && v["v"].is_number()) return v["v"];
  return NaN;
}
static const json& tab(const json& r, const char* id) {
  for (auto& t : r["tablas"])
    if (t["id"] == id) return t;
  throw Error("interno", std::string("Falta la tabla ") + id);
}
static json paso(const std::string& clave, const std::string& titulo, const json& r) {
  return {{"clave", clave}, {"titulo", titulo}, {"resultado", r}};
}
static Contexto parte(const Contexto& c, double a, double b) {
  Contexto q = c;
  if (c.avance) q.avance = [f = c.avance, a, b](double x) { return f(a + (b - a) * x); };
  return q;
}
static json corre(const std::string& id, json d, const Contexto& c) {
  // Los datos de costumbre que no se dieron se toman de la ficha
  json f = Registro::uno().ficha(id), ej = Registro::uno().ejemplo(id);
  for (auto& e : f["entradas"]) {
    std::string k = e["id"];
    if (!d.contains(k) && (e["tipo"] == "opcion" || e.value("habitual", false))) d[k] = ej[k];
  }
  return Registro::uno().ejecuta(id, d, c);
}

// La única función que elige la distribución: la lluvia y los caudales medidos pasan por aquí
static std::string elige_distribucion(const json& frecuencia) {
  const std::string n = tab(frecuencia, "comparacion")["rotulos"][0];
  const json ficha = Registro::uno().ficha("est.ajuste");  // con nombre: la ficha es temporal y se recorre por dentro
  for (auto& e : ficha["entradas"])
    if (e["id"] == "distribucion")
      for (auto& o : e["opciones"])
        if (o["nombre"] == n) return o["id"];
  throw Error("interno", "La distribución «" + n + "» no se puede ajustar.");  // mejor detenerse que usar otra sin decirlo
}
json estudio_crecidas(const json& d, const Contexto& ctx) {
  // Sin número de curva, pero con caudales medidos, se halla con ellos. Se calcula dos veces: la primera solo para hallarlo
  auto falta = [&](const char* k) { return !d.contains(k) || d[k].is_null(); };
  if (falta("nc") && !falta("area") && !falta("tc") && !d.value("lectura", "").empty() && d.contains("caudales") && d["caudales"].size() >= 8) {
    json e = d;
    e["nc"] = {{"v", 75}, {"origen", "calculado"}};
    const json r = estudio_crecidas(e, parte(ctx, 0, .5));
    if (r.contains("nc_calibrado")) {
      e["nc"] = {{"v", r["nc_calibrado"]["v"]}, {"origen", "calculado"}, {"nota", "Hallado con los caudales máximos medidos"}};
      json s = estudio_crecidas(e, parte(ctx, .5, 1));
      const json nota{{"nivel", "nota"}, {"texto", "No hay número de curva en el proyecto. Se halló con los caudales medidos: " + cifra(r["nc_calibrado"]["v"], 3) + "."}};
      s["avisos"].insert(s["avisos"].begin(), nota);
      return s;
    }
  }
  json P = json::array(), av = json::array();
  auto avisa = [&](const std::string& n, const std::string& t) { av.push_back({{"nivel", n}, {"texto", t}}); };
  json anual;
  if (d.contains("maximos") && d["maximos"].size())
    anual = d["maximos"];
  else {
    if (!d.contains("serie") || d["serie"].empty()) throw Error("falta", "Falta la lluvia: cargue una serie diaria o los máximos de cada año.", "serie");
    Vec v;
    for (auto& x : d["serie"]) v.push_back(x.is_number() ? x.get<double>() : NaN);
    if (parece_malla(v)) avisa("aviso", "La lluvia parece el promedio de un área, como la de PISCO, y no la de una estación. Sus máximos de un día son mucho más bajos que los de un punto: estas crecidas pueden quedar muy por debajo de las reales. Use los máximos de una estación.");
    json q{{"inicio", d["inicio"]}, {"serie", d["serie"]}};
    if (d.contains("minimo")) q["minimo"] = d["minimo"];
    if (d.contains("mes_inicio")) q["mes_inicio"] = d["mes_inicio"];
    json r = corre("met.maximos", q, parte(ctx, 0, .05));
    P.push_back(paso("maximos", "Máximo de cada año", r));
    anual = json::array();
    for (auto& f : tab(r, "anual")["filas"]) anual.push_back({f[0], f[1]});
  }
  if (anual.size() < 10)
    throw Error("dato", "Hacen falta al menos 10 años completos y hay " + std::to_string(anual.size()) + ". Con menos, la lluvia de 100 años no significa nada.", "serie");
  if (anual.size() < 25) avisa("aviso", "Hay " + std::to_string(anual.size()) + " años. Para periodos de 50 años o más conviene tener 25 o más.");
  json T = d.value("periodos", json::array({2, 5, 10, 25, 50, 100, 200, 500}));
  {
    json r = corre("est.tendencia", {{"serie", anual}}, ctx);
    P.push_back(paso("tendencia", "¿La serie cambia con los años?", r));
    if (val(r, "p_ar1") < .05) avisa("aviso", "Los máximos tienen tendencia: un análisis de frecuencia corriente supone que no cambian.");
  }
  json f = corre("est.frecuencia", {{"serie", anual}, {"periodos", T}}, parte(ctx, .05, .15));
  P.push_back(paso("frecuencia", "Comparación de distribuciones", f));
  std::string dist = d.value("distribucion", "mejor");
  if (dist == "mejor") dist = elige_distribucion(f);
  json a = corre("est.ajuste", {{"serie", anual}, {"distribucion", dist}, {"periodos", T}}, parte(ctx, .15, .75));
  P.push_back(paso("ajuste", "Lluvia de cada periodo de retorno", a));
  // Cómo se leyó la lluvia cambia mucho el caudal: sin respuesta se llega solo hasta la lluvia
  const std::string lec = d.value("lectura", "");
  const double hf = lec == "fija" ? 1.13 : 1;
  json ll = json::array(), ll0 = json::array();
  for (auto& q : tab(a, "cuantiles")["filas"]) ll.push_back({q[0], std::max(0.0, q[1].get<double>() * hf)});
  if (hf > 1) avisa("nota", "La lluvia leída a una hora fija se multiplicó por 1.13 para llevarla a 24 horas corridas (Weiss, 1964).");
  if (lec == "no_se") avisa("aviso", "No se sabe cómo se leyó la lluvia y no se corrigió. Si se leyó una vez al día, a hora fija, la lluvia real es cerca de 13 % mayor y el caudal sube más que eso.");
  json idf = corre("met.idf", {{"origen_lluvia", "dyck_peschke"}, {"p24", ll}, {"periodos", T}}, ctx);
  P.push_back(paso("idf", "Curvas intensidad, duración y frecuencia", idf));
  json R = json::object();
  json nc_cal = nullptr;
  std::vector<Columna> col{{"T", "Periodo", "años"}};
  std::map<double, std::vector<double>> F;
  for (auto& q : ll) F[q[0]] = {};
  json series = json::array();
  auto suma = [&](const std::string& id, const std::string& n, const std::map<double, double>& v) {
    col.push_back({id, n, "m³/s"});
    for (auto& [t, w] : F) w.push_back(v.count(t) ? v.at(t) : NaN);
    series.push_back({{"columna", id}, {"tipo", "linea"}, {"eje_invertido", false}});
  };
  if (!lec.empty() && d.contains("nc") && !d["nc"].is_null() && d.contains("area") && d.contains("tc")) {
    const double A = d["area"], tc = d["tc"].is_object() ? d["tc"]["v"].get<double>() : d["tc"].get<double>();
    json q{{"area", A}, {"tc", d["tc"].is_object() ? d["tc"] : json{{"v", tc}, {"origen", "calculado"}}}, {"nc", d["nc"]}, {"lluvias", ll}};
    for (auto* k : {"forma", "exponente", "duracion", "dt", "lambda", "base", "reduccion"})
      if (d.contains(k)) q[k] = d[k];
    if (!q.contains("dt")) {  // intervalo cómodo, no mayor que la quinta parte del tiempo a la punta
      double m = 60 * .2 * .6 * tc;
      q["dt"] = m >= 60 ? 60 : m >= 30 ? 30 : m >= 15 ? 15 : m >= 10 ? 10 : 5;
    }
    if (!q.contains("reduccion") && A > 100) q["reduccion"] = "temez";
    json c = corre("hid.crecida", q, parte(ctx, .8, .9));
    P.push_back(paso("crecida", "Hidrogramas de diseño", c));
    std::map<double, double> v;
    for (auto& x : tab(c, "resumen")["filas"]) v[x[0]] = x[3];
    suma("hu", "Hidrograma unitario SCS", v);
    if (d.contains("longitud") && d.contains("pendiente") && A <= 3000) {
      std::map<double, double> w;
      json u;
      // Con Dyck y Peschke, la lluvia de una hora entre la media del día siempre da 24·(1/24)^0.25
      const double tor = d.value("torrencialidad", 24 * std::pow(1 / 24.0, .25));
      for (auto& x : ll)
        if (x[1].get<double>() > 0) {
          u = corre("hid.temez", {{"area", A}, {"longitud", d["longitud"]}, {"pendiente", d["pendiente"]}, {"lluvia", x[1]}, {"nc", d["nc"]}, {"torrencialidad", {{"v", tor}, {"origen", "calculado"}, {"nota", "Dyck y Peschke"}}}}, ctx);
          w[x[0]] = val(u, "q");
        }
      P.push_back(paso("temez", "Contraste con el racional de Témez", u));
      suma("temez", "Racional de Témez", w);
    }
    if (d.contains("caudales") && d["caudales"].size() >= 8) {
      const std::string dq = elige_distribucion(corre("est.frecuencia", {{"serie", d["caudales"]}, {"periodos", T}}, ctx));
      json u = corre("est.ajuste", {{"serie", d["caudales"]}, {"distribucion", dq}, {"periodos", T}}, ctx);
      P.push_back(paso("medidos", "Frecuencia de los caudales medidos", u));
      // La media de un día es menor que el pico: se lleva a pico para compararla con el hidrograma
      double fu = 1;
      if (d.value("caudales_de", "pico") == std::string("dia")) {
        json z = corre("hid.fuller", {{"area", A}, {"caudal_dia", tab(u, "cuantiles")["filas"].back()[1]}}, ctx);
        fu = val(z, "q") / tab(u, "cuantiles")["filas"].back()[1].get<double>();
        P.push_back(paso("fuller", "Del caudal medio de un día al pico", z));
        avisa("nota", "Los caudales medidos son medias de un día. Se multiplicaron por " + cifra(fu, 3) + " para estimar el pico (Fuller, 1914).");
      }
      std::map<double, double> w;
      for (auto& x : tab(u, "cuantiles")["filas"]) w[x[0]] = std::max(0.0, x[1].get<double>() * fu);
      suma("medido", fu > 1 ? "Caudales medidos, llevados a pico" : "Caudales medidos", w);
      // El número de curva con que la tormenta da lo medido, en el mayor periodo que los años de registro sostienen
      double T0 = 0;
      for (auto& [t, x] : w)
        if (t <= d["caudales"].size() && v.count(t)) T0 = t;
      if (T0 > 0 && w[T0] > 0) {
        json q1 = q;
        for (auto& x : ll)
          if (x[0] == T0) q1["lluvias"] = json::array({x});
        auto pico = [&](double nc) {
          q1["nc"] = {{"v", nc}, {"origen", "calculado"}};
          return tab(corre("hid.crecida", q1, ctx), "resumen")["filas"][0][3].get<double>();
        };
        double a = 35, b = 98;
        if (pico(a) < w[T0] && pico(b) > w[T0]) {
          for (int i = 0; i < 24; i++) (pico((a + b) / 2) < w[T0] ? a : b) = (a + b) / 2;
          nc_cal = {{"v", std::round(5 * (a + b)) / 10}, {"T", T0}, {"q", w[T0]}, {"anios", d["caudales"].size()}};
          avisa("nota", "Con un número de curva de " + cifra(nc_cal["v"], 3) + ", el hidrograma da los " + cifra(w[T0], 3) + " m³/s medidos para " + cifra(T0, 3) + " años. El que se usó es " + cifra(d["nc"].is_object() ? d["nc"]["v"].get<double>() : d["nc"].get<double>(), 3) + ".");
        }
        if (d["caudales"].size() < 20) avisa("aviso", "Solo hay " + std::to_string(d["caudales"].size()) + " años de caudal medido. Sirven hasta cerca de " + cifra(T0, 3) + " años de periodo de retorno; lo demás es extrapolación.");
      }
      double k = v.rbegin()->second / w.rbegin()->second;
      if (k < .5 || k > 2)
        avisa("grave", "El hidrograma unitario da " + std::string(k < 1 ? "menos de la mitad" : "más del doble") + " de lo que dicen los caudales medidos. Revise el número de curva y la tormenta antes de usarlo.");
    } else
      avisa("aviso", "No hay caudales medidos para contrastar. El resultado depende del número de curva.");
    json filas = json::array();
    for (auto& [t, w] : F) {
      json g{t};
      for (double x : w) g.push_back(std::isnan(x) ? json(nullptr) : json(x));
      filas.push_back(g);
    }
    json cs = json::array();
    for (auto& c2 : col) cs.push_back({{"id", c2.id}, {"nombre", c2.nombre}, {"unidad", c2.unidad}});
    R = {{"tablas", json::array({{{"id", "metodos"}, {"nombre", "Caudal máximo por método"}, {"columnas", cs}, {"filas", filas}, {"rotulos", json::array()}}})},
         {"graficos", json::array({{{"titulo", "Caudal máximo por método"}, {"tabla", "metodos"}, {"x", "T"}, {"escala_x", "log"}, {"series", series}}})}};
  } else
  {
    const bool c0 = d.contains("area") && d.contains("tc"), n0 = d.contains("nc") && !d["nc"].is_null();
    std::vector<std::string> fa;
    if (!c0) fa.push_back("la cuenca");
    if (!n0) fa.push_back("el número de curva");
    if (lec.empty()) fa.push_back("decir cómo se leyó la lluvia");
    std::string q = fa[0];
    for (size_t i = 1; i < fa.size(); i++) q += (i + 1 == fa.size() ? " y " : ", ") + fa[i];
    avisa("aviso", "Para llegar al caudal falta " + q + ". Por ahora queda la lluvia de diseño.");
  }
  ctx.informa(1);
  json S{{"pasos", P}, {"resumen", R}, {"avisos", av}, {"lluvias", ll}, {"distribucion", dist}, {"anios", anual.size()}};
  if (!nc_cal.is_null()) S["nc_calibrado"] = nc_cal;
  return S;
}

json estudio_serie(const json& d, const Contexto& ctx) {
  json P = json::array(), av = json::array();
  const std::string tipo = d.value("tipo", "lluvia");
  const bool ll = tipo == "lluvia" || tipo == "etp";  // se suman; los demás se promedian
  const json& v = d["serie"];
  const int ini = d["inicio"];
  const long z0 = dia_corrido(ini / 10000, ini / 100 % 100, ini % 100);
  // Serie diaria con su fecha, para el gráfico, y cuadro de datos por mes
  json dia = json::array();
  std::map<int, std::array<int, 13>> C;
  int huecos = 0;
  Vec x;
  for (size_t i = 0; i < v.size(); i++) {
    Fecha f = fecha(z0 + (long)i);
    dia.push_back({f.a * 10000 + f.m * 100 + f.d, v[i]});
    if (v[i].is_null()) huecos++;
    else C[f.a][f.m]++, x.push_back(v[i]);
    C[f.a];
  }
  if (x.size() < 30) throw Error("dato", "La serie tiene menos de 30 datos.");
  json qc = json::array();
  for (auto& [a, m] : C) {
    json f{a};
    for (int k = 1; k <= 12; k++) f.push_back(100.0 * m[k] / dias_mes(a, k));
    qc.push_back(f);
  }
  ctx.informa(.1);
  P.push_back(paso("descriptiva", "Resumen de los datos", corre("est.descriptiva", {{"serie", x}}, ctx)));
  json m = corre("met.mensual", {{"inicio", ini}, {"serie", v}, {"operacion", ll ? "suma" : "media"}}, parte(ctx, .1, .3));
  P.push_back(paso("mensual", "Régimen de cada mes", m));
  std::map<int, std::pair<double, int>> A;
  for (auto& f : tab(m, "mensual")["filas"])
    if (f[3].is_number()) A[f[1]].first += f[3].get<double>(), A[f[1]].second++;
  json an = json::array();
  for (auto& [a, q] : A)
    if (q.second == 12) an.push_back({a, ll ? q.first : q.first / 12});
  if (an.size() >= 8) {
    P.push_back(paso("tendencia", "Tendencia del total anual", corre("est.tendencia", {{"serie", an}}, ctx)));
    P.push_back(paso("cambio", "Cambio brusco", corre("est.cambio", {{"serie", an}}, parte(ctx, .3, .5))));
  } else
    av.push_back({{"nivel", "nota"}, {"texto", "Hay menos de 8 años completos: no se buscan tendencias."}});
  if (tipo == "lluvia") {
    json s = json::array();
    int mi = 0, vacios = 0;
    for (auto& f : tab(m, "mensual")["filas"]) {
      if (!mi) mi = f[2];
      s.push_back(f[3]);
      vacios += f[3].is_null();
    }
    if (s.size() - vacios >= 120)
      for (int e : {3, 12}) {
        try {
          P.push_back(paso("spi" + std::to_string(e), "Sequía: SPI de " + std::to_string(e) + " meses",
                           corre("met.sequia", {{"serie", s}, {"mes_inicial", mi}, {"indice", "spi"}, {"escala", e}}, parte(ctx, .5, .8))));
        } catch (const Error& q) {
          av.push_back({{"nivel", "nota"}, {"texto", std::string("SPI: ") + q.what()}});
          break;
        }
      }
  }
  if (tipo == "caudal") P.push_back(paso("duracion", "Curva de duración", corre("hid.duracion", {{"caudales", x}}, ctx)));
  auto tabla = [](const char* id, const char* n, json c, json f) {
    return json{{"id", id}, {"nombre", n}, {"columnas", c}, {"filas", f}, {"rotulos", json::array()}};
  };
  std::string u = d.value("unidad", ll ? "mm" : ""), no = d.value("nombre", "Valor");
  json cq = json::array({{{"id", "anio"}, {"nombre", "Año"}, {"unidad", ""}}});
  static const char* M[12] = {"Ene", "Feb", "Mar", "Abr", "May", "Jun", "Jul", "Ago", "Set", "Oct", "Nov", "Dic"};
  for (int k = 0; k < 12; k++) cq.push_back({{"id", "m" + std::to_string(k + 1)}, {"nombre", M[k]}, {"unidad", "%"}});
  json R{{"tablas", json::array({tabla("diaria", "Serie diaria", json::array({{{"id", "f"}, {"nombre", "Fecha"}, {"unidad", ""}}, {{"id", "v"}, {"nombre", no}, {"unidad", u}}}), dia),
                                 tabla("anual", ll ? "Total anual" : "Media anual", json::array({{{"id", "a"}, {"nombre", "Año"}, {"unidad", ""}}, {{"id", "v"}, {"nombre", ll ? "Total" : "Media"}, {"unidad", u}}}), an),
                                 tabla("completos", "Días con dato de cada mes", cq, qc)})},
         {"graficos", json::array({{{"titulo", no}, {"tabla", "diaria"}, {"x", "f"}, {"escala_x", "fecha"}, {"series", json::array({{{"columna", "v"}, {"tipo", tipo == "lluvia" ? "barras" : "linea"}}})}},
                                   {{"titulo", ll ? "Total de cada año" : "Media de cada año"}, {"tabla", "anual"}, {"x", "a"}, {"escala_x", "lineal"}, {"series", json::array({{{"columna", "v"}, {"tipo", "barras"}}})}}})}};
  ctx.informa(1);
  return {{"pasos", P}, {"resumen", R}, {"avisos", av}, {"huecos", huecos}, {"dias", v.size()}};
}

// Lluvia, ETP y temperatura sin huecos, desde lo que haya en el proyecto. La ETP puede venir medida, salir de la
// temperatura, o completarse con ella donde falte.
struct Clima {
  Vec p, e, t, tl;  // tl: temperatura sin huecos, para la nieve
  long z0 = 0;
};
static Clima clima(const json& d, json& P, json& av, const Contexto& ctx) {
  const size_t n = d["lluvia"].size();
  const int ini = d["inicio"];
  const long z0 = dia_corrido(ini / 10000, ini / 100 % 100, ini % 100);
  auto num = [](const json& v) { return v.is_number() ? v.get<double>() : NaN; };
  auto hay = [](const Vec& v) { return std::any_of(v.begin(), v.end(), [](double x) { return !std::isnan(x); }); };
  Vec p(n), e(n, NaN), t(n, NaN);
  for (size_t i = 0; i < n; i++) p[i] = num(d["lluvia"][i]);
  if (d.contains("tmed"))
    for (size_t i = 0; i < std::min(n, d["tmed"].size()); i++) t[i] = num(d["tmed"][i]);
  else if (d.contains("tmin") && d.contains("tmax"))
    for (size_t i = 0; i < std::min({n, d["tmin"].size(), d["tmax"].size()}); i++) t[i] = (num(d["tmin"][i]) + num(d["tmax"][i])) / 2;
  if (d.contains("etp"))
    for (size_t i = 0; i < std::min(n, d["etp"].size()); i++) e[i] = num(d["etp"][i]);
  const size_t fa = std::count_if(e.begin(), e.end(), [](double x) { return std::isnan(x); });
  const bool me_ = hay(e);
  if (!me_ && !hay(t)) throw Error("falta", "Falta la evapotranspiración, o la temperatura para calcularla.", "etp");
  if (!me_ && !d.contains("lat")) throw Error("falta", "Falta la latitud para calcular la evapotranspiración.", "lat");
  if (fa && hay(t) && d.contains("lat")) {
    json T = json::array();
    for (double x : t) T.push_back(std::isnan(x) ? json(nullptr) : json(x));
    json r = corre("met.oudin", {{"inicio", ini}, {"tmed", T}, {"lat", d["lat"]}}, ctx);
    P.push_back(paso("etp", "Evapotranspiración desde la temperatura", r));
    auto& f = tab(r, "diaria")["filas"];
    Vec o(n, NaN);
    for (size_t i = 0; i < n && i < f.size(); i++) o[i] = num(f[i][1]);
    // Donde hay medida, la calculada se corrige mes a mes para que continúe la misma serie
    std::array<std::pair<double, double>, 13> w{};
    for (size_t i = 0; i < n; i++)
      if (!std::isnan(e[i]) && !std::isnan(o[i])) w[fecha(z0 + (long)i).m].first += e[i], w[fecha(z0 + (long)i).m].second += o[i];
    size_t c = 0;
    for (size_t i = 0; i < n; i++)
      if (std::isnan(e[i]) && !std::isnan(o[i])) {
        const auto& k = w[fecha(z0 + (long)i).m];
        e[i] = o[i] * (me_ && k.second > 0 ? k.first / k.second : 1), c++;
      }
    if (me_ && c) av.push_back({{"nivel", "nota"}, {"texto", "La evapotranspiración no cubre toda la lluvia: " + std::to_string(c) + " días se completaron desde la temperatura, corregida para seguir su serie."}});
  }
  // Huecos cortos: la lluvia se toma como cero y la ETP como la media de ese mes
  std::map<int, std::pair<double, int>> me;
  for (size_t i = 0; i < n; i++)
    if (!std::isnan(e[i])) me[fecha(z0 + (long)i).m].first += e[i], me[fecha(z0 + (long)i).m].second++;
  int hp = 0, he = 0;
  for (size_t i = 0; i < n; i++) {
    if (std::isnan(p[i])) p[i] = 0, hp++;
    if (std::isnan(e[i])) {
      auto& w = me[fecha(z0 + (long)i).m];
      e[i] = w.second ? w.first / w.second : 0;
      he++;
    }
  }
  if (hp) av.push_back({{"nivel", hp > .05 * n ? "aviso" : "nota"}, {"texto", std::to_string(hp) + " días sin lluvia registrada se tomaron como cero."}});
  if (he) av.push_back({{"nivel", he > .2 * n ? "aviso" : "nota"}, {"texto", std::to_string(he) + " días sin evapotranspiración tomaron la media de su mes."}});
  // Para la nieve, los días sin temperatura toman la media de su mes
  Vec tl = t;
  std::array<std::pair<double, int>, 13> w{};
  for (size_t i = 0; i < n; i++)
    if (!std::isnan(t[i])) w[fecha(z0 + (long)i).m].first += t[i], w[fecha(z0 + (long)i).m].second++;
  for (size_t i = 0; i < n; i++)
    if (const auto& q0 = w[fecha(z0 + (long)i).m]; std::isnan(tl[i])) tl[i] = q0.second ? q0.first / q0.second : 0;
  return {p, e, t, tl, z0};
}

json clima_diario(const json& d, const Contexto& ctx) {
  json P = json::array(), av = json::array();
  const Clima c = clima(d, P, av, ctx);
  return {{"p", c.p}, {"e", c.e}, {"avisos", av}};
}
json estudio_sin_aforo(const json& d, const Contexto& ctx) {
  json P = json::array(), av = json::array();
  const Clima c = clima(d, P, av, ctx);
  const size_t n = c.p.size();
  const double A = d["area"];
  json S = json::array();
  for (size_t i = 0; i < n; i++) S.push_back({c.p[i], c.e[i]});
  json w{{"series", S}, {"inicio", d["inicio"]}, {"area", A}};
  for (auto* o : {"saber", "q_medio", "q_meses", "tolerancia", "vecinas", "ganancia", "muestras"})
    if (d.contains(o)) w[o] = d[o];
  json r = corre("mod.sin_aforo", w, parte(ctx, .02, .92));
  P.push_back(paso("generado", "Caudal generado con GR4J", r));
  for (auto& a : r["avisos"]) av.push_back(a);
  if (d.contains("q_nota")) av.push_back({{"nivel", "aviso"}, {"texto", d["q_nota"]}});
  // Año promedio, para el método de la sierra
  std::array<double, 12> pm{}, em{};
  std::array<int, 12> dm{};
  for (size_t i = 0; i < n; i++) {
    const int m = fecha(c.z0 + (long)i).m - 1;
    pm[m] += c.p[i], em[m] += c.e[i], dm[m]++;
  }
  json an = json::array();
  double Pa = 0;
  for (int m = 0; m < 12; m++) {
    const double k = dm[m] ? (m == 1 ? 28.25 : dias_mes(2001, m + 1)) / dm[m] : 0;
    an.push_back({pm[m] * k, em[m] * k}), Pa += pm[m] * k;
  }
  const std::string sa = w.value("saber", "nada");
  double Qc = sa == "medio" ? d["q_medio"].get<double>() : NaN;
  if (sa == "meses") {
    Qc = 0;
    for (int m = 0; m < 12; m++) Qc += d["q_meses"][m].get<double>() * (m == 1 ? 28.25 : dias_mes(2001, m + 1)) / 365.25;
  }
  json rl = nullptr;
  {
    json l{{"anio", an}, {"area", A}};
    const double C = Qc / A * 86.4 * 365.25 / Pa;
    if (!std::isnan(C) && C > .01 && C < .99) l["coeficiente"] = "propio", l["C"] = C;
    for (auto* o : {"retencion", "region", "agotamiento"})
      if (d.contains(o)) l[o] = d[o];
    try {
      rl = corre("mod.lutz_scholz", l, ctx);
      P.push_back(paso("lutz", "Lutz Scholz, año promedio", rl));
    } catch (const Error& x) {
      av.push_back({{"nivel", "nota"}, {"texto", std::string("Lutz Scholz no se pudo aplicar. ") + x.what()}});
    }
  }
  // Lo que dice cada método del caudal medio, uno al lado del otro
  json cf = json::array(), cr = json::array();
  auto fila = [&](const char* t, double q, double lo = NaN, double hi = NaN) {
    if (std::isnan(q)) return;
    cf.push_back({(int)cf.size() + 1, q, std::isnan(lo) ? json(nullptr) : json(lo), std::isnan(hi) ? json(nullptr) : json(hi), q / A * 86.4 * 365.25, q / A * 86.4 * 365.25 / Pa * 100});
    cr.push_back(t);
  };
  fila("Conocido", Qc);
  fila("GR4J, generado", val(r, "medio"), val(r, "medio_lo"), val(r, "medio_hi"));
  if (rl.is_object()) fila(std::isnan(Qc) ? "Lutz Scholz, con C de Turc" : "Lutz Scholz, con el C conocido", val(rl, "medio"));
  fila("Turc y Pike", val(r, "q_turc"));
  fila("Budyko y Fu", val(r, "q_fu"));
  json rg = tab(r, "regimen");
  if (rl.is_object()) {
    rg["columnas"].push_back({{"id", "l"}, {"nombre", "Lutz Scholz"}, {"unidad", "m³/s"}});
    auto& Y = tab(rl, "medio")["filas"];
    for (size_t i = 0; i < 12; i++) rg["filas"][i].push_back(Y[i][6]);
  }
  json G = json::array(), gs = json::array({{{"columna", "lo"}, {"tipo", "banda_inf"}}, {{"columna", "hi"}, {"tipo", "banda_sup"}}, {{"columna", "q"}, {"tipo", "linea"}}});
  if (rl.is_object()) gs.push_back({{"columna", "l"}, {"tipo", "linea"}});
  if (sa == "meses") gs.push_back({{"columna", "s"}, {"tipo", "puntos"}});
  for (auto& g : r["graficos"])
    G.push_back(g["tabla"] == "regimen" ? json{{"titulo", "Caudal medio de cada mes"}, {"tabla", "regimen"}, {"x", "m"}, {"escala_x", "clases"}, {"series", gs}} : g);
  json tt = json::array({{{"id", "comparacion"}, {"nombre", "Caudal medio según cada método"},
                          {"columnas", json::array({{{"id", "n"}, {"nombre", "Método"}, {"unidad", ""}}, {{"id", "q"}, {"nombre", "Caudal medio"}, {"unidad", "m³/s"}}, {{"id", "lo"}, {"nombre", "Límite bajo"}, {"unidad", "m³/s"}}, {{"id", "hi"}, {"nombre", "Límite alto"}, {"unidad", "m³/s"}}, {{"id", "l"}, {"nombre", "Escurre"}, {"unidad", "mm/año"}}, {{"id", "c"}, {"nombre", "De la lluvia"}, {"unidad", "%"}}})},
                          {"filas", cf}, {"rotulos", cr}}});
  for (auto& t : r["tablas"]) tt.push_back(t["id"] == "regimen" ? rg : t);
  G.push_back({{"titulo", "Caudal medio según cada método"}, {"tabla", "comparacion"}, {"x", "n"}, {"escala_x", "clases"}, {"series", json::array({{{"columna", "q"}, {"tipo", "barras"}}})}});
  ctx.informa(1);
  return {{"modo", "generado"}, {"saber", sa}, {"lluvia_anual", Pa}, {"pasos", P}, {"resumen", {{"tablas", tt}, {"graficos", G}}}, {"avisos", av}};
}

json estudio_caudales(const json& d0, const Contexto& ctx) {
  json P = json::array(), av = json::array(), d = d0;
  // Se trabaja desde un poco antes del primer caudal medido hasta el último. Lo de antes sirve de calentamiento
  const size_t n0 = d0["lluvia"].size();
  const int cal0 = d0.value("calentamiento", 365), ini0 = d0["inicio"];
  const long zi = dia_corrido(ini0 / 10000, ini0 / 100 % 100, ini0 % 100);
  const json& Q0 = d0["caudal"];
  size_t qa = n0, qb = 0;
  for (size_t i = 0; i < std::min(n0, Q0.size()); i++)
    if (Q0[i].is_number()) qa = std::min(qa, i), qb = i + 1;
  if (!qb) throw Error("falta", "La serie de caudal no coincide en el tiempo con la lluvia.", "caudal");
  const size_t i0 = qa > (size_t)cal0 ? qa - cal0 : 0, i1 = qb;
  const Clima todo = clima(d0, P, av, ctx);
  auto corta = [&](const Vec& v) { return Vec(v.begin() + i0, v.begin() + i1); };
  const Vec p = corta(todo.p), e = corta(todo.e), t = corta(todo.t), tl = corta(todo.tl);
  const size_t n = i1 - i0;
  const long z0 = zi + (long)i0;
  const Fecha f0 = fecha(z0);
  const int ini = f0.a * 10000 + f0.m * 100 + f0.d;
  auto num = [](const json& v) { return v.is_number() ? v.get<double>() : NaN; };
  Vec q(n, NaN);
  for (size_t i = 0; i < n && i0 + i < Q0.size(); i++) q[i] = num(Q0[i0 + i]);
  json S = json::array();
  for (size_t i = 0; i < n; i++) S.push_back({p[i], e[i], std::isnan(q[i]) ? json(nullptr) : json(q[i])});
  // Periodo para calibrar: [desde, hasta], como AAAAMMDD. Aquí, los días de la serie que empieza en f0
  long pi = 0, pf = 0;
  if (d.contains("periodo") && d["periodo"].is_array() && d["periodo"].size() == 2) {
    const int a = d["periodo"][0], b = d["periodo"][1];
    if (!fecha_valida(a) || !fecha_valida(b) || a >= b) throw Error("dato", "El periodo para calibrar necesita dos fechas, la primera antes que la segunda.", "periodo");
    pi = std::max(1L, dia_corrido(a / 10000, a / 100 % 100, a % 100) - z0 + 1), pf = std::min((long)n, dia_corrido(b / 10000, b / 100 % 100, b % 100) - z0 + 1);
    if (pf <= pi) throw Error("dato", "En ese periodo no hay caudal medido.", "periodo");
  }
  json mods = d.value("modelos", json::array({"mod.gr4j_calibrar"}));
  std::vector<std::pair<std::string, json>> R;
  int k = 0;
  for (auto& m : mods) {
    json w{{"series", S}, {"area", d["area"]}};
    for (auto* o : {"objetivo", "parte", "calentamiento", "algoritmo", "evaluaciones"})
      if (d.contains(o)) w[o] = d[o];
    if (pf > 0) w["cal_ini"] = pi, w["cal_fin"] = pf;
    json fi = Registro::uno().ficha(m);
    const bool nieve = d.value("nieve", "no") != std::string("no");
    for (auto& en : fi["entradas"]) {
      if (en["id"] == "nieve" && nieve) w["nieve"] = d["nieve"];
      if (en["id"] == "temperatura" && nieve) {
        if (std::none_of(t.begin(), t.end(), [](double x) { return !std::isnan(x); })) throw Error("falta", "Para contar la nieve hace falta la temperatura.", "nieve");
        json T = json::array();
        for (double x : tl) T.push_back(x);
        w["temperatura"] = T;
      }
      for (auto* o : {"z", "franjas", "grad_t", "grad_p"})
        if (nieve && en["id"] == o && d.contains(o)) w[o] = d[o];
      if (en["id"] == "topografia" && d.contains("topografia")) w["topografia"] = d["topografia"];
      if (en["id"] == "inicio") w["inicio"] = ini;
    }
    try {
      json r = corre(m, w, parte(ctx, .05 + .9 * k / mods.size(), .05 + .9 * (k + 1) / mods.size()));
      R.push_back({fi["nombre"], r});
      P.push_back(paso(m, fi["nombre"], r));
    } catch (const Error& x) {
      if (x.codigo == "cancelado") throw;
      av.push_back({{"nivel", "aviso"}, {"texto", fi["nombre"].get<std::string>() + ": " + x.what()}});
    }
    k++;
  }
  if (R.empty()) throw Error("dato", av.empty() ? "Ningún modelo pudo calcular." : av.back()["texto"].get<std::string>());
  // Observado y simulado con su fecha, curvas de duración y régimen mensual de cada modelo
  json cd = json::array({{{"id", "f"}, {"nombre", "Fecha"}, {"unidad", ""}}, {{"id", "p"}, {"nombre", "Lluvia"}, {"unidad", "mm"}}, {{"id", "o"}, {"nombre", "Observado"}, {"unidad", "m³/s"}}});
  json sd = json::array({{{"columna", "p"}, {"tipo", "barras"}, {"eje_invertido", true}}, {{"columna", "o"}, {"tipo", "linea"}}});
  std::vector<Vec> sim;
  for (size_t i = 0; i < R.size(); i++) {
    std::string id = "s" + std::to_string(i), nn = R[i].first;
    nn = nn.substr(0, nn.find(':'));
    cd.push_back({{"id", id}, {"nombre", nn}, {"unidad", "m³/s"}});
    sd.push_back({{"columna", id}, {"tipo", "linea"}});
    Vec s(n, NaN);
    auto& t0 = tab(R[i].second, "caudal");
    int cs = 0, ct = 0;
    for (size_t c = 0; c < t0["columnas"].size(); c++) {
      if (t0["columnas"][c]["id"] == "s") cs = c;
      if (t0["columnas"][c]["id"] == "t") ct = c;
    }
    size_t r0 = 0;
    for (auto& f : t0["filas"]) {
      size_t j = f[ct].is_number() ? (size_t)f[ct].get<double>() - 1 : r0;
      if (j < n) s[j] = num(f[cs]);
      r0++;
    }
    sim.push_back(s);
  }
  json fd = json::array(), cu = json::array(), rg = json::array(), cmp = json::array(), ro = json::array();
  for (size_t i = 0; i < n; i++) {
    Fecha f = fecha(z0 + (long)i);
    json w{f.a * 10000 + f.m * 100 + f.d, p[i], std::isnan(q[i]) ? json(nullptr) : json(q[i])};
    for (auto& s : sim) w.push_back(std::isnan(s[i]) ? json(nullptr) : json(s[i]));
    fd.push_back(w);
  }
  const int cal = d.value("calentamiento", 365);
  std::vector<Vec> S2(1 + sim.size());
  std::vector<std::array<std::pair<double, int>, 13>> M(1 + sim.size());
  for (size_t i = cal; i < n; i++) {
    if (std::isnan(q[i])) continue;
    int m = fecha(z0 + (long)i).m;
    bool bien = true;
    for (auto& s : sim) bien &= !std::isnan(s[i]);
    if (!bien) continue;
    S2[0].push_back(q[i]);
    M[0][m].first += q[i], M[0][m].second++;
    for (size_t j = 0; j < sim.size(); j++) S2[j + 1].push_back(sim[j][i]), M[j + 1][m].first += sim[j][i], M[j + 1][m].second++;
  }
  for (auto& s : S2) std::sort(s.begin(), s.end(), std::greater<>());
  if (S2[0].size() > 30)
    for (int i = 1; i < 200; i++) {
      json w{i / 2.0};
      for (auto& s : S2) w.push_back(s[(size_t)((s.size() - 1) * i / 200.0)]);
      cu.push_back(w);
    }
  json rm = json::array();
  static const char* MES[12] = {"Ene", "Feb", "Mar", "Abr", "May", "Jun", "Jul", "Ago", "Set", "Oct", "Nov", "Dic"};
  for (int k = 0; k < 12; k++) {  // el año hidrológico empieza en setiembre
    const int m = (k + 8) % 12 + 1;
    json w{m};
    for (auto& x : M) w.push_back(x[m].second ? json(x[m].first / x[m].second) : json(nullptr));
    rg.push_back(w);
    rm.push_back(MES[m - 1]);
  }
  auto cols = [&](const char* id, const char* nx, const char* ux) {
    json c = json::array({{{"id", id}, {"nombre", nx}, {"unidad", ux}}, {{"id", "o"}, {"nombre", "Observado"}, {"unidad", "m³/s"}}});
    for (size_t i = 3; i < cd.size(); i++) c.push_back(cd[i]);
    return c;
  };
  json sl = json::array();
  for (size_t i = 1; i < sd.size(); i++) {
    sl.push_back(sd[i]);
    sl.back()["color"] = (int)i;  // cada modelo lleva el mismo color en todas las figuras
  }
  static const char* I[6] = {"kge_c", "nse_c", "pbias_c", "kge_v", "nse_v", "pbias_v"};
  for (size_t i = 0; i < R.size(); i++) {
    json w{(int)i + 1};
    for (auto* x : I) {
      double y = val(R[i].second, x);
      w.push_back(std::isnan(y) ? json(nullptr) : json(y));
    }
    cmp.push_back(w);
    ro.push_back(cd[3 + i]["nombre"]);
  }
  auto tabla = [](const char* id, const char* nn, json c, json f, json r = json::array()) {
    return json{{"id", id}, {"nombre", nn}, {"columnas", c}, {"filas", f}, {"rotulos", r}};
  };
  json cc = json::array({{{"id", "n"}, {"nombre", "Modelo"}, {"unidad", ""}}, {{"id", "kge_c"}, {"nombre", "KGE, calibración"}, {"unidad", ""}}, {{"id", "nse_c"}, {"nombre", "NSE, calibración"}, {"unidad", ""}},
                         {{"id", "pbias_c"}, {"nombre", "Sesgo, calibración"}, {"unidad", "%"}}, {{"id", "kge_v"}, {"nombre", "KGE, comprobación"}, {"unidad", ""}}, {{"id", "nse_v"}, {"nombre", "NSE, comprobación"}, {"unidad", ""}},
                         {{"id", "pbias_v"}, {"nombre", "Sesgo, comprobación"}, {"unidad", "%"}}});
  json Z{{"tablas", json::array({tabla("comparacion", "Comparación de modelos", cc, cmp, ro), tabla("diaria", "Caudal diario", cd, fd),
                                 tabla("duracion", "Curvas de duración", cols("e", "Tiempo que se iguala o supera", "%"), cu), tabla("regimen", "Caudal medio de cada mes", cols("m", "Mes", ""), rg, rm)})},
         {"graficos", json::array({{{"titulo", "Caudal observado y simulado"}, {"tabla", "diaria"}, {"x", "f"}, {"escala_x", "fecha"}, {"series", sd}},
                                   {{"titulo", "Curvas de duración"}, {"tabla", "duracion"}, {"x", "e"}, {"escala_x", "semilog"}, {"series", sl}},
                                   {{"titulo", "Caudal medio de cada mes"}, {"tabla", "regimen"}, {"x", "m"}, {"escala_x", "clases"}, {"series", sl}}})}};
  // El mejor modelo, punto por punto, y la fecha desde la que se comprueba
  int mj = 0;
  double kg = -1e9;
  for (size_t i = 0; i < R.size(); i++)
    for (auto* x : {"kge_v", "kge_c"})
      if (double y = val(R[i].second, x); !std::isnan(y)) {
        if (y > kg) kg = y, mj = (int)i;
        break;
      }
  json pu = json::array(), ig = json::array();
  double mx = 0;
  const size_t salta = std::max<size_t>(1, (n - cal) / 3000);
  for (size_t i = cal; i < n; i += salta)
    if (!std::isnan(q[i]) && !std::isnan(sim[mj][i])) pu.push_back({q[i], sim[mj][i], nullptr}), mx = std::max({mx, q[i], sim[mj][i]});
  pu.push_back({0, nullptr, 0}), pu.push_back({mx, nullptr, mx});
  Z["tablas"].push_back(tabla("puntos", "Simulado contra observado", json::array({{{"id", "o"}, {"nombre", "Caudal observado"}, {"unidad", "m³/s"}}, {{"id", "s"}, {"nombre", "Un día"}, {"unidad", "m³/s"}}, {{"id", "i"}, {"nombre", "Igualdad"}, {"unidad", "m³/s"}}}), pu));
  json caja = json::array();
  for (auto [id, nn] : {std::pair{"nse", "NSE"}, {"kge", "KGE"}})
    for (auto* s : {"_v", "_c"})
      if (double y = val(R[mj].second, (std::string(id) + s).c_str()); !std::isnan(y)) {
        char b[40];
        std::snprintf(b, sizeof b, "%s = %.2f", nn, y);
        caja.push_back(b);
        break;
      }
  Z["graficos"].insert(Z["graficos"].begin() + 1, json{{"titulo", cd[3 + mj]["nombre"].get<std::string>() + " contra lo observado"}, {"tabla", "puntos"}, {"x", "o"}, {"escala_x", "lineal"}, {"eje_y", "Caudal simulado"}, {"caja", caja}, {"series", json::array({{{"columna", "s"}, {"tipo", "puntos"}}, {{"columna", "i"}, {"tipo", "guia"}}})}});
  const double pc = d.contains("parte") && d["parte"].is_number() ? d["parte"].get<double>() : 60;
  if (pf > 0) {
    json k = json::array();
    for (auto [x, t] : {std::pair{pi, "Calibración"}, {pf + 1, "Comprobación"}})
      if (x <= (long)n) {
        const Fecha f = fecha(z0 + x - 1);
        k.push_back({{"x", f.a * 10000 + f.m * 100 + f.d}, {"texto", t}});
      }
    Z["graficos"][0]["marcas"] = k;
  } else if (pc < 100 && n > (size_t)cal) {
    const Fecha f = fecha(z0 + cal + (long)((n - cal) * pc / 100));
    Z["graficos"][0]["marcas"] = json::array({{{"x", f.a * 10000 + f.m * 100 + f.d}, {"texto", "Comprobación"}}});
  }
  // Con lluvia fuera de ese tramo, el mejor modelo da el caudal de toda la serie
  if (n0 > n + 30) {
    std::string id;
    for (auto& m : mods)
      if (Registro::uno().ficha(m)["nombre"] == R[mj].first) id = m;
    const std::string simula = id.substr(0, id.find("_calibrar"));
    json w{{"area", d["area"]}, {"calentamiento", cal}}, SS = json::array();
    for (size_t i = 0; i < n0; i++) SS.push_back({todo.p[i], todo.e[i], i < Q0.size() ? Q0[i] : json(nullptr)});
    w["series"] = SS;
    json fi = Registro::uno().ficha(simula);
    const bool nieve = d.value("nieve", "no") != std::string("no");
    for (auto& en : fi["entradas"]) {
      const std::string k = en["id"];
      if (double y = val(R[mj].second, k); !std::isnan(y)) w[k] = {{"v", y}, {"origen", "calculado"}, {"nota", "Calibración"}};
      if (k == "topografia" && d.contains("topografia")) w[k] = d[k];
      if (nieve && k == "nieve") w[k] = d[k];
      if (nieve && k == "temperatura") w[k] = todo.tl;
      for (auto* o : {"z", "franjas", "grad_t", "grad_p"})
        if (nieve && k == o && d.contains(o)) w[k] = d[o];
    }
    try {
      json r = corre(simula, w, ctx);
      json f = json::array();
      auto& tq = tab(r, "caudal");
      for (size_t i = 0; i < n0; i++) {
        const Fecha x = fecha(zi + (long)i);
        f.push_back({x.a * 10000 + x.m * 100 + x.d, todo.p[i], i < Q0.size() && Q0[i].is_number() ? Q0[i] : json(nullptr), tq["filas"][i][3]});
      }
      Z["tablas"].push_back(tabla("extendida", "Caudal de toda la serie", json::array({cd[0], cd[1], cd[2], cd[3 + mj]}), f));
      Z["graficos"].push_back({{"titulo", "Caudal de toda la serie, con " + cd[3 + mj]["nombre"].get<std::string>()}, {"tabla", "extendida"}, {"x", "f"}, {"escala_x", "fecha"}, {"series", json::array({sd[0], sd[1], sd[2 + mj]})}});
    } catch (const Error& x) {
      av.push_back({{"nivel", "nota"}, {"texto", std::string("No se pudo extender el caudal a toda la lluvia: ") + x.what()}});
    }
  }
  ctx.informa(1);
  return {{"pasos", P}, {"resumen", Z}, {"avisos", av}, {"desde", ini}, {"dias", n}, {"mejor", mj}};
}
}  // namespace ys
