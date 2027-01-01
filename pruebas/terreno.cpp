// Pruebas del módulo de terreno: figuras con solución conocida y dos cuencas reales de Lima.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>
#include <filesystem>
#include "geospatial/libro.h"
#include "core/registro.h"
#include "data/fechas.h"
#include "geospatial/limites.h"
#include "geospatial/productos.h"
#include "geospatial/terreno.h"
using namespace ys;
static Malla plano(int nx, int ny, double celda, const std::function<double(double, double)>& f) {
  Malla m;
  m.nx = nx;
  m.ny = ny;
  m.celda = celda;
  m.x0 = 300000;
  m.y0 = 8700000;
  m.z.resize(nx * ny);
  for (int i = 0; i < nx * ny; i++) m.z[i] = (float)f((i % nx + .5) * celda, (i / nx + .5) * celda);
  return m;
}

TEST_CASE("Valle en V: área, cauce, pendiente y orden conocidos") {  // dos laderas que caen a un cauce central que baja
                                                                     // hacia el sur
  const int N = 101;
  const double c = 10;
  Malla m = plano(N, N, c, [&](double x, double y) { return 1000 + .2 * std::fabs(x - N * c / 2) - .02 * y; });
  Flujo f = calcula_flujo(m);
  int s = m.i(N / 2, N - 1);
  CHECK(f.acum[s] == (N - 2) * (N - 2) + 1);  // las celdas del borde son salidas: no se sabe qué hay afuera
  Cuenca q = delimita(m, f, s, .001);
  CHECK(q.area == doctest::Approx(((N - 2) * (N - 2) + 1) * c * c / 1e6));
  CHECK(q.pendiente == doctest::Approx(100 * std::hypot(.2, .02)).epsilon(.03));
  CHECK(q.cauce_km > .99);
  CHECK(q.toca_borde);
}
TEST_CASE("Un hoyo se rellena hasta su nivel de rebose y todo el terreno drena") {
  Malla m = plano(60, 60, 30, [](double x, double y) {
    double d = std::hypot(x - 900, y - 900);
    return 500 - .01 * y + (d < 200 ? -30 * (1 - d / 200) : 0);
  });
  Flujo f = calcula_flujo(m);
  CHECK(f.hundidas > 50);
  std::vector<float> R = rellena_hoyos(m);
  int sin = 0;
  for (int i = 0; i < 3600; i++) {
    CHECK(R[i] >= m.z[i]);
    int k = i, n = 0;
    while (f.dir[k] >= 0 && n++ < 4000) {
      static const int DX[8] = {1, 1, 0, -1, -1, -1, 0, 1}, DY[8] = {0, 1, 1, 1, 0, -1, -1, -1};
      k = m.i(k % 60 + DX[(int)f.dir[k]], k / 60 + DY[(int)f.dir[k]]);
    }
    sin += n >= 4000;
  }
  CHECK(sin == 0);
}
TEST_CASE("Contorno: el polígono encierra las mismas celdas") {
  Malla m = plano(80, 80, 25, [](double x, double y) { return 100 + .1 * std::hypot(x - 1000, y - 300) - .03 * y; });
  Flujo f = calcula_flujo(m);
  int s = std::max_element(f.acum.begin(), f.acum.end()) - f.acum.begin();
  Cuenca q = delimita(m, f, s, .01);
  double a = 0;
  for (auto& r : q.contorno)
    for (size_t i = 0; i < r.size(); i++) {
      auto &p = r[i], &w = r[(i + 1) % r.size()];
      a += (p.first - 300000) * (w.second - 8700000) - (w.first - 300000) * (p.second - 8700000);
    }
  CHECK(std::fabs(a) / 2e6 == doctest::Approx(q.area).epsilon(1e-9));
  CHECK(q.perimetro_suave < q.perimetro_celdas);
}

struct Ref {
  const char* archivo;
  double x, y, area, zmed, zmin, zmax, pend, cauce, dd;
};
TEST_CASE("Dos cuencas reales contra la segunda implementación en Python") {  // pruebas/referencia/terreno.py
  for (Ref r :
       {Ref{"obrajillo.tif", 322927, 8733134, 375.4656, 4402.63, 2679.18, 5336.66, 41.8086, 44.9665, .68827},
        Ref{"rio_blanco.tif", 362886, 8702444, 202.1377, 4656.15, 3507.98, 5557.05, 47.8554, 37.7865, .62976}}) {
    INFO(std::string(r.archivo));
    Malla m = lee_terreno(std::string(DATOS) + "/../pruebas/datos/" + r.archivo, 31);
    CHECK(m.epsg == 32718);
    Flujo f = calcula_flujo(m);
    auto s = propone_salidas(m, f, r.x, r.y, 93);
    REQUIRE(!s.empty());
    Cuenca c = delimita(m, f, s[0].celda, 1);
    MESSAGE(std::string(r.archivo) << ": área " << c.area << " km², referencia " << r.area);
    CHECK(c.area == doctest::Approx(r.area).epsilon(.01));
    CHECK(c.zmed == doctest::Approx(r.zmed).epsilon(.002));
    CHECK(c.zmin == doctest::Approx(r.zmin).epsilon(.005));
    CHECK(c.zmax == doctest::Approx(r.zmax).epsilon(.005));  // la malla empieza media celda más allá: cambia la cumbre
    CHECK(c.pendiente == doctest::Approx(r.pend).epsilon(.01));
    CHECK(c.cauce_km == doctest::Approx(r.cauce).epsilon(.02));
    CHECK(c.dd == doctest::Approx(r.dd).epsilon(.03));
    CHECK(c.grado == 4);
    CHECK(!c.toca_borde);
  }
}
TEST_CASE("Embalse en un valle en V: volumen y espejo conocidos") {  // pirámide: V = H³/(3ab), A = H²/(ab)
  const int N = 401;
  const double c = 3, a = .2, b = .02, H = 10;
  Malla m = plano(N, N, c, [&](double x, double y) { return 1000 + a * std::fabs(x - N * c / 2) - b * y; });
  Flujo f = calcula_flujo(m);
  Cuenca q = delimita(m, f, m.i(N / 2, N - 1), .001);
  Producto p = producto(q, "embalse", {{"altura", H}, {"paso", 1}});
  REQUIRE(p.tabla.size() == 11);
  CHECK(p.tabla.back()[3] * 1e6 == doctest::Approx(H * H * H / (3 * a * b)).epsilon(.03));
  CHECK(p.tabla.back()[2] * 1e4 == doctest::Approx(H * H / (a * b)).epsilon(.03));
  CHECK(p.tabla[5][3] * 1e6 == doctest::Approx(125 / (3 * a * b)).epsilon(.06));
  for (size_t i = 1; i < p.tabla.size(); i++) CHECK(p.tabla[i][3] >= p.tabla[i - 1][3]);
  CHECK_THROWS_AS(producto(q, "embalse", {{"altura", 5000}}), Error);
  CHECK_THROWS_AS(producto(q, "embalse"), Error);
}
TEST_CASE("Las subcuencas, una por una, suman la cuenca") {
  Malla m = lee_terreno(std::string(DATOS) + "/../pruebas/datos/obrajillo.tif");
  Flujo f = calcula_flujo(m);
  auto s = propone_salidas(m, f, 322927, 8733134, 400);
  Cuenca c = delimita(m, f, s[0].celda, 1);
  Producto p = producto(c, "subcuencas");
  REQUIRE(p.salidas.size() == p.tabla.size());
  double t = 0;
  for (int i = 0; i < (int)p.salidas.size(); i++) {
    Cuenca q = parte(c, p, i);
    INFO(i);
    CHECK(q.area == doctest::Approx(p.tabla[i][1]).epsilon(1e-9));
    t += q.area;
    CHECK_NOTHROW(morfologia(q));
  }
  CHECK(t == doctest::Approx(c.area).epsilon(1e-9));
}
TEST_CASE("Junto al río se proponen el cauce y la quebrada, no solo una") {
  Malla m = lee_terreno(std::string(DATOS) + "/../pruebas/datos/obrajillo.tif", 31);
  Flujo f = calcula_flujo(m);
  auto s = propone_salidas(m, f, 322927 + 150, 8733134 + 60, 300);
  REQUIRE(s.size() >= 2);
  CHECK(s[0].area_km2 > 100 * s.back().area_km2);
}
TEST_CASE("Exportar y volver a abrir en una carpeta con tildes y espacios") {
  Malla m = lee_terreno(std::string(DATOS) + "/../pruebas/datos/obrajillo.tif", 120);
  Flujo f = calcula_flujo(m);
  auto s = propone_salidas(m, f, 322927, 8733134, 400);
  Cuenca c = delimita(m, f, s[0].celda, 5);
  json j = cuenca_json(c);
  auto d = std::filesystem::temp_directory_path() / std::filesystem::path(u8"año hidrológico ñ");
  std::filesystem::create_directories(d);
  auto u8 = [](const std::filesystem::path& p) {
    auto s = p.u8string();
    return std::string(s.begin(), s.end());
  };
  for (const char* e : {"cuenca.gpkg", "cuenca.geojson", "cuenca.shp", "cuenca.kml", "cuenca.kmz"}) {
    INFO(e);
    CHECK_NOTHROW(exporta_cuenca(c, j, u8(d / e)));
    CHECK(std::filesystem::file_size(d / e) > 100);
    if (std::string(e) != "cuenca.shp") {
      CapaLeida l;
      CHECK_NOTHROW(l = lee_capa(m, u8(d / e)));
      CHECK(l.poligonos.size() == c.contorno.size());
    }
  }
  std::vector<float> R = rellena_hoyos(m);
  CHECK_NOTHROW(exporta_malla(m, R, u8(d / "relleno.tif")));
  Malla q = lee_terreno(u8(d / "relleno.tif"));
  CHECK(q.nx == m.nx);
  CHECK(q.z[q.nx * 20 + 30] == doctest::Approx(R[m.nx * 20 + 30]));
  std::filesystem::remove_all(d);
}
static Cuenca obrajillo(double celda, double umbral) {
  Malla m = lee_terreno(std::string(DATOS) + "/../pruebas/datos/obrajillo.tif", celda);
  Flujo f = calcula_flujo(m);
  return delimita(m, f, propone_salidas(m, f, 322927, 8733134, 3 * celda)[0].celda, umbral);
}
TEST_CASE("Balance anual por celda: Turc a mano, gradientes y un ráster propio") {
  Cuenca c = obrajillo(120, 5);
  double zm = 0;
  for (int i : c.orden) zm += c.m->z[i];
  zm /= c.orden.size();
  // Con T = 10 °C, L = 300 + 250 + 50 = 600; con P = 600, ETR = 600/√1.9
  Producto p = producto(c, "escorrentia_anual", {{"p", 600}, {"t", 10}, {"gt", 0}});
  REQUIRE(p.resumen.size() == 4);
  CHECK(p.resumen[1].v == doctest::Approx(600 / std::sqrt(1.9)).epsilon(1e-5));
  CHECK(p.resumen[2].v == doctest::Approx(600 - 600 / std::sqrt(1.9)).epsilon(1e-5));
  CHECK(p.resumen[3].v == doctest::Approx(p.resumen[2].v / 1000 * c.area * 1e6 / (365.25 * 86400)).epsilon(1e-4));
  // Con gradiente lineal, la media de la lluvia es la de la altitud media
  p = producto(c, "lluvia_anual", {{"p", 400}, {"zp", 3000}, {"gp", 20}});
  CHECK(p.resumen[0].v == doctest::Approx(400 + .2 * (zm - 3000)).epsilon(1e-4));
  double a = 0;
  for (auto& f : p.tabla) a += f[1];
  CHECK(a == doctest::Approx(c.area).epsilon(1e-6));
  // La altitud exportada y vuelta a traer como mapa propio da la misma media
  auto d = (std::filesystem::temp_directory_path() / "ys_propio.tif").string();
  exporta_malla(*c.m, c.m->z, d);
  p = producto(c, "propio", {{"archivo_archivo", d}, {"factor", .001}});
  CHECK(p.resumen[0].v == doctest::Approx(zm / 1000).epsilon(1e-4));
  // Lluvia menos ETR con las dos de un ráster: la ETR es la altitud y la lluvia, 6000 mm
  p = producto(c, "escorrentia_anual", {{"p", 6000}, {"etr_archivo", d}});
  CHECK(p.resumen[2].v == doctest::Approx(6000 - zm).epsilon(1e-4));
  CHECK_THROWS(producto(c, "etr_anual", {{"p", 600}}));
  std::filesystem::remove(d);
}
TEST_CASE("Estaciones: distancia inversa, spline y kriging contra otra implementación") {  // pruebas/referencia/estaciones.py
  Cuenca c = obrajillo(30, 5);
  const Malla& m = *c.m;
  const std::vector<Vec> E{{318000, 8731000, 372}, {326500, 8745200, 548}, {331900, 8736100, 455}, {322300, 8738600, 410}, {336200, 8741500, 602}, {315400, 8742700, 331}};
  const double Q[3][2] = {{323415, 8735525}, {329055, 8742005}, {326055, 8731985}};
  const double SP[3] = {403.961956, 527.659089, 399.934118}, ID[3] = {419.809882, 506.225311, 435.843254};
  int vistos = 0;
  auto compara = [&](const Interpolado& I, const double* R, double tol) {
    for (int q = 0; q < 3; q++) {
      const int k = m.celda_en(Q[q][0], Q[q][1]);
      if (k < 0 || !c.dentro[k]) continue;
      vistos++;
      // El centro de la celda está a menos de media celda del punto
      CHECK(std::hypot(m.x(k) - Q[q][0], m.y(k) - Q[q][1]) < m.celda);
      CHECK(I.mapa.v[k] == doctest::Approx(R[q]).epsilon(tol));
    }
  };
  compara(interpola_estaciones(c, E, "spline"), SP, 2e-3);
  compara(interpola_estaciones(c, E, "idw"), ID, 2e-3);
  CHECK(vistos >= 4);
  // Kriging: con el variograma que ajustó, se resuelve el sistema de pesos punto por punto
  const Interpolado K = interpola_estaciones(c, E, "kriging");
  const double p0 = K.detalle["variograma"]["pepita"], s0 = K.detalle["variograma"]["meseta"].get<double>() - p0, a0 = 1000 * K.detalle["variograma"]["alcance_km"].get<double>();
  auto g = [&](double d) { return d <= 0 ? 0. : d >= a0 ? p0 + s0 : p0 + s0 * (1.5 * d / a0 - .5 * std::pow(d / a0, 3)); };
  for (size_t z = 0; z < c.orden.size(); z += c.orden.size() / 40) {
    const int k = c.orden[z], n = E.size();
    std::vector<Vec> A(n + 1, Vec(n + 2, 1));
    A[n][n] = 0;
    for (int i = 0; i < n; i++) {
      for (int j = 0; j < n; j++) A[i][j] = g(std::hypot(E[i][0] - E[j][0], E[i][1] - E[j][1]));
      A[i][n + 1] = g(std::hypot(E[i][0] - m.x(k), E[i][1] - m.y(k)));
    }
    for (int i = 0; i <= n; i++) {  // Gauss-Jordan con pivote
      int b = i;
      for (int j = i; j <= n; j++)
        if (std::fabs(A[j][i]) > std::fabs(A[b][i])) b = j;
      std::swap(A[i], A[b]);
      for (int j = 0; j <= n; j++)
        if (j != i) {
          const double f = A[j][i] / A[i][i];
          for (int q = i; q <= n + 1; q++) A[j][q] -= f * A[i][q];
        }
    }
    double v = 0, w = 0;
    for (int i = 0; i < n; i++) v += A[i][n + 1] / A[i][i] * E[i][2], w += A[i][n + 1] / A[i][i];
    CHECK(w == doctest::Approx(1).epsilon(1e-9));
    CHECK(K.mapa.v[k] == doctest::Approx(v).epsilon(1e-5));
  }
  // Una lluvia que solo depende de la altitud se recupera exacta
  std::vector<Vec> G;
  for (auto& e : E) {
    const int k = m.celda_en(e[0], e[1]);
    if (k >= 0 && !std::isnan(m.z[k])) G.push_back({e[0], e[1], 100 + .15 * m.z[k]});
  }
  REQUIRE(G.size() >= 3);
  const Interpolado A = interpola_estaciones(c, G, "altitud");
  CHECK(A.detalle["gradiente"]["por_100_m"].get<double>() == doctest::Approx(15).epsilon(1e-5));
  CHECK(A.mapa.v[c.orden[c.orden.size() / 2]] == doctest::Approx(100 + .15 * m.z[c.orden[c.orden.size() / 2]]).epsilon(1e-5));
  // Una lluvia no baja de cero aunque el gradiente lo pida; una temperatura sí
  double z0 = INF;
  for (auto& g : G) z0 = std::min(z0, (double)m.z[m.celda_en(g[0], g[1])]);
  for (auto& g : G) g[2] = 1 + .5 * (m.z[m.celda_en(g[0], g[1])] - z0);
  auto menor_de = [&](const json& q) {
    const Interpolado r = interpola_estaciones(c, G, "altitud", q);
    double a = INF;
    for (int i : c.orden) a = std::min(a, (double)r.mapa.v[i]);
    return a;
  };
  CHECK(menor_de(json::object()) >= 0);
  CHECK(menor_de({{"admite_negativos", true}}) < 0);
}
TEST_CASE("Otro sistema de coordenadas: la misma cuenca, casi la misma área") {
  const std::string r = std::string(DATOS) + "/../pruebas/datos/obrajillo.tif";
  Malla a = lee_terreno(r), b = lee_terreno(r, 0, {}, 24878);
  CHECK(b.epsg == 24878);
  CHECK(b.reproyectada);
  std::vector<std::pair<double, double>> q{{322927, 8733134}};
  cambia_sistema(a.wkt, b.wkt, q);
  CHECK(std::hypot(q[0].first - 322927, q[0].second - 8733134) > 200);  // PSAD56 queda a unos cientos de metros
  CHECK(std::hypot(q[0].first - 322927, q[0].second - 8733134) < 600);
  Flujo fa = calcula_flujo(a), fb = calcula_flujo(b);
  Cuenca ca = delimita(a, fa, propone_salidas(a, fa, 322927, 8733134, 400)[0].celda, 5);
  Cuenca cb = delimita(b, fb, propone_salidas(b, fb, q[0].first, q[0].second, 400)[0].celda, 5);
  CHECK(cb.area == doctest::Approx(ca.area).epsilon(.005));
  CHECK_THROWS(lee_terreno(r, 0, {}, 4326));
  CHECK_THROWS(lee_terreno(r, 0, {}, 999999));
}
TEST_CASE("Orden de Horton: tantos cauces como dice el de Strahler, y la misma longitud") {
  Cuenca c = obrajillo(60, 1);
  json r = morfologia(c);
  std::vector<Vec> H;
  double L = 0, L0 = 0;
  for (auto& t : r["tablas"]) {
    if (t["id"] == "horton")
      for (auto& f : t["filas"]) H.push_back({f[1], f[2]}), L += f[2].get<double>();
    if (t["id"] == "ordenes")
      for (auto& f : t["filas"]) L0 += f[2].get<double>();
    double s = 0;
    if (t["id"] == "topografico" || t["id"] == "distancias" || t["id"] == "partes")
      for (auto& f : t["filas"]) s += f[t["id"] == "topografico" ? 1 : 0].get<double>();
    if (t["id"] == "topografico") CHECK(s == doctest::Approx(100));
    if (t["id"] == "distancias") CHECK(s == doctest::Approx(c.area));
    if (t["id"] == "partes") CHECK(s == doctest::Approx(c.area).epsilon(.001));
  }
  REQUIRE(H.size() == c.ordenes.size());
  // Un cauce de Horton de orden u empieza en cada cauce de Strahler de orden u que no sigue en otro mayor: N(u) − N(u+1)
  for (size_t u = 0; u < H.size(); u++) {
    INFO("orden ", u + 1);
    CHECK(H[u][0] == c.ordenes[u][1] - (u + 1 < H.size() ? c.ordenes[u + 1][1] : 0));
  }
  CHECK(H.back()[1] == doctest::Approx(c.cauce_km).epsilon(.25));
  CHECK(L == doctest::Approx(L0).epsilon(.03));
  CHECK(r["calculos"].size() == 4);
}
TEST_CASE("Dónde queda la cuenca según los límites del INEI") {
  const std::string g = std::string(DATOS) + "/limites/peru.gpkg";
  CHECK(limites(g, "departamentos").size() == 25);
  CHECK(limites(g, "provincias").size() == 196);
  CHECK(limites(g, "provincias", nullptr, "Lima").size() == 10);
  Cuenca c = obrajillo(120, 5);
  json l = lugar_de(c, g);
  CHECK(l["departamento"] == "Lima");
  CHECK(l["provincia"] == "Canta");
  double s = 0;
  for (auto& p : l["partes"])
    if (p["nivel"] == "provincia") s += p["parte"].get<double>();
  CHECK(s == doctest::Approx(100).epsilon(.02));
}
TEST_CASE("Media de la cuenca en cada fecha de un NetCDF") {  // pruebas/datos/lluvia_mini.nc: valor = día + 2·(latitud + 11.5)
  Cuenca c = obrajillo(120, 5);
  SerieRaster s = serie_raster(c, std::string(DATOS) + "/../pruebas/datos/lluvia_mini.nc");
  REQUIRE(s.v.size() == 40);
  CHECK(s.fechas[0] == 19810301);
  CHECK(s.fechas[39] == 19810409);
  CHECK(s.unidad == "mm/day");
  CHECK(std::isnan(s.v[7]));
  double la = 0, n = 0;
  for (auto& r : contorno_lonlat(c))
    for (auto& q : r) la += q.second, n++;
  CHECK(s.v[10] - s.v[0] == doctest::Approx(10).epsilon(1e-5));
  CHECK(s.v[0] == doctest::Approx(2 * (la / n + 11.5)).epsilon(.15));  // la celda del ráster mide 0.1°
  CHECK(s.cubre == doctest::Approx(1));
}
TEST_CASE("El mar se aparta y los ríos terminan en la costa") {
  Malla m = plano(200, 100, 100, [](double x, double) { return x < 5000 ? 0 : (x - 5000) * .01; });
  aparta_mar(m);
  CHECK(m.mar >= 49 * 100);
  CHECK(es_mar(m.z[m.i(3, 50)]));
  CHECK(!std::isnan(m.z[m.i(80, 50)]));
  Flujo f = calcula_flujo(m);
  for (int i = 0; i < m.nx * m.ny; i++)
    if (std::isnan(m.z[i])) CHECK(f.acum[i] == 0);
  Malla p = plano(50, 50, 10, [](double, double) { return 0; });  // un estanque pequeño a cota cero no es mar
  p.z.assign(p.z.size(), 5);
  for (int y = 20; y < 30; y++)
    for (int x = 20; x < 30; x++) p.z[p.i(x, y)] = 0;
  aparta_mar(p);
  CHECK(p.mar == 0);
}
TEST_CASE("Mensajes claros cuando algo falla") {
  auto cod = [](const std::function<void()>& f) {
    try {
      f();
    } catch (const Error& e) {
      return e.codigo;
    }
    return std::string("ninguno");
  };
  CHECK(cod([] { lee_terreno("no_existe.tif"); }) == "archivo");
  Malla m = plano(20, 20, 10, [](double, double y) { return 100 - y; });
  Flujo f = calcula_flujo(m);
  CHECK(cod([&] { propone_salidas(m, f, 0, 0, 50); }) == "fuera_de_intervalo");
  CHECK(cod([&] { delimita(m, f, m.i(5, 0), 1); }) == "cuenca_pequena");
}

TEST_CASE("Libro de Excel: salta el título, entiende las fechas y los huecos") {  // pruebas/datos/serie_mini.xlsx
  const std::string b = std::string(DATOS) + "/../pruebas/datos/";
  TablaTexto t = lee_libro(b + "serie_mini.xlsx");
  REQUIRE(t.cabecera.size() == 4);
  CHECK(t.cabecera[1] == "Precipitación (mm)");
  REQUIRE(t.filas.size() == 6);
  CHECK(a_fecha(t.filas[0][0]) == 20010226);
  CHECK(a_fecha(t.filas[3][0]) == 20010301);
  Serie s = arma_serie(t, 0, 1);
  CHECK(s.huecos == 1);
  CHECK(s.v[3] == 7.25);
  CHECK(a_numero(t.filas[5][2], t.decimal) == 25.5);
  CHECK_THROWS_AS(lee_libro(b + "lluvia_mini.nc"), Error);
}
