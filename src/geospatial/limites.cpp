#include "limites.h"
#include <gdal_priv.h>
#include <ogrsf_frmts.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include "../data/fechas.h"
namespace ys {
static std::string motivo() {
  const char* e = CPLGetLastErrorMsg();
  return e && *e ? std::string(" ") + e : "";
}
static void inicia() {
  static const bool y = (GDALAllRegister(), true);
  (void)y;
}
std::vector<Poligono> limites(const std::string& gpkg, const std::string& capa, const std::array<double, 4>* caja, const std::string& dep) {
  inicia();
  std::unique_ptr<GDALDataset> d(GDALDataset::Open(gpkg.c_str(), GDAL_OF_VECTOR | GDAL_OF_READONLY));
  if (!d) throw Error("archivo", "No se encuentran los límites políticos." + motivo());
  OGRLayer* l = d->GetLayerByName(capa.c_str());
  if (!l) throw Error("archivo", "Faltan los límites de " + capa + ".");
  if (caja) l->SetSpatialFilterRect((*caja)[0], (*caja)[1], (*caja)[2], (*caja)[3]);
  auto texto = [](OGRFeature* f, const char* c) {
    const int i = f->GetFieldIndex(c);
    return i >= 0 ? std::string(f->GetFieldAsString(i)) : std::string();
  };
  std::vector<Poligono> o;
  for (auto& f : *l) {
    Poligono p;
    p.nombre = texto(f.get(), capa == "paises" ? "name" : "nombre");
    p.provincia = texto(f.get(), "provincia");
    p.departamento = capa == "departamentos" ? p.nombre : texto(f.get(), "departamento");
    if (!dep.empty() && p.departamento != dep) continue;
    OGRGeometry* g = f->GetGeometryRef();
    if (!g) continue;
    OGREnvelope e;
    g->getEnvelope(&e);
    p.caja = {e.MinX, e.MinY, e.MaxX, e.MaxY};
    auto anillo = [&](const OGRPolygon* q) {
      for (auto* r : *q) {
        std::vector<std::pair<double, double>> v;
        v.reserve(r->getNumPoints());
        for (int i = 0; i < r->getNumPoints(); i++) v.push_back({r->getX(i), r->getY(i)});
        p.anillos.push_back(std::move(v));
      }
    };
    if (wkbFlatten(g->getGeometryType()) == wkbPolygon)
      anillo(g->toPolygon());
    else if (wkbFlatten(g->getGeometryType()) == wkbMultiPolygon)
      for (auto* q : *g->toMultiPolygon()) anillo(q);
    o.push_back(std::move(p));
  }
  return o;
}
bool contiene(const Poligono& p, double x, double y) {
  if (x < p.caja[0] || x > p.caja[2] || y < p.caja[1] || y > p.caja[3]) return false;
  bool d = false;
  for (auto& r : p.anillos)
    for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
      if ((r[i].second > y) != (r[j].second > y) && x < (r[j].first - r[i].first) * (y - r[i].second) / (r[j].second - r[i].second) + r[i].first) d = !d;
  return d;
}
std::vector<std::vector<std::pair<double, double>>> contorno_lonlat(const Cuenca& c) {
  const Proyector P(c.m->wkt, 4326);
  std::vector<std::vector<std::pair<double, double>>> o;
  for (auto& r : c.contorno) {
    std::vector<double> x, y;
    for (auto& q : r) x.push_back(q.first), y.push_back(q.second);
    P.pasa(x, y);
    o.push_back({});
    for (size_t i = 0; i < x.size(); i++) o.back().push_back({x[i], y[i]});
  }
  return o;
}
json lugar_de(const Cuenca& c, const std::string& gpkg) {
  const Malla& m = *c.m;
  // Basta una muestra de la cuenca: 1500 celdas repartidas dan la porción con un error menor de 2 %
  std::vector<double> x{m.x(c.salida)}, y{m.y(c.salida)};
  const size_t paso = std::max<size_t>(1, c.orden.size() / 1500);
  for (size_t i = 0; i < c.orden.size(); i += paso) x.push_back(m.x(c.orden[i])), y.push_back(m.y(c.orden[i]));
  Proyector(m.wkt, 4326).pasa(x, y);
  std::array<double, 4> b{1e9, 1e9, -1e9, -1e9};
  for (size_t i = 0; i < x.size(); i++) b = {std::min(b[0], x[i]), std::min(b[1], y[i]), std::max(b[2], x[i]), std::max(b[3], y[i])};
  const auto D = limites(gpkg, "distritos", &b);
  if (D.empty()) return json::object();
  std::map<std::string, double> P[3];
  json o = json::object();
  size_t u = 0;
  for (size_t i = 0; i < x.size(); i++) {
    size_t k = D.size();
    if (contiene(D[u], x[i], y[i]))
      k = u;
    else
      for (size_t j = 0; j < D.size(); j++)
        if (contiene(D[j], x[i], y[i])) {
          k = u = j;
          break;
        }
    if (!i) {
      if (k == D.size()) {  // la salida cae en un resquicio entre distritos: vale el primero que tenga parte de la cuenca
        for (size_t q = 1; q < x.size() && k == D.size(); q++)
          for (size_t j = 0; j < D.size(); j++)
            if (contiene(D[j], x[q], y[q])) {
              k = j;
              break;
            }
        if (k == D.size()) return json::object();
      }
      o = {{"departamento", D[k].departamento}, {"provincia", D[k].provincia}, {"distrito", D[k].nombre}};
      continue;
    }
    if (k == D.size()) continue;
    const double w = 100.0 / (x.size() - 1);
    P[0][D[k].departamento] += w, P[1][D[k].provincia] += w, P[2][D[k].nombre] += w;
  }
  o["partes"] = json::array();
  static const char* N[3] = {"departamento", "provincia", "distrito"};
  for (int k = 0; k < 3; k++) {
    std::vector<std::pair<double, std::string>> v;
    for (auto& [n, w] : P[k]) v.push_back({w, n});
    std::sort(v.rbegin(), v.rend());
    for (auto& [w, n] : v)
      if (w >= .1) o["partes"].push_back({{"nivel", N[k]}, {"nombre", n}, {"parte", std::round(w * 10) / 10}});
  }
  return o;
}

// ---------- Rásteres con muchas fechas
using DS = std::unique_ptr<GDALDataset>;
static std::vector<std::pair<std::string, std::string>> partes(GDALDataset* d) {  // {nombre de la variable, dirección}
  std::vector<std::pair<std::string, std::string>> o;
  char** s = d->GetMetadata("SUBDATASETS");
  for (int i = 1;; i++) {
    const char* n = CSLFetchNameValue(s, ("SUBDATASET_" + std::to_string(i) + "_NAME").c_str());
    if (!n) break;
    std::string t = n;
    o.push_back({t.substr(t.find_last_of(':') + 1), t});
  }
  return o;
}
static DS abre(const std::string& ruta, const std::string& var) {
  inicia();
  CPLErrorReset();
  DS d(GDALDataset::Open(ruta.c_str(), GDAL_OF_RASTER | GDAL_OF_READONLY));
  if (!d) throw Error("archivo", "No se pudo abrir el ráster." + motivo());
  if (d->GetRasterCount() && var.empty()) return d;
  auto p = partes(d.get());
  for (auto& [n, t] : p)
    if (n == var || (var.empty() && n.find("bnds") == std::string::npos)) {
      DS q(GDALDataset::Open(t.c_str(), GDAL_OF_RASTER | GDAL_OF_READONLY));
      if (q && q->GetRasterCount()) return q;
    }
  if (d->GetRasterCount()) return d;
  throw Error("archivo", "El archivo no tiene una variable que se pueda leer.");
}
std::vector<std::string> variables_raster(const std::string& ruta) {
  inicia();
  DS d(GDALDataset::Open(ruta.c_str(), GDAL_OF_RASTER | GDAL_OF_READONLY));
  std::vector<std::string> o;
  if (d)
    for (auto& [n, t] : partes(d.get())) o.push_back(n);
  return o;
}
int bandas_raster(const std::string& ruta) {
  try {
    return abre(ruta, "")->GetRasterCount();
  } catch (const Error&) {
    return 0;
  }
}
// «days since 1981-01-01 00:00:00» → día corrido del origen y días por unidad
static bool origen(const std::string& u, double& z0, double& k, bool& meses) {
  meses = false;
  char t[32] = "";
  int a = 0, m = 1, d = 1, h = 0;
  if (std::sscanf(u.c_str(), "%31s since %d-%d-%d%*c%d", t, &a, &m, &d, &h) < 2 || a < 1) return false;
  const std::string q = t;
  if (q.rfind("day", 0) == 0) k = 1;
  else if (q.rfind("hour", 0) == 0) k = 1 / 24.0;
  else if (q.rfind("min", 0) == 0) k = 1 / 1440.0;
  else if (q.rfind("sec", 0) == 0) k = 1 / 86400.0;
  else if (q.rfind("month", 0) == 0) k = 1, meses = true;
  else return false;
  z0 = meses ? a * 12 + m - 1 : dia_corrido(a, std::max(1, m), std::max(1, d)) + h / 24.0;
  return true;
}
SerieRaster serie_raster(const Cuenca& c, const std::string& ruta, const std::string& var, const Contexto& ctx) {
  DS d = abre(ruta, var);
  const Malla& m = *c.m;
  double g[6];
  if (d->GetGeoTransform(g) != CE_None || g[2] != 0 || g[4] != 0) throw Error("sin_referencia", "El ráster no dice dónde está cada celda.");
  OGRSpatialReference a, b;
  a.importFromWkt(m.wkt.c_str());
  if (auto* s = d->GetSpatialRef()) b = *s;
  else if (std::fabs(g[0]) <= 360 && std::fabs(g[3]) <= 90) b.importFromEPSG(4326);
  else throw Error("sin_referencia", "El ráster no dice en qué sistema de coordenadas está.");
  a.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
  b.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
  std::unique_ptr<OGRCoordinateTransformation> t(OGRCreateCoordinateTransformation(&a, &b));
  if (!t) throw Error("reproyeccion", "No se pueden pasar las coordenadas de la cuenca al ráster." + motivo());
  // Cuánto pesa cada celda del ráster: la parte de la cuenca que cae en ella
  const int NX = d->GetRasterXSize(), NY = d->GetRasterYSize();
  const size_t paso = std::max<size_t>(1, c.orden.size() / 400000);
  std::vector<double> x, y;
  for (size_t i = 0; i < c.orden.size(); i += paso) x.push_back(m.x(c.orden[i])), y.push_back(m.y(c.orden[i]));
  t->Transform(x.size(), x.data(), y.data());
  const bool gira = b.IsGeographic() && g[0] >= 0 && g[0] + g[1] * NX > 181;  // longitudes de 0 a 360
  std::map<std::pair<int, int>, double> w;
  double fuera = 0;
  for (size_t i = 0; i < x.size(); i++) {
    if (gira && x[i] < 0) x[i] += 360;
    const int f = (int)std::floor((x[i] - g[0]) / g[1]), e = (int)std::floor((y[i] - g[3]) / g[5]);
    if (f < 0 || e < 0 || f >= NX || e >= NY) fuera++;
    else w[{e, f}] += 1;
  }
  if (w.empty()) throw Error("dato", "El ráster no cubre la cuenca.");
  int x0 = NX, x1 = 0, y0 = NY, y1 = 0;
  for (auto& [k, v] : w) x0 = std::min(x0, k.second), x1 = std::max(x1, k.second), y0 = std::min(y0, k.first), y1 = std::max(y1, k.first);
  const int W = x1 - x0 + 1, H = y1 - y0 + 1, B = d->GetRasterCount();
  SerieRaster o;
  // Fechas: en NetCDF, cada banda dice su tiempo y el archivo dice desde cuándo se cuenta
  std::string un;
  for (const char* k : {"time#units", "T#units", "z#units", "tiempo#units"})
    if (const char* s = d->GetMetadataItem(k)) un = s;
  double z0 = 0, kt = 1;
  bool meses = false;
  const bool hay = origen(un, z0, kt, meses);
  std::vector<float> q((size_t)W * H);
  double cubre = 0;
  for (int i = 1; i <= B; i++) {
    if (i % 64 == 1) ctx.informa((double)i / B);
    GDALRasterBand* r = d->GetRasterBand(i);
    if (r->RasterIO(GF_Read, x0, y0, W, H, q.data(), W, H, GDT_Float32, 0, 0) != CE_None) throw Error("archivo", "No se pudo leer el ráster." + motivo());
    int hn = 0;
    const double nd = r->GetNoDataValue(&hn), es = r->GetScale(), de = r->GetOffset();
    double s = 0, p = 0;
    for (auto& [k, v] : w) {
      const float z = q[(size_t)(k.first - y0) * W + (k.second - x0)];
      if (std::isnan(z) || (hn && (float)nd == z) || std::fabs(z) > 1e20) continue;
      s += v * (z * es + de), p += v;
    }
    o.v.push_back(p > 0 ? s / p : NaN);
    cubre = std::max(cubre, p / (x.size()));
    int f = 0;
    if (hay) {
      const char* e = nullptr;
      for (const char* k : {"NETCDF_DIM_time", "NETCDF_DIM_T", "NETCDF_DIM_z", "NETCDF_DIM_tiempo"})
        if (!e) e = r->GetMetadataItem(k);
      if (e) {
        const double v = CPLAtof(e);
        if (meses) {
          const int n = (int)std::floor(z0 + v);
          f = (n / 12) * 10000 + (n % 12 + 1) * 100 + 1;
        } else {
          const Fecha u = fecha((long)std::floor(z0 + v * kt + 1e-6));
          f = u.a * 10000 + u.m * 100 + u.d;
        }
      }
    }
    if (!f) {  // algunos GeoTIFF llevan la fecha en el nombre de la banda
      std::string s2 = r->GetDescription(), n;
      for (char ch : s2)
        if (std::isdigit((unsigned char)ch)) n += ch;
      if (n.size() >= 8 && fecha_valida(std::stoi(n.substr(0, 8)))) f = std::stoi(n.substr(0, 8));
      else if (n.size() == 6 && fecha_valida(std::stoi(n) * 100 + 1)) f = std::stoi(n) * 100 + 1;
    }
    o.fechas.push_back(f);
  }
  GDALRasterBand* r = d->GetRasterBand(1);
  o.unidad = r->GetUnitType() ? r->GetUnitType() : "";
  if (const char* v = r->GetMetadataItem("NETCDF_VARNAME")) o.variable = v;
  o.cubre = cubre;
  return o;
}
}  // namespace ys
