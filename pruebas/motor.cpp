// Pruebas del motor. Los casos están en pruebas/casos; salen de una segunda implementación en Python y de ejemplos
// publicados.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <random>
#include <doctest/doctest.h>
#include "modeling/busca.h"
#include "modeling/incertidumbre.h"
#include "modeling/modelos.h"
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include "core/expresion.h"
#include "core/numerico.h"
#include "core/registro.h"
#include "data/csv.h"
#include "data/fechas.h"
#include "data/reconoce.h"
#include "projects/estudio.h"
#include "projects/proyecto.h"
#include "projects/series.h"
using namespace ys;
static std::map<std::string, double> valores(const json& r) {
  std::map<std::string, double> m;
  for (auto& v : r["valores"]) m[v["id"]] = v["v"].is_null() ? NaN : v["v"].get<double>();
  return m;
}
// Una celda: «tabla/id/fila/columna», con la fila desde 0
static double celda(const json& r, const std::string& k) {
  std::vector<std::string> p;
  std::stringstream q(k);
  for (std::string x; std::getline(q, x, '/');) p.push_back(x);
  for (auto& t : r["tablas"])
    if (t["id"] == p[1])
      for (size_t c = 0; c < t["columnas"].size(); c++)
        if (t["columnas"][c]["id"] == p[3]) return t["filas"].at(std::stoul(p[2])).at(c).is_number() ? t["filas"][std::stoul(p[2])][c].get<double>() : NaN;
  return NaN;
}
static std::string codigo(const std::string& id, const json& d) {
  try {
    Registro::uno().ejecuta(id, d);
  } catch (const Error& e) {
    return e.codigo;
  }
  return "ninguno";
}
static bool avisa(const json& r, const std::string& trozo) {
  for (auto& a : r["avisos"])
    if (a["texto"].get<std::string>().find(trozo) != std::string::npos) return true;
  return false;
}
static json ej(const std::string& id) { return Registro::uno().ejemplo(id); }

// Se comprueban aparte, porque buscan al azar o encadenan otros métodos
static const std::set<std::string> SIN_CASO{"mod.varios_objetivos", "mod.glue", "mod.sensibilidad", "mod.comparar", "met.idf_pluviografo"};
static bool aparte(const std::string& id) { return SIN_CASO.count(id) || (id.size() > 9 && (id.substr(id.size() - 9) == "_calibrar" || id.substr(id.size() - 8) == "_ajustar")); }
TEST_CASE("Los casos de referencia coinciden") {
  std::set<std::string> vistos;
  int n = 0;
  double peor = 0;
  std::string cual;
  for (auto& f : std::filesystem::directory_iterator(CASOS)) {
    json C = json::parse(std::ifstream(f.path()));
    int k = 0;
    for (auto& c : C) {
      std::string id = c["metodo"];
      INFO(f.path().filename().string() << " caso " << k++ << " " << id << " " << c["nota"].get<std::string>());
      vistos.insert(id);
      json r;
      try {
        r = Registro::uno().ejecuta(id, c["datos"]);
      } catch (const std::exception& e) {
        FAIL_CHECK(std::string(e.what()));
        continue;
      }
      auto v = valores(r);
      for (auto& [q, x] : c["espera"].items()) {
        CAPTURE(q);
        if (q.rfind("tabla/", 0) == 0) v[q] = celda(r, q);
        REQUIRE(v.count(q));
        double e = x, a = v[q], err = std::fabs(a - e);
        n++;
        if (c.contains("tol_abs") && c["tol_abs"].contains(q)) {
          CAPTURE(a);
          CAPTURE(e);
          CHECK(err <= c["tol_abs"][q].get<double>());
        } else {
          double rel = std::fabs(e) > 1e-9 ? err / std::fabs(e) : err;
          CAPTURE(a);
          CAPTURE(e);
          CHECK(rel <= c["tol"].get<double>());
          if (rel > peor && c["tol"].get<double>() <= 1e-6) {
            peor = rel;
            cual = id + "." + q;
          }
        }
      }
    }
  }
  MESSAGE(n << " valores comparados en " << vistos.size()
            << " métodos; peor error relativo con tolerancia 1e-6: " << peor << " (" << cual << ")");
  for (auto& m : Registro::uno().todos()) {
    INFO(m.ficha.id);
    CHECK((vistos.count(m.ficha.id) || m.ficha.id == "est.frecuencia" || aparte(m.ficha.id)));
  }
}

TEST_CASE("Todas las fichas están completas y sus ejemplos corren") {
  for (auto& m : Registro::uno().todos()) {
    INFO(m.ficha.id);
    CHECK(!m.ficha.proposito.empty());
    CHECK(!m.ficha.supuestos.empty());
    CHECK(!m.ficha.limites.empty());
    CHECK(!m.ficha.fuentes.empty());
    std::set<std::string> ids;
    for (auto& e : m.ficha.entradas) {
      INFO(e.id);
      CHECK(ids.insert(e.id).second);
      CHECK(!e.nombre.empty());
      if (e.tipo == Tipo::Numero || e.tipo == Tipo::Entero) {
        CHECK(std::isfinite(e.min));
        CHECK(std::isfinite(e.max));
      }
    }
    json r;
    CHECK_NOTHROW(r = Registro::uno().ejecuta(m.ficha.id, ej(m.ficha.id)));
    CHECK(!r["valores"].empty());
    CHECK(r["huella"].get<std::string>().size() == 64);
    for (auto& g : r["graficos"]) {
      bool hay = false;
      for (auto& t : r["tablas"])
        if (t["id"] == g["tabla"]) {
          std::set<std::string> c;
          for (auto& x : t["columnas"]) c.insert(x["id"]);
          hay = c.count(g["x"]);
          for (auto& s : g["series"]) CHECK(c.count(s["columna"]));
        }
      CHECK(hay);
    }
  }
}

TEST_CASE("Validación de los datos") {
  json d = ej("hid.crecida");
  CHECK(codigo("hid.crecida", d) == "ninguno");
  json q = d;
  q.erase("nc");
  CHECK(codigo("hid.crecida", q) == "falta_dato");
  q = d;
  q["nc"] = 75;
  CHECK(codigo("hid.crecida", q) == "falta_origen");
  q["nc"] = {{"v", 75}, {"origen", "inventado"}};
  CHECK(codigo("hid.crecida", q) == "origen");
  q["nc"] = {{"v", 175}, {"origen", "medido"}};
  CHECK(codigo("hid.crecida", q) == "fuera_de_intervalo");
  q = d;
  q["area"] = "mucho";
  CHECK(codigo("hid.crecida", q) == "dato");
  q = d;
  q["sobra"] = 1;
  CHECK(codigo("hid.crecida", q) == "dato_desconocido");
  q = d;
  q["forma"] = "triangular";
  CHECK(codigo("hid.crecida", q) == "dato");
  CHECK(codigo("no.existe", d) == "metodo_desconocido");
  json r = Registro::uno().ejecuta("hid.crecida", d);
  CHECK(avisa(r, "supuesto"));
  CHECK(r["origenes"]["nc"]["origen"] == "supuesto");
}
TEST_CASE("Un año repetido se rechaza y no se cuenta dos veces") {
  json d = ej("est.ajuste");
  d["remuestreos"] = 0;
  d["serie"].push_back({1998, 90});
  for (auto id : {"est.ajuste", "est.tendencia"}) {
    json q = id == std::string("est.ajuste") ? d : json{{"serie", d["serie"]}, {"significancia", 5}};
    CHECK(codigo(id, q) == "anio_repetido");
  }
}
TEST_CASE("Los huecos se avisan y no valen cero") {
  json d{{"serie", {1, 2, nullptr, 3, 4, 5}}};
  json r = Registro::uno().ejecuta("est.descriptiva", d);
  CHECK(valores(r)["media"] == doctest::Approx(3));
  CHECK(valores(r)["n"] == 5);
  CHECK(avisa(r, "1 huecos"));
}
TEST_CASE("PBIAS: un modelo que da menos agua sale positivo") {
  json d{{"series", json::array()}};
  for (int i = 1; i <= 10; i++) d["series"].push_back({i, .8 * i});
  json r = Registro::uno().ejecuta("est.desempeno", d);
  CHECK(valores(r)["pbias"] == doctest::Approx(20));
  CHECK(avisa(r, "da menos agua"));
}
TEST_CASE("La autocorrelación usa solo años seguidos") {
  json d{{"serie", json::array()}, {"significancia", 5}};
  for (int i = 0; i < 20; i++) d["serie"].push_back({1980 + 2 * i, i % 3 + .1 * i});
  json r = Registro::uno().ejecuta("est.tendencia", d);
  CHECK(std::isnan(valores(r)["r1"]));
}
TEST_CASE("La comparación de distribuciones ordena con un solo criterio") {
  for (std::string c : {"ad", "ks", "aic", "bic"}) {
    json d = ej("est.frecuencia");
    d["criterio"] = c;
    json r = Registro::uno().ejecuta("est.frecuencia", d);
    int k = c == "ks" ? 1 : c == "ad" ? 2 : c == "aic" ? 3 : 4;
    double a = -INF;
    for (auto& f : r["tablas"][0]["filas"]) {
      CHECK(f[k].get<double>() >= a);
      a = f[k];
    }
    CHECK(r["tablas"][0]["filas"].size() >= 9);
  }
}
TEST_CASE("El remuestreo se repite con la misma semilla y contiene el valor") {
  json d = ej("est.ajuste");
  d["remuestreos"] = 300;
  Contexto c;
  c.semilla = 7;
  json a = Registro::uno().ejecuta("est.ajuste", d, c), b = Registro::uno().ejecuta("est.ajuste", d, c);
  CHECK(a["tablas"] == b["tablas"]);
  c.semilla = 8;
  CHECK(a["tablas"] != Registro::uno().ejecuta("est.ajuste", d, c)["tablas"]);
  for (auto& f : a["tablas"][0]["filas"]) {
    CHECK(f[2] < f[1]);
    CHECK(f[1] < f[3]);
  }
}
TEST_CASE("La calibración recupera parámetros conocidos y se puede cancelar") {
  json d = ej("mod.gr4j_calibrar");
  json r = Registro::uno().ejecuta("mod.gr4j_calibrar", d);
  auto v = valores(r);
  CHECK(v["kge_c"] > .9);
  CHECK(v["kge_v"] > .85);
  CHECK(v["X1"] == doctest::Approx(320).epsilon(.15));
  CHECK(v["X4"] == doctest::Approx(1.8).epsilon(.1));
  Contexto c;
  c.avance = [](double f) { return f < .2; };
  CHECK_THROWS_AS(Registro::uno().ejecuta("mod.gr4j_calibrar", d, c), Error);
}
TEST_CASE("Las calibraciones mensuales recuperan parámetros conocidos") {
  auto prueba = [](const std::string& simula, const std::string& ajusta, std::map<std::string, double> parametros, double margen) {
    INFO(ajusta);
    json d = ej(simula.c_str());
    for (auto& [k, v] : parametros) d[k]["v"] = v;
    json r = Registro::uno().ejecuta(simula, d), a = ej(ajusta.c_str());
    size_t n = 0;
    for (auto& t : r["tablas"])
      if (t["id"] == "caudal")
        for (auto& f : t["filas"]) {
          // el caudal simulado pasa a ser el medido, en los meses que salen en la tabla
          size_t i = f[0].get<double>() - 1;
          a["meses"][i][2] = f[4], n++;
        }
    REQUIRE(n > 60);
    a["evaluaciones"] = 8000;
    auto v = valores(Registro::uno().ejecuta(ajusta, a));
    CHECK(v["kge_c"] > .999);
    CHECK(v["kge_v"] > .99);
    for (auto& [k, x] : parametros) CHECK(v[k] == doctest::Approx(x).epsilon(margen));
  };
  prueba("mod.gr2m", "mod.gr2m_ajustar", {{"X1", 420}, {"X2", .9}}, .02);
  prueba("mod.temez", "mod.temez_ajustar", {{"Hmax", 90}, {"C", .4}, {"Imax", 120}, {"alfa", .03}}, .05);
}
TEST_CASE("Los cuatro buscadores hallan máximos conocidos") {
  // Rosenbrock en 4 dimensiones (máximo 0 en 1,1,1,1) y Rastrigin en 3, con muchos máximos falsos (máximo 0 en el origen)
  auto rosen = [](const Vec& x) {
    double s = 0;
    for (size_t i = 0; i + 1 < x.size(); i++) s += 100 * std::pow(x[i + 1] - x[i] * x[i], 2) + std::pow(1 - x[i], 2);
    return -s;
  };
  auto rast = [](const Vec& x) {
    double s = 0;
    for (double v : x) s += v * v - 10 * std::cos(2 * PI * v) + 10;
    return -s;
  };
  for (std::string a : {"de", "sce", "ga", "pso"}) {
    INFO(a);
    auto r = busca(a, rosen, Vec(4, -2), Vec(4, 2.5), 60000, {});
    CHECK(r.v > (a == "ga" ? -.5 : -1e-3));
    CHECK(busca(a, rast, Vec(3, -4.7), Vec(3, 5.1), 30000, {}).v > -1e-2);
    CHECK(busca(a, rosen, Vec(4, -2), Vec(4, 2.5), 3000, {}).x == busca(a, rosen, Vec(4, -2), Vec(4, 2.5), 3000, {}).x);  // se repite
    for (size_t i = 1; i < r.avance.size(); i++) CHECK(r.avance[i].second >= r.avance[i - 1].second);
  }
}
TEST_CASE("NSGA-II llega al frente exacto de ZDT1") {
  auto f = [](const Vec& x) {
    double g = 0;
    for (size_t i = 1; i < x.size(); i++) g += x[i];
    g = 1 + 9 * g / (x.size() - 1);
    return Vec{-x[0], -g * (1 - std::sqrt(x[0] / g))};
  };
  auto F = nsga2(f, Vec(10, 0), Vec(10, 1), 60, 250, {});
  CHECK(F.size() > 40);
  double lo = 1, hi = 0;
  int lejos = 0;
  for (auto& s : F) {
    lejos += -s.f[1] - (1 - std::sqrt(-s.f[0])) > .02;
    lo = std::min(lo, -s.f[0]), hi = std::max(hi, -s.f[0]);
  }
  CHECK(lejos <= .05 * F.size());
  CHECK(lo < .02);
  CHECK(hi > .95);
}
TEST_CASE("Morris y Sobol en la función de Ishigami") {
  auto f = [](const Vec& u) {
    Vec x;
    for (double v : u) x.push_back(PI * (2 * v - 1));
    return std::sin(x[0]) + 7 * std::pow(std::sin(x[1]), 2) + .1 * std::pow(x[2], 4) * std::sin(x[0]);
  };
  auto s = sobol(f, 3, 20000, {});  // valores exactos: S1 = 0.3139, 0.4424, 0; ST = 0.5576, 0.4424, 0.2437
  const double S1[] = {.3139, .4424, 0}, ST[] = {.5576, .4424, .2437};
  for (int i = 0; i < 3; i++) {
    CHECK(std::fabs(s.s1[i] - S1[i]) < .03);
    CHECK(std::fabs(s.st[i] - ST[i]) < .03);
  }
  auto l = [](const Vec& u) { return 3 * u[0] - 5 * u[1] + .1 * u[2]; };  // lineal: los efectos son las pendientes
  auto m = morris(l, 3, 10, {});
  CHECK(m.mu_abs[0] == doctest::Approx(3));
  CHECK(m.mu[1] == doctest::Approx(-5));
  CHECK(m.sigma[2] < 1e-9);
}
TEST_CASE("Todos los calibradores ajustan y comprueban") {
  for (auto& mo : modelos()) {
    INFO(mo.id);
    json r = Registro::uno().ejecuta("mod." + mo.id + "_calibrar", ej("mod." + mo.id + "_calibrar"));
    auto v = valores(r);
    CHECK(v["kge_c"] > .8);
    // Simular con los parámetros hallados da el mismo ajuste
    json d = ej("mod." + mo.id);
    for (auto& p : mo.par) d[p.id] = {{"v", v[p.id]}, {"origen", "calculado"}};
    json q = Registro::uno().ejecuta("mod." + mo.id, d);
    CHECK(valores(q)["medio"] == doctest::Approx(v["medio"]).epsilon(1e-9));
  }
}
TEST_CASE("GLUE, dos objetivos, sensibilidad y nieve dentro de un modelo") {
  auto v = valores(Registro::uno().ejecuta("mod.glue", ej("mod.glue")));
  CHECK(v["buenos"] > 50);
  CHECK(v["dentro_v"] > 80);
  v = valores(Registro::uno().ejecuta("mod.varios_objetivos", ej("mod.varios_objetivos")));
  CHECK(v["kge_mejor"] >= v["kge"]);
  CHECK(v["log_mejor"] >= v["nse_log"]);
  json d = ej("mod.sensibilidad");
  d["metodo"] = "sobol", d["muestras"] = 400, d["sobre"] = "medio";
  v = valores(Registro::uno().ejecuta("mod.sensibilidad", d));
  CHECK(v["X4"] < .05);  // el retardo no cambia el caudal medio
  json n = ej("mod.gr4j");
  n["nieve"] = "cemaneige";
  for (auto& k : {"temperatura", "z", "franjas", "grad_t", "grad_p", "ctg", "kf"}) {
    json f = Registro::uno().ficha("mod.gr4j");
    for (auto& e : f["entradas"])
      if (e["id"] == k) n[k] = e.value("exige_origen", false) ? json{{"v", e["ejemplo"]}, {"origen", "supuesto"}} : json(e["ejemplo"]);
  }
  v = valores(Registro::uno().ejecuta("mod.gr4j", n));
  CHECK(v["parte_nieve"] > 0);
}
TEST_CASE("Incertidumbre de un producto, con respuesta exacta") {
  // Q = K·i·A con datos independientes: media = producto de medias; 1 + CV² = Π(1 + CVᵢ²); S₁ = CVᵢ²/CV²
  json p{{"metodo", "sub.darcy"}, {"datos", ej("sub.darcy")}, {"salida", "q"}, {"n", 20000}, {"analisis", "monte_carlo"}};
  json b = p["datos"];
  auto num = [&](const char* k) { return b[k].is_object() ? b[k]["v"].get<double>() : b[k].get<double>(); };
  const double K = num("K"), A = num("area");
  p["variables"] = json::array({{{"id", "K"}, {"dist", "lognormal"}, {"a", K}, {"b", .5 * K}}, {{"id", "area"}, {"dist", "uniforme"}, {"a", .7 * A}, {"b", 1.3 * A}}});
  const double c1 = .25, c2 = .09 / 3, ct = (1 + c1) * (1 + c2) - 1, q = valores(Registro::uno().ejecuta("sub.darcy", b))["q"];
  auto v = valores(incertidumbre(p));
  CHECK(v["media"] == doctest::Approx(q).epsilon(.01));
  CHECK(v["desviacion"] / q == doctest::Approx(std::sqrt(ct)).epsilon(.03));
  p["analisis"] = "sobol";
  json r = incertidumbre(p);
  auto& f = r["tablas"][0]["filas"];
  CHECK(std::fabs(f[0][1].get<double>() - c1 / ct) < .03);
  CHECK(std::fabs(f[1][1].get<double>() - c2 / ct) < .03);
  CHECK(std::fabs(f[1][2].get<double>() - c2 * (1 + c1) / ct) < .03);
  p["variables"][0]["b"] = -1;
  CHECK_THROWS_AS(incertidumbre(p), Error);
}
TEST_CASE("Conservación del agua") {
  json d = ej("hid.crecida");
  json r = Registro::uno().ejecuta("hid.crecida", d);
  double q = 0, pe = 0;
  for (auto& f : r["tablas"][1]["filas"]) {
    q += f[3].get<double>() * 1800;
    pe += f[2].get<double>();
  }
  CHECK(q == doctest::Approx(pe * 375.354 * 1000).epsilon(1e-9));
  for (auto id : {"hid.hu_scs", "hid.hu_clark", "hid.hu_nash", "hid.hu_snyder"}) {
    INFO(id);
    CHECK(valores(Registro::uno().ejecuta(id, ej(id)))["volumen"] == doctest::Approx(1).epsilon(1e-4));
  }
  CHECK(std::fabs(valores(Registro::uno().ejecuta("met.balance_suelo", ej("met.balance_suelo")))["cierre"]) < 1e-9);
}
TEST_CASE("La huella cambia con los datos y no con el origen") {
  json d = ej("hid.hu_scs"), e = d;
  auto h = [](const json& x) { return Registro::uno().ejecuta("hid.hu_scs", x)["huella"]; };
  e["tc"]["origen"] = "medido";
  CHECK(h(d) == h(e));
  e["area"] = 10;
  CHECK(h(d) != h(e));
  CHECK(sha256("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

TEST_CASE("CSV: separador, decimales, fechas y huecos") {
  auto t = lee_tabla(
      "\xEF\xBB\xBF"
      "Fecha;Lluvia (mm);Caudal\r\n01/01/2020;12,5;1.250,75\r\n02/01/2020;;-99\r\n04/01/2020;3,0;S/D\r\n");
  CHECK(t.separador == ';');
  CHECK(t.decimal == ',');
  CHECK(t.cabecera[1] == "Lluvia (mm)");
  CHECK(a_numero(t.filas[0][2], ',') == 1250.75);
  CHECK(std::isnan(a_numero(t.filas[1][2], ',')));
  Serie s = arma_serie(t, 0, 1);
  CHECK(s.inicio == 20200101);
  CHECK(s.v.size() == 4);
  CHECK(s.v[0] == 12.5);
  CHECK(s.huecos == 2);
  CHECK(std::isnan(s.v[2]));
  CHECK(s.v[3] == 3);
  auto u = lee_tabla("date,p\n2020-02-28 07:00,1.5\n2020-02-29,2\n2020-03-01,3\n");
  CHECK(u.separador == ',');
  CHECK(u.decimal == '.');
  CHECK(arma_serie(u, 0, 1).v.size() == 3);
  auto w = lee_tabla("1987\t24,1\n1988\t18,3\n");
  CHECK(w.decimal == ',');
  CHECK(w.cabecera[0] == "Columna 1");
  CHECK(a_numero(w.filas[1][1], ',') == 18.3);
  CHECK_THROWS_AS(arma_serie(lee_tabla("f;v\n2020-01-01;1\n2020-01-01;2\n"), 0, 1), Error);
  CHECK_THROWS_AS(lee_tabla(""), Error);
  CHECK(a_fecha("31/02/2020") == 0);
  CHECK(a_fecha("20200131") == 20200131);
  CHECK(fecha_valida(20000229));
  CHECK(!fecha_valida(19000229));
}
TEST_CASE("Proyecto: guardar, abrir, rellenar y avisar de un resultado desactualizado") {
  auto d = std::filesystem::temp_directory_path() / std::filesystem::path(u8"proyecto ñandú");
  std::filesystem::create_directories(d);
  auto s = (d / "río.yks").u8string();
  std::string ruta(s.begin(), s.end());
  Proyecto p = Proyecto::nuevo("Río Chillón");
  json tc = Registro::uno().ejecuta("hid.tc", Registro::uno().ejemplo("hid.tc"));
  auto a = aportes(tc);
  REQUIRE(a.size() > 5);
  p.pon_comun("tc", a[0].valor, "calculado", a[0].etiqueta);
  p.pon_comun("area", 375.354, "calculado", "Cuenca");
  json in = Registro::uno().ejemplo("hid.crecida");
  json r = p.rellena("hid.crecida");
  for (auto& [k, v] : r.items()) in[k] = v;
  CHECK(in["tc"]["v"].get<double>() == doctest::Approx(a[0].valor.get<double>()).epsilon(1e-5));
  std::string id = p.agrega(in, Registro::uno().ejecuta("hid.crecida", in));
  CHECK(id == "R1");
  CHECK(p.estado(*p.resultado(id)) != "desactualizado");
  CHECK(p.cambiado);
  p.guarda(ruta);
  CHECK(!p.cambiado);
  Proyecto q = Proyecto::abre(ruta);
  CHECK(q.j["nombre"] == "Río Chillón");
  CHECK(q.j["resultados"].size() == 1);
  q.pon_comun("tc", 3.5, "medido", "Aforo");
  CHECK(q.estado(*q.resultado(id)) == "desactualizado");
  q.quita(id);
  CHECK(q.resultado(id) == nullptr);
  std::ofstream(d / "malo.yks") << "{\"formato\": \"otro\"}";
  auto m = (d / "malo.yks").u8string();
  CHECK_THROWS_AS(Proyecto::abre(std::string(m.begin(), m.end())), Error);
  std::filesystem::remove_all(d);
}
TEST_CASE("Los datos comunes apuntan a campos que existen") {
  for (auto& d : datos_comunes())
    for (auto& [m, c] : d.destinos) {
      INFO(m << "." << c);
      json f = Registro::uno().ficha(m);
      bool hay = false;
      for (auto& e : f["entradas"]) hay |= e["id"] == c;
      CHECK(hay);
    }
  for (auto& m : Registro::uno().todos())
    for (auto& a : aportes(Registro::uno().ejecuta(m.ficha.id, Registro::uno().ejemplo(m.ficha.id)))) {
      INFO(m.ficha.id);
      CHECK(!a.valor.is_null());
      CHECK(std::any_of(datos_comunes().begin(), datos_comunes().end(), [&](auto& d) { return d.id == a.dato; }));
    }
}

// Un proyecto como el de una cuenca sin aforos: lluvia, dos temperaturas y una ETP que termina antes
static Proyecto proyecto_de_prueba(bool con_caudal) {
  Proyecto p = Proyecto::nuevo("Prueba");
  Azar g(5);
  const int n = 4383;  // 1990-2001
  Vec P, X, N, E, Q;
  for (int i = 0; i < n; i++) {
    const double m = std::max(0.0, std::cos(2 * PI * (i - 45) / 365.25)), c = std::cos(2 * PI * (i - 30) / 365.25);
    P.push_back(g.u() < .1 + .6 * m ? -(1.5 + 7 * m) * std::log(g.u()) : 0);
    X.push_back(18 + 2 * c + g.n()), N.push_back(5 + 2 * c + g.n());
    if (i < 3000) E.push_back(3.2 + .5 * c);
  }
  p.agrega_serie("Lluvia", "mm", 19900101, P);
  p.j["series"].back()["tipo"] = "lluvia";
  p.agrega_serie("Tmax", "°C", 19900101, X);
  p.j["series"].back()["tipo"] = "tmax";
  p.agrega_serie("Tmin", "°C", 19900101, N);
  p.j["series"].back()["tipo"] = "tmin";
  p.agrega_serie("ETP", "mm", 19900101, E);
  p.j["series"].back()["tipo"] = "etp";
  Vec q = gr4j(P, [&] { Vec e; for (int i = 0; i < n; i++) e.push_back(3.2 + .5 * std::cos(2 * PI * (i - 30) / 365.25)); return e; }(), {300, -.3, 60, 1.7});
  for (double& x : q) x *= 400 / 86.4;
  if (con_caudal) {  // solo los cinco años finales
    p.agrega_serie("Aforo", "m³/s", 19970101, Vec(q.begin() + 2557, q.end()));
    p.j["series"].back()["tipo"] = "caudal";
  } else {
    p.agrega_serie("Caudal generado", "m³/s", 19900101, q);
    p.j["series"].back()["tipo"] = "caudal", p.j["series"].back()["generada"] = true;
  }
  p.pon_comun("area", 400, "calculado", "Cuenca");
  p.pon_comun("lat", -12.2, "calculado", "Cuenca");
  return p;
}
TEST_CASE("Cada columna se reconoce por su título, por el archivo o por sus valores") {
  Azar g(3);
  Vec ll, et;
  for (int i = 0; i < 800; i++) ll.push_back(g.u() < .3 ? -6 * std::log(g.u()) : 0), et.push_back(3 + .5 * g.n());
  for (auto [t, a, q] : std::vector<std::tuple<const char*, const char*, const char*>>{{"Lluvia (mm)", "", "lluvia"}, {"Precipitación media (mm)", "", "lluvia"}, {"PRECIPITACIÓN MÁXIMA", "", "lluvia"}, {"pp", "", "lluvia"}, {"Tmax (°C)", "", "tmax"}, {"Temperatura mínima", "", "tmin"},
                                                                                      {"T. media (°C)", "", "tmed"}, {"Temp", "", "tmed"}, {"ETo (mm)", "", "etp"}, {"Evapotranspiración", "", "etp"}, {"PET", "", "etp"}, {"Caudal (m³/s)", "", "caudal"}, {"Q", "", "caudal"}, {"Qobs_m3s", "", "caudal"},
                                                                                      {"Área 1 (mm)", "PISCO_PET_V11_DIARIA_1981-2016", "etp"}, {"Área 1 (mm)", "PISCOp_lurin", "lluvia"}, {"Columna 2", "caudal_antapucro", "caudal"}}) {
    INFO(t << " / " << a);
    const auto r = reconoce(t, a, ll);
    CHECK(r.tipo == q);
    CHECK(r.seguro);
  }
  CHECK(reconoce("Valor (mm)", "datos", ll).tipo == "lluvia");
  CHECK(reconoce("Valor (mm)", "datos", et).tipo == "etp");
  CHECK(!reconoce("Valor (mm)", "datos", et).seguro);
  CHECK(reconoce("Valor", "objeto completo", ll).tipo == "otra");
  CHECK(!parece_malla(ll));
  Vec malla;
  for (int i = 0; i < 4000; i++) malla.push_back(-.8 * std::log(g.u()));
  CHECK(parece_malla(malla));
}
TEST_CASE("Las series del proyecto llenan los métodos que las usan, y con ellas calculan") {
  for (bool con : {false, true}) {
    Proyecto p = proyecto_de_prueba(con);
    int llenos = 0;
    for (auto& m : Registro::uno().todos()) {
      const std::string id = m.ficha.id;
      const json r = llena_de_series(p, id, 0);
      bool datos = false;
      for (auto& [k, v] : r.items()) datos |= v["v"].is_array();
      if (!datos) continue;
      llenos++;
      INFO(id << (con ? " con caudal" : " sin caudal"));
      json in = ej(id);
      for (auto& [k, v] : r.items()) {
        CHECK(std::any_of(m.ficha.entradas.begin(), m.ficha.entradas.end(), [&](auto& e) { return e.id == k; }));
        if (!v["v"].is_null()) in[k] = v;
      }
      if (in.contains("evaluaciones")) in["evaluaciones"] = 200;
      if (in.contains("muestras")) in["muestras"] = id == "mod.sin_aforo" ? 200 : 100;
      if (id == "mod.glue") in["umbral"] = -.9;
      if (id == "mod.varios_objetivos") in["generaciones"] = 2, in["poblacion"] = 8;
      // Sin caudal medido no se puede calibrar, y los demás datos de estos métodos no salen de una serie
      const bool pide_q = id.find("_calibrar") != std::string::npos || id.find("_ajustar") != std::string::npos || id == "mod.glue" || id == "mod.comparar" || id == "mod.control" || id == "mod.varios_objetivos" || id == "mod.sensibilidad" || id == "mod.semidistribuido";
      static const std::set<std::string> FALTAN{"met.eto_mensual", "hid.reservorio", "hid.oferta_demanda", "hid.balance_cuenca"};
      if ((pide_q && !con) || FALTAN.count(id)) continue;
      const std::string c = codigo(id, in);
      static const std::set<std::string> LARGOS{"est.no_estacionario", "met.pdsi", "est.sinteticas", "est.pronostico", "met.sequia_rio"};  // piden más años de los que tiene esta prueba
      CHECK((c == "ninguno" || (LARGOS.count(id) && c == "pocos_datos")));
    }
    CHECK(llenos >= 45);
  }
}
TEST_CASE("Caudal sin estación: respeta lo que se sabe y dice cuándo no alcanza la lluvia") {
  json d = ej("mod.sin_aforo");
  d["muestras"] = 400;
  auto corre = [&] { return Registro::uno().ejecuta("mod.sin_aforo", d); };
  json a = corre();
  CHECK(a["huella"] == corre()["huella"]);
  auto v = valores(a);
  CHECK(v["medio_lo"] <= v["medio"]);
  CHECK(v["medio"] <= v["medio_hi"]);
  CHECK(v["factor_lluvia"] == 1);
  CHECK(valores(corre())["medio"] == v["medio"]);  // misma semilla, mismo caudal
  for (auto& t : a["tablas"])
    if (t["id"] == "diaria")
      for (auto& f : t["filas"]) CHECK(f[2].get<double>() <= f[4].get<double>() + 1e-12);
  // El caudal dado se respeta
  d["saber"] = "medio", d["q_medio"] = 1.2, d["tolerancia"] = 10;
  v = valores(corre());
  CHECK(std::fabs(v["medio"] / 1.2 - 1) <= .1);
  CHECK(v["medio_lo"] >= 1.08);
  CHECK(v["medio_hi"] <= 1.32);
  // Más agua de la que da la lluvia: la corrige y lo avisa
  d["q_medio"] = 3.5;
  json b = corre();
  CHECK(valores(b)["factor_lluvia"] > 1);
  CHECK(avisa(b, "Hubo que multiplicarla"));
  d["q_medio"] = 400;
  CHECK(codigo("mod.sin_aforo", d) == "no_converge");
  // Con los parámetros de la cuenca de origen vuelve su caudal
  json e = ej("mod.sin_aforo");
  e["saber"] = "vecinas", e["vecinas"] = json::array({{300, -.3, 60, 1.7, 1}}), e["calentamiento"] = 0;
  json g{{"series", json::array()}, {"area", e["area"]}, {"X1", {{"v", 300}, {"origen", "medido"}}}, {"X2", {{"v", -.3}, {"origen", "medido"}}}, {"X3", {{"v", 60}, {"origen", "medido"}}}, {"X4", {{"v", 1.7}, {"origen", "medido"}}}, {"nieve", "no"}, {"calentamiento", 0}};
  for (auto& f : e["series"]) g["series"].push_back({f[0], f[1], nullptr});
  CHECK(valores(Registro::uno().ejecuta("mod.sin_aforo", e))["medio"] == doctest::Approx(valores(Registro::uno().ejecuta("mod.gr4j", g))["medio"]).epsilon(1e-9));
}
TEST_CASE("Estudios de caudal: sin aforos se genera; con aforos al final se calibra y se extiende") {
  Proyecto p = proyecto_de_prueba(false);
  json d = datos_de_modelo(p);
  CHECK(!d.contains("caudal"));  // el generado no se usa como medido
  d["area"] = 400, d["lat"] = -12.2, d["muestras"] = 300;
  json r = estudio_sin_aforo(d);
  CHECK(r["modo"] == "generado");
  bool completa = false;
  for (auto& a : r["avisos"]) completa |= a["texto"].get<std::string>().find("1383 días se completaron") != std::string::npos;
  CHECK(completa);
  // La ETP completada sigue la escala de la medida
  json c = clima_diario(d);
  double m1 = 0, m2 = 0;
  for (int i = 0; i < 2922; i++) m1 += c["e"][i].get<double>() / 2922;
  for (int i = 3000; i < 4383; i++) m2 += c["e"][i].get<double>() / 1383;
  CHECK(std::fabs(m2 / m1 - 1) < .06);
  Proyecto q = proyecto_de_prueba(true);
  json e = datos_de_modelo(q);
  e["area"] = 400, e["lat"] = -12.2, e["modelos"] = {"mod.gr4j_calibrar"}, e["evaluaciones"] = 1500, e["parte"] = 70, e["calentamiento"] = 365;
  json s = estudio_caudales(e);
  CHECK(s["desde"] == 19960102);  // un año antes del primer aforo
  CHECK(s["resumen"]["tablas"][0]["filas"][0][1].get<double>() > .9);
  size_t largo = 0;
  for (auto& t : s["resumen"]["tablas"])
    if (t["id"] == "extendida") largo = t["filas"].size();
  CHECK(largo == 4383);
}
TEST_CASE("Crecidas de diseño: una sola elección de distribución y ninguna lectura supuesta") {
  auto comparacion = [](const json& r) {
    for (auto& t : r["tablas"])
      if (t["id"] == "comparacion") return t["rotulos"][0].get<std::string>();
    return std::string();
  };
  auto nombre = [](const json& r) { return r["entradas"]["distribucion"].get<std::string>(); };
  json op;
  {
    json f = Registro::uno().ficha("est.ajuste");
    for (auto& e : f["entradas"])
      if (e["id"] == "distribucion")
        for (auto& o : e["opciones"]) op[o["nombre"].get<std::string>()] = o["id"];
  }
  std::set<std::string> usadas;
  for (int sem = 1; sem <= 12; sem++) {
    std::mt19937 g(sem);
    std::gamma_distribution<double> ga(2 + sem % 5, 6);
    std::weibull_distribution<double> we(1.2 + .4 * (sem % 4), 30);
    json m = json::array(), q = json::array();
    for (int a = 1980; a < 2012; a++) m.push_back({a, std::round(10 * (20 + ga(g))) / 10}), q.push_back({a, std::round(10 * (15 + we(g))) / 10});
    json d{{"maximos", m}, {"caudales", q}, {"area", 120}, {"tc", 4}, {"nc", {{"v", 80}, {"origen", "tabla"}}}, {"distribucion", "mejor"}};
    // Sin decir cómo se leyó la lluvia no hay caudal
    json s = estudio_crecidas(d);
    for (auto& p : s["pasos"]) CHECK(p["clave"] != "crecida");
    d["lectura"] = "corrida";
    s = estudio_crecidas(d);
    d["lectura"] = "fija";
    json s2 = estudio_crecidas(d);
    for (size_t i = 0; i < s["lluvias"].size(); i++) CHECK(s2["lluvias"][i][1].get<double>() == doctest::Approx(1.13 * s["lluvias"][i][1].get<double>()));
    std::string mejor, usada, medidos;
    for (auto& p : s["pasos"]) {
      if (p["clave"] == "frecuencia") mejor = comparacion(p["resultado"]);
      if (p["clave"] == "ajuste") usada = nombre(p["resultado"]);
      if (p["clave"] == "medidos") medidos = nombre(p["resultado"]);
    }
    CHECK(op[mejor] == usada);
    json c = ej("est.frecuencia");
    c["serie"] = q;
    CHECK(op[comparacion(Registro::uno().ejecuta("est.frecuencia", c))] == medidos);
    usadas.insert(usada), usadas.insert(medidos);
  }
  CHECK(usadas.size() > 3);  // que no salga siempre la misma
}
TEST_CASE("Lutz Scholz: el año promedio escurre justo C por la lluvia") {
  for (double C : {.08, .2, .35, .5, .7}) {
    json d = ej("mod.lutz_scholz");
    d["coeficiente"] = "propio", d["C"] = C;
    json r = Registro::uno().ejecuta("mod.lutz_scholz", d);
    double P = 0;
    for (auto& f : d["anio"]) P += f[0].get<double>();
    CHECK(valores(r)["lamina"] == doctest::Approx(C * P).epsilon(1e-9));
  }
}

TEST_CASE("Corregir un dato deja escrito qué había y por qué") {
  Proyecto p = Proyecto::nuevo("x");
  p.agrega_serie("Lluvia", "mm", 20100101, Vec{0, 5, 480, NaN, 2});
  CHECK_THROWS_AS(corrige_dato(p, 0, 20100103, 48, " ", "JP"), Error);   // sin motivo
  CHECK_THROWS_AS(corrige_dato(p, 0, 20100106, 48, "coma", "JP"), Error);  // fuera de la serie
  CHECK_THROWS_AS(corrige_dato(p, 0, 20100103, -1, "coma", "JP"), Error);  // negativo
  CHECK_THROWS_AS(corrige_dato(p, 0, 20100102, 5, "coma", "JP"), Error);   // igual al que estaba
  CHECK(!p.j["series"][0].contains("correcciones"));
  corrige_dato(p, 0, 20100103, 48, "Coma mal puesta en la planilla", "JP");
  corrige_dato(p, 0, 20100105, nullptr, "Pluviómetro tapado", "JP");
  auto& s = p.j["series"][0];
  CHECK(s["v"][2] == 48);
  CHECK(s["v"][4].is_null());
  REQUIRE(s["correcciones"].size() == 2);
  CHECK(s["correcciones"][0]["antes"] == 480);
  CHECK(s["correcciones"][0]["motivo"] == "Coma mal puesta en la planilla");
  REQUIRE(p.deshace());
  REQUIRE(p.deshace());
  CHECK(p.j["series"][0]["v"][2] == 480);
}
TEST_CASE("Ecuaciones escritas por el usuario") {
  auto f = [](const std::string& t, const Vec& v = {}) {
    Expresion e(t);
    std::vector<std::string> n{"x", "y", "θ"};
    e.ordena(n);
    return e(v.empty() ? Vec{2, 3, .5} : v);
  };
  CHECK(f("1 + 2*3") == 7);
  CHECK(f("-2^2") == -4);
  CHECK(f("2^3^2") == 512);
  CHECK(f("(x + y)·θ") == 2.5);
  CHECK(f("10/4/5") == .5);
  CHECK(f("2^-1") == .5);
  CHECK(f("1.5e2 + 1E-1") == doctest::Approx(150.1));
  CHECK(f("si(x < y, max(x, 7), 0) + min(1, 2)") == 8);
  CHECK(f("x² + y³") == 31);
  CHECK(f("raiz(16) + exp(0) + ln(1) + log10(1000) + abs(-2)") == doctest::Approx(10));
  CHECK(f("cos(pi)") == doctest::Approx(-1));
  CHECK(f("(x >= 2)*10 + (y == 3) + (x != 2)") == 11);
  for (auto t : {"", "1 +", "(1", "1)", "foo(1)", "min(1)", "raiz(1, 2)", "1.2.3", "2 x", "a $ b", "x = 3"}) {
    INFO(t);
    CHECK_THROWS_AS(f(t), Error);
  }
  CHECK_THROWS_AS(f("x + z"), Error);  // z no se conoce
  CHECK_THROWS_AS(Expresion(std::string(5000, '(') + "1" + std::string(5000, ')')), Error);
}
TEST_CASE("Un modelo mal escrito se explica y no se calcula") {
  json d = ej("mod.propio");
  auto con = [&](const std::string& t) {
    d["modelo"] = t;
    return codigo("mod.propio", d);
  };
  CHECK(con("parametro k = 0.1 [0.01, 1]\nestado S = 10\nS = S + P\nQ = k*S\nS = S - Q") == "ninguno");
  CHECK(con("Q = P") == "ecuacion");                                                 // sin parámetros
  CHECK(con("parametro k = 0.1 [0.01, 1]\nX = k*P") == "ecuacion");                  // no da Q
  CHECK(con("parametro k = 5 [0.01, 1]\nQ = k*P") == "ecuacion");                    // fuera del intervalo
  CHECK(con("parametro k = 0.1 [0.01, 1]\nQ = k*Z") == "ecuacion");                  // Z no existe
  CHECK(con("parametro k = 0.1 [0.01, 1]\nk = 2\nQ = k*P") == "ecuacion");           // cambia un parámetro
  CHECK(con("parametro k = 0.1 [0.01, 1]\nP = 2\nQ = k*P") == "ecuacion");           // cambia un dato
  CHECK(con("parametro k = 0.1 [0.01, 1]\nQ = k*P/(P - P)") == "sin_solucion");      // divide por cero
  // Un modelo que pierde agua lo dice
  d["modelo"] = "parametro k = 0.1 [0.01, 1]\nestado S = 10\nET = 0\nS = S + 0.5*P\nQ = k*S\nS = S - Q";
  CHECK(avisa(Registro::uno().ejecuta("mod.propio", d), "pierde"));
  // Calibrar recupera los parámetros con que se hizo la serie
  json e = ej("mod.propio");
  e["hacer"] = "calibrar", e["objetivo"] = "nse", e["algoritmo"] = "sce", e["parte"] = 70, e["evaluaciones"] = 4000;
  auto v = valores(Registro::uno().ejecuta("mod.propio", e));
  CHECK(v["nse_v"] > .9);
  CHECK(v["Smax"] == doctest::Approx(250).epsilon(.1));
  CHECK(v["k"] == doctest::Approx(.03).epsilon(.25));
}
TEST_CASE("Comparar modelos: gana el que hizo la serie, y los años secos son los secos") {
  json r = Registro::uno().ejecuta("mod.comparar", ej("mod.comparar"));
  auto v = valores(r);
  CHECK(v["kge"] > .95);
  CHECK(v["lluvia_secos"] < .7 * v["lluvia_humedos"]);
  CHECK(celda(r, "tabla/modelos/0/hs") > .9);  // GR4J, calibrado en húmedos y probado en secos
  for (int i = 1; i < 4; i++) CHECK(celda(r, "tabla/modelos/0/k") >= celda(r, "tabla/modelos/" + std::to_string(i) + "/k") - .02);
}
TEST_CASE("IDF del pluviógrafo: halla θ y η cuando se conocen") {
  // La misma muestra en todas las duraciones, dividida por (d + 0.2)^0.8: el estadístico mínimo es cero
  json t = json::array();
  const double x[] = {31, 44, 27, 52, 39, 35, 61, 29, 47, 41, 33, 56, 38, 45, 30, 49};
  for (double d : {5., 10., 30., 60., 120., 360., 1440.})
    for (int a = 0; a < 16; a++) t.push_back({1990 + a, d, x[a] / std::pow(d / 60 + .2, .8)});
  json r = Registro::uno().ejecuta("met.idf_pluviografo", {{"dato", "intensidad"}, {"maximas", t}, {"periodos", {2, 10, 100}}});
  auto v = valores(r);
  CHECK(v["kw"] < .45);  // con muestras iguales, cualquier desvío mínimo ordena los grupos y da 0.42
  CHECK(v["theta"] == doctest::Approx(.2).epsilon(.05));
  CHECK(v["eta"] == doctest::Approx(.8).epsilon(.01));
  // Y la intensidad de la tabla es la de Gumbel dividida por (d + θ)^η
  CHECK(celda(r, "tabla/idf/3/T10") == doctest::Approx((v["u"] - v["alfa"] * std::log(-std::log(.9))) / std::pow(1 + v["theta"], v["eta"])).epsilon(1e-9));
}
TEST_CASE("La ecuación del pronóstico lleva los signos de sus coeficientes") {
  json r = Registro::uno().ejecuta("est.pronostico", ej("est.pronostico"));
  std::string e;
  for (auto& p : r["pasos"])
    if (p["formula"].get<std::string>().rfind("z(t+1)", 0) == 0) e = p["formula"];
  REQUIRE(!e.empty());
  for (int j = 0; j < 3; j++) {
    const double b = celda(r, "tabla/coeficientes/" + std::to_string(j) + "/b");
    const std::string q = std::string(b < 0 ? " − " : j ? " + " : " ") + cifra(std::fabs(b), 4) + "·z(t" + (j ? "−" + std::to_string(j) : "") + ")";
    INFO(e << " | " << q);
    CHECK(e.find(q) != std::string::npos);
  }
}
// ---------- El río Lurín, con el caudal medido en Antapucro (CAMELS-PE)
static std::string carpeta() {
  const char* e = std::getenv("YAKUSHEDS_DATOS");
  return std::string(e ? e : DATOS) + "/";
}
static std::map<std::string, json> lurin() {
  std::map<std::string, json> S;
  std::ifstream f(carpeta() + "lurin-series.csv");
  REQUIRE_MESSAGE(f.good(), "falta lurin-series.csv");
  std::stringstream t;
  t << f.rdbuf();
  const TablaTexto T = lee_tabla(t.str());
  for (size_t i = 1; i < T.cabecera.size(); i++) {
    const Serie s = arma_serie(T, 0, (int)i);
    json v = json::array();
    for (double x : s.v) v.push_back(std::isnan(x) ? json(nullptr) : json(x));
    S[reconoce(T.cabecera[i], "", s.v).tipo] = v, S["inicio"] = s.inicio;
  }
  return S;
}
TEST_CASE("Lurín: se calibra con un periodo y se comprueba con lo de antes y lo de después") {
  auto S = lurin();
  json d{{"inicio", S["inicio"]}, {"lluvia", S["lluvia"]}, {"etp", S["etp"]}, {"caudal", S["caudal"]}, {"area", 951.53}, {"modelos", {"mod.hbv_calibrar"}}, {"evaluaciones", 4000}, {"calentamiento", 365}, {"periodo", {20180901, 20220831}}};
  const json r = estudio_caudales(d);
  const json& x = r["pasos"][0]["resultado"];
  auto v = valores(x);
  CHECK(v["kge_c"] > .8);
  CHECK(v["kge_v"] > .6);  // 2120 días que no usó
  CHECK(std::fabs(v["pbias_v"]) < 15);
  CHECK(v["kge_antes"] > .4);
  CHECK(v["kge_despues"] > .4);
  CHECK(r["resumen"]["graficos"][0]["marcas"].size() == 2);
  // El periodo manda: la bondad de la calibración es la de esos días y de ninguno más
  json s = Registro::uno().ejecuta("mod.hbv_calibrar", x["entradas"]);
  Vec o, q;
  for (auto& f : s["tablas"])
    if (f["id"] == "caudal")
      for (size_t i = (size_t)v["primero_cal"] - 1; i < (size_t)v["ultimo_cal"]; i++)
        if (f["filas"][i][2].is_number()) o.push_back(f["filas"][i][2]), q.push_back(f["filas"][i][3]);
  CHECK(v["pbias_c"] == doctest::Approx(100 * (media(o) - media(q)) / media(o)).epsilon(1e-6));
  d["periodo"] = {20220831, 20180901};
  CHECK_THROWS_AS(estudio_caudales(d), Error);
}
TEST_CASE("Lurín: los máximos medidos dan el número de curva de la tormenta") {
  auto S = lurin();
  json e = ej("met.maximos");
  e["inicio"] = S["inicio"], e["serie"] = S["caudal"], e["epoca"] = "humeda", e["minimo"] = 60;
  json r = Registro::uno().ejecuta("met.maximos", e), q = json::array();
  for (auto& f : r["tablas"][0]["filas"]) q.push_back({f[0], f[1]});
  CHECK(q.size() == 10);           // con huecos en estiaje el año sirve
  CHECK(q[0][1] == 74.64);         // 25 de marzo de 2015
  e["epoca"] = "anio", e["minimo"] = 90;
  CHECK(Registro::uno().ejecuta("met.maximos", e)["tablas"][0]["filas"].size() < 8);
  std::ifstream f(carpeta() + "lurin-maximos.csv");
  std::string l;
  json m = json::array();
  std::getline(f, l);
  while (std::getline(f, l))
    if (const size_t k = l.find(','); k != std::string::npos) m.push_back({std::stod(l.substr(0, k)), std::stod(l.substr(k + 1))});
  json d{{"maximos", m}, {"caudales", q}, {"caudales_de", "dia"}, {"area", 951.53}, {"tc", 14.78}, {"nc", {{"v", 70}, {"origen", "supuesto"}}}, {"lectura", "fija"}};
  json s = estudio_crecidas(d);
  REQUIRE(s.contains("nc_calibrado"));
  const double nc = s["nc_calibrado"]["v"];
  CHECK(nc > 80);
  CHECK(nc < 88);
  d["nc"] = {{"v", nc}, {"origen", "calculado"}};
  s = estudio_crecidas(d);
  CHECK(s["nc_calibrado"]["v"] == nc);  // no depende del que se usó
  json sin = d;
  sin.erase("nc");  // si no se da, se halla solo y el estudio es el mismo
  sin = estudio_crecidas(sin);
  CHECK(sin["resumen"] == s["resumen"]);
  for (auto& a : sin["avisos"]) CHECK(a.contains("nivel"));
  for (auto& w : s["resumen"]["tablas"][0]["filas"])
    if (w[0] == 10) CHECK(w[1].get<double>() == doctest::Approx(w.back().get<double>()).epsilon(.01));
}
TEST_CASE("CAMELS-PE: el caudal en mm por día no pasa por m³/s, y lo simulado no entra") {
  auto r = reconoce("flow_obs", "", {});
  CHECK(r.tipo == "caudal");
  CHECK(r.lamina);
  for (auto* t : {"flow_sim", "flow_obs_raw", "flow_obs_flag", "flow_obs_qc_test"}) CHECK(reconoce(t, "", {}).salta);
  CHECK(reconoce("prec_pisco", "", {}).tipo == "lluvia");
  CHECK(reconoce("pet_hs", "", {}).tipo == "etp");
  CHECK(reconoce("tmean", "", {}).tipo == "tmed");
  CHECK(reconoce("Caudal (mm/día)", "", {}).lamina);
  CHECK(!reconoce("Caudal (m³/s)", "", {}).lamina);
}
