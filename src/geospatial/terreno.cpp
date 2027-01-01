#include "productos.h"
#include "../core/hilos.h"
#include "../core/registro.h"
#include <cpl_conv.h>
#include <gdal_priv.h>
#include <gdalwarper.h>
#include <ogrsf_frmts.h>
#include <queue>
namespace ys {
static const int DX[8] = {1, 1, 0, -1, -1, -1, 0, 1}, DY[8] = {0, 1, 1, 1, 0, -1, -1, -1};
static const double PASO[8] = {1, 1.4142135623730951, 1, 1.4142135623730951,
                               1, 1.4142135623730951, 1, 1.4142135623730951};
static void inicia() {
  static bool ok = [] {
    GDALAllRegister();
    CPLSetConfigOption("GDAL_PAM_ENABLED", "NO");
    CPLSetErrorHandler(CPLQuietErrorHandler);
    return true;
  }();
  (void)ok;
}
static std::string motivo() {
  std::string s = CPLGetLastErrorMsg();
  return s.empty() ? "" : " Detalle: " + s;
}
std::string version_gdal() { return GDALVersionInfo("RELEASE_NAME"); }
void datos_gdal(const std::string& c) {
  const char* p[] = {c.c_str(), nullptr};
  OSRSetPROJSearchPaths(p);
  CPLSetConfigOption("GDAL_DATA", c.c_str());
}

// Pasa el avance de GDAL a la ventana y le devuelve la orden de parar.
static int CPL_STDCALL avance_gdal(double f, const char*, void* p) {
  try {
    static_cast<const Contexto*>(p)->informa(.9 * f);
    return TRUE;
  } catch (...) {
    return FALSE;
  }
}
Malla lee_terreno(const std::string& ruta, double celda, const Contexto& ctx, int epsg) {
  inicia();
  CPLErrorReset();
  GDALDataset* a = GDALDataset::Open(ruta.c_str(), GDAL_OF_RASTER | GDAL_OF_READONLY);
  if (!a) throw Error("archivo", "No se pudo abrir el terreno." + motivo());
  std::unique_ptr<GDALDataset, void (*)(GDALDataset*)> d(a, [](GDALDataset* q) { GDALClose(q); });
  const OGRSpatialReference* s = d->GetSpatialRef();
  if (!s)
    throw Error("sin_referencia", "El terreno no dice en qué sistema de coordenadas está. Asígnelo antes de usarlo.");
  double g[6];
  if (d->GetGeoTransform(g) != CE_None) throw Error("sin_referencia", "El terreno no tiene posición en el mapa.");
  Malla m;
  m.origen = ruta;
  char* w = nullptr;
  OGRSpatialReference u;
  bool igual = !s->IsGeographic() && std::fabs(g[1] + g[5]) < 1e-6 * g[1] && g[2] == 0 && g[4] == 0 && celda <= 0;
  if (epsg > 0) {
    if (u.importFromEPSG(epsg) != OGRERR_NONE) throw Error("reproyeccion", "No existe el sistema EPSG:" + std::to_string(epsg) + ".");
    if (!u.IsProjected() || std::fabs(u.GetLinearUnits() - 1) > 1e-9)
      throw Error("unidades", "EPSG:" + std::to_string(epsg) + " no está en metros. Elija un sistema UTM u otro proyectado.");
    igual = igual && s->IsSame(&u);
    m.reproyectada = !igual;
  } else if (igual) {
    double f = s->GetLinearUnits();
    if (std::fabs(f - 1) > 1e-9) throw Error("unidades", "El terreno no está en metros. Páselo a UTM antes de usarlo.");
    u = *s;
  } else if (s->IsGeographic()) {
    double cx = g[0] + g[1] * d->GetRasterXSize() / 2, cy = g[3] + g[5] * d->GetRasterYSize() / 2;
    int z = (int)std::floor((cx + 180) / 6) + 1;
    u.SetWellKnownGeogCS("WGS84");
    u.SetUTM(z, cy >= 0);
    u.importFromEPSG((cy >= 0 ? 32600 : 32700) + z);
    m.reproyectada = true;
  } else {
    u = *s;
    m.reproyectada = true;
  }
  u.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
  u.exportToWkt(&w);
  m.wkt = w;
  CPLFree(w);
  m.crs = u.GetName();
  if (const char* c = u.GetAuthorityCode(nullptr)) m.epsg = std::atoi(c);
  std::unique_ptr<GDALDataset, void (*)(GDALDataset*)> v(nullptr, [](GDALDataset* q) {
    if (q) GDALClose(q);
  });
  GDALDataset* f = d.get();
  if (!igual) {  // malla nueva, cuadrada, con la celda pedida o la natural redondeada al metro
    char* w0 = nullptr;
    s->exportToWkt(&w0);
    void* t = GDALCreateGenImgProjTransformer(d.get(), w0, nullptr, m.wkt.c_str(), FALSE, 0, 1);
    CPLFree(w0);
    if (!t) throw Error("reproyeccion", "No se pudo pasar el terreno a UTM." + motivo());
    double q[6], ext[4];
    int nx, ny;
    CPLErr e = GDALSuggestedWarpOutput2(d.get(), GDALGenImgProjTransform, t, q, &nx, &ny, ext, 0);
    if (e != CE_None) {
      GDALDestroyGenImgProjTransformer(t);
      throw Error("reproyeccion", "No se pudo pasar el terreno a UTM." + motivo());
    }
    double c = celda > 0 ? celda : std::max(1.0, std::round(q[1]));
    if (q[1] < 1 && celda <= 0) c = q[1];
    q[0] = std::ceil(ext[0] / c) * c;
    q[3] = std::floor(ext[3] / c) * c;
    nx = (int)std::floor((ext[2] - q[0]) / c);
    ny = (int)std::floor((q[3] - ext[1]) / c);
    q[1] = c;
    q[5] = -c;
    q[2] = q[4] = 0;
    GDALDestroyGenImgProjTransformer(t);
    auto* mem = GetGDALDriverManager()->GetDriverByName("MEM");
    v.reset(mem->Create("", nx, ny, 1, GDT_Float32, nullptr));
    if (!v) throw Error("memoria", "No hay memoria para el terreno.");
    v->SetGeoTransform(q);
    v->SetProjection(m.wkt.c_str());
    v->GetRasterBand(1)->SetNoDataValue(-32768);
    v->GetRasterBand(1)->Fill(-32768);
    int hay;
    double nd = d->GetRasterBand(1)->GetNoDataValue(&hay);
    GDALWarpOptions* o = GDALCreateWarpOptions();
    o->hSrcDS = d.get();
    o->hDstDS = v.get();
    o->eResampleAlg = GRA_Bilinear;
    o->dfWarpMemoryLimit = 256e6;
    o->papszWarpOptions = CSLSetNameValue(o->papszWarpOptions, "NUM_THREADS", "ALL_CPUS");
    o->nBandCount = 1;
    o->panSrcBands = (int*)CPLMalloc(sizeof(int));
    o->panDstBands = (int*)CPLMalloc(sizeof(int));
    o->panSrcBands[0] = o->panDstBands[0] = 1;
    o->padfDstNoDataReal = (double*)CPLMalloc(sizeof(double));
    o->padfDstNoDataReal[0] = -32768;
    if (hay) {
      o->padfSrcNoDataReal = (double*)CPLMalloc(sizeof(double));
      o->padfSrcNoDataReal[0] = nd;
    }
    o->pfnProgress = avance_gdal;
    o->pProgressArg = (void*)&ctx;
    void* g0 = GDALCreateGenImgProjTransformer(d.get(), nullptr, v.get(), nullptr, FALSE, 0, 1);
    o->pfnTransformer = GDALApproxTransform;
    o->pTransformerArg = GDALCreateApproxTransformer(GDALGenImgProjTransform, g0, .125);
    CPLErr z;
    {
      GDALWarpOperation w1;
      z = w1.Initialize(o);
      if (z == CE_None) z = w1.ChunkAndWarpMulti(0, 0, nx, ny);
    }
    GDALDestroyApproxTransformer(o->pTransformerArg);
    GDALDestroyGenImgProjTransformer(g0);
    GDALDestroyWarpOptions(o);
    ctx.informa(.9);
    if (z != CE_None) throw Error("reproyeccion", "No se pudo pasar el terreno a UTM." + motivo());
    f = v.get();
    f->GetGeoTransform(g);
  }
  m.nx = f->GetRasterXSize();
  m.ny = f->GetRasterYSize();
  m.x0 = g[0];
  m.y0 = g[3];
  m.celda = g[1];
  m.z.resize((size_t)m.nx * m.ny);
  auto* b = f->GetRasterBand(1);
  int hay;
  double nd = b->GetNoDataValue(&hay);
  if (b->RasterIO(GF_Read, 0, 0, m.nx, m.ny, m.z.data(), m.nx, m.ny, GDT_Float32, 0, 0) != CE_None)
    throw Error("archivo", "No se pudo leer el terreno." + motivo());
  size_t n = 0;
  for (float& q : m.z) {
    if ((hay && q == (float)nd) || !std::isfinite(q) || q < -11000 || q > 9000)
      q = NAN;
    else
      n++;
  }
  if (n < 100) throw Error("archivo", "El terreno no tiene datos.");
  aparta_mar(m);
  double z0 = INF, z1 = -INF;
  for (float q : m.z)
    if (!std::isnan(q)) {
      z0 = std::min<double>(z0, q);
      z1 = std::max<double>(z1, q);
    }
  m.zmin = z0;
  m.zmax = z1;
  if (z0 > z1) throw Error("archivo", "El terreno no tiene tierra: todo está a cero metros.");
  return m;
}
void aparta_mar(Malla& m) {
  // Un llano a cero metros exactos que llega al borde del terreno, o que pasa de 20 km², es mar.
  const double k = m.celda * m.celda / 1e6;
  std::vector<std::uint8_t> v(m.z.size(), 0);
  std::vector<int> g;
  auto siembra = [&](int i, bool borde) {
    if (m.z[i] != 0 || v[i]) return;
    g.assign(1, i);
    v[i] = 1;
    for (size_t p = 0; p < g.size(); p++) {
      int x = g[p] % m.nx, y = g[p] / m.nx;
      for (int d = 0; d < 8; d++) {
        int a = x + DX[d], b = y + DY[d];
        if (a < 0 || b < 0 || a >= m.nx || b >= m.ny) continue;
        int j = m.i(a, b);
        if (!v[j] && m.z[j] == 0) {
          v[j] = 1;
          g.push_back(j);
        }
      }
    }
    if (g.size() * k < (borde ? .5 : 20)) return;
    for (int j : g) m.z[j] = celda_mar();
    m.mar += g.size();
  };
  for (int x = 0; x < m.nx; x++) siembra(m.i(x, 0), true), siembra(m.i(x, m.ny - 1), true);
  for (int y = 0; y < m.ny; y++) siembra(m.i(0, y), true), siembra(m.i(m.nx - 1, y), true);
  for (int i = 0; i < m.nx * m.ny; i++) siembra(i, false);
}

bool pendiente_en(const Malla& m, int i, double& gx, double& gy) {  // Horn (1981): hacia el este y hacia el norte
  int x = i % m.nx, y = i / m.nx;
  if (x < 1 || y < 1 || x >= m.nx - 1 || y >= m.ny - 1) return false;
  const float *a = &m.z[i - m.nx], *b = &m.z[i], *c = &m.z[i + m.nx];
  gx = ((double)a[1] + 2.0 * b[1] + c[1] - a[-1] - 2.0 * b[-1] - c[-1]) / (8 * m.celda);
  gy = ((double)a[-1] + 2.0 * a[0] + a[1] - c[-1] - 2.0 * c[0] - c[1]) / (8 * m.celda);
  return !std::isnan(gx + gy);
}

// Relleno por prioridad con cubetas de altura: cada cubeta guarda un montón pequeño, así que el orden es el mismo que
// con un solo montón, pero no crece con el terreno. `dir` recibe por dónde se inundó cada celda.
static std::vector<float> inunda(const Malla& m, std::vector<std::int8_t>& dir, int* hundidas, const Contexto& ctx,
                                 double f0, double f1) {
  const int n = m.nx * m.ny;
  std::vector<float> R = m.z;
  std::vector<std::uint8_t> v(n, 0);
  struct C {
    float z;
    std::uint32_t k;
    int i;
  };
  auto cmp = [](const C& a, const C& b) { return a.z > b.z || (a.z == b.z && a.k > b.k); };
  float z0 = INFINITY, z1 = -INFINITY;
  for (float q : m.z)
    if (!std::isnan(q)) z0 = std::min(z0, q), z1 = std::max(z1, q);
  const float ancho = std::max(.25f, (z1 - z0) / 30000);
  std::vector<std::vector<C>> B((size_t)((z1 - z0) / ancho) + 2);
  auto cual = [&](float z) { return (size_t)((z - z0) / ancho); };
  std::uint32_t k = 0;
  size_t total = 0;
  for (int y = 0; y < m.ny; y++)
    for (int x = 0; x < m.nx; x++) {
      int i = m.i(x, y);
      if (std::isnan(m.z[i])) {
        v[i] = 1;
        continue;
      }
      total++;
      bool b = x == 0 || y == 0 || x == m.nx - 1 || y == m.ny - 1;
      for (int d = 0; d < 8 && !b; d++) b = std::isnan(m.z[m.i(x + DX[d], y + DY[d])]);
      if (b) {
        v[i] = 1;
        B[cual(m.z[i])].push_back({m.z[i], k++, i});
      }
    }
  size_t hechas = 0;
  for (size_t b = 0; b < B.size(); b++) {
    auto& H = B[b];
    std::make_heap(H.begin(), H.end(), cmp);
    while (!H.empty()) {
      std::pop_heap(H.begin(), H.end(), cmp);
      C c = H.back();
      H.pop_back();
      if (++hechas % 500000 == 0) ctx.informa(f0 + (f1 - f0) * hechas / total);
      int x = c.i % m.nx, y = c.i / m.nx;
      for (int d = 0; d < 8; d++) {
        int a = x + DX[d], e = y + DY[d];
        if (a < 0 || e < 0 || a >= m.nx || e >= m.ny) continue;
        int j = m.i(a, e);
        if (v[j]) continue;
        v[j] = 1;
        if (R[j] < R[c.i]) {
          R[j] = R[c.i];
          if (hundidas) ++*hundidas;
        }
        dir[j] = (std::int8_t)((d + 4) % 8);
        size_t q = cual(R[j]);
        if (q <= b) {
          H.push_back({R[j], k++, j});
          std::push_heap(H.begin(), H.end(), cmp);
        } else
          B[q].push_back({R[j], k++, j});
      }
    }
    std::vector<C>().swap(H);
  }
  return R;
}
std::vector<float> rellena_hoyos(const Malla& m, const Contexto& ctx) {
  std::vector<std::int8_t> d(m.z.size(), -1);
  return inunda(m, d, nullptr, ctx, 0, 1);
}

Flujo calcula_flujo(const Malla& m, const Contexto& ctx) {
  const int n = m.nx * m.ny;
  Flujo f;
  f.dir.assign(n, -1);
  std::vector<float> R = inunda(m, f.dir, &f.hundidas, ctx, 0, .75);
  // Dirección de mayor pendiente sobre el terreno relleno. En los llanos queda la del relleno, que siempre lleva a la
  // salida.
  en_paralelo(m.ny, [&](int y0, int y1) {
    for (int y = y0; y < y1; y++)
      for (int x = 0; x < m.nx; x++) {
        int i = m.i(x, y), md = -1;
        if (f.dir[i] < 0) continue;
        double mejor = 0;
        for (int d = 0; d < 8; d++) {
          int a = x + DX[d], b = y + DY[d];
          if (a < 0 || b < 0 || a >= m.nx || b >= m.ny) continue;
          double s = ((double)R[i] - R[m.i(a, b)]) / PASO[d];  // NaN no pasa la comparación
          if (s > mejor + 1e-12) {
            mejor = s;
            md = d;
          }
        }
        if (md >= 0) f.dir[i] = (std::int8_t)md;
      }
  });
  std::vector<float>().swap(R);
  ctx.informa(.85);
  // Cuántas vecinas entran en cada celda. Después se baja desde las que no reciben a nadie.
  std::vector<std::uint8_t> e(n, 0);
  en_paralelo(m.ny, [&](int y0, int y1) {
    for (int y = y0; y < y1; y++)
      for (int x = 0; x < m.nx; x++) {
        int c = 0;
        for (int d = 0; d < 8; d++) {
          int a = x + DX[d], b = y + DY[d];
          if (a >= 0 && b >= 0 && a < m.nx && b < m.ny && f.dir[m.i(a, b)] == (d + 4) % 8) c++;
        }
        e[m.i(x, y)] = c ? 0x80 | c : 0;
      }
  });
  ctx.informa(.9);
  f.acum.assign(n, 1);
  for (int i = 0; i < n; i++) {
    if (e[i]) continue;
    if (std::isnan(m.z[i])) {
      f.acum[i] = 0;
      continue;
    }
    for (int j = i; f.dir[j] >= 0;) {
      int t = j + DX[f.dir[j]] + DY[f.dir[j]] * m.nx;
      f.acum[t] += f.acum[j];
      if (--e[t] != 0x80) break;
      j = t;
    }
  }
  ctx.informa(1);
  return f;
}

std::vector<Salida> propone_salidas(const Malla& m, const Flujo& f, double px, double py, double radio) {
  int c = m.celda_en(px, py);
  if (c < 0 || std::isnan(m.z[c])) throw Error("fuera_de_intervalo", "El punto está fuera del terreno.");
  std::vector<Salida> r;
  const double k = m.celda * m.celda / 1e6;
  auto pon = [&](int i) {
    for (auto& s : r)
      if (s.celda == i || std::fabs(s.area_km2 / (f.acum[i] * k) - 1) < .02) return;
    r.push_back({i, f.acum[i] * k, std::hypot(m.x(i) - px, m.y(i) - py)});
  };
  int R = radio <= 0 ? 0 : std::max(1, (int)std::ceil(radio / m.celda));  // radio 0: justo esa celda
  for (int q : {R, (R + 2) / 3, 0}) {
    int mj = c;
    for (int y = std::max(0, c / m.nx - q); y <= std::min(m.ny - 1, c / m.nx + q); y++)
      for (int x = std::max(0, c % m.nx - q); x <= std::min(m.nx - 1, c % m.nx + q); x++) {
        int i = m.i(x, y);
        if (std::hypot(x - c % m.nx, y - c / m.nx) <= q + .5 && f.acum[i] > f.acum[mj]) mj = i;
      }
    pon(mj);
  }
  std::sort(r.begin(), r.end(), [](auto& a, auto& b) { return a.area_km2 > b.area_km2; });
  return r;
}

// Contorno de una máscara: recorre las aristas dejando el interior a la izquierda. En cada vértice se guardan las
// aristas que salen: 1 este, 2 norte, 4 oeste, 8 sur.
static std::vector<std::vector<std::pair<double, double>>> contornos(const Malla& m,
                                                                     const std::vector<std::uint8_t>& D) {
  static const int AX[4] = {1, 0, -1, 0}, AY[4] = {0, -1, 0, 1};
  auto en = [&](int c, int f) { return c >= 0 && f >= 0 && c < m.nx && f < m.ny && D[m.i(c, f)]; };
  const int W = m.nx + 1;
  std::vector<std::uint8_t> V((size_t)W * (m.ny + 1), 0);
  for (int f = 0; f < m.ny; f++)
    for (int c = 0; c < m.nx; c++)
      if (D[m.i(c, f)]) {
        if (!en(c, f - 1)) V[f * W + c + 1] |= 4;
        if (!en(c - 1, f)) V[f * W + c] |= 8;
        if (!en(c, f + 1)) V[(f + 1) * W + c] |= 1;
        if (!en(c + 1, f)) V[(f + 1) * W + c + 1] |= 2;
      }
  std::vector<std::vector<std::pair<double, double>>> R;
  for (size_t p0 = 0; p0 < V.size(); p0++)
    while (V[p0]) {
      std::vector<std::pair<double, double>> r;
      size_t p = p0;
      int ant = -1;
      do {
        int q = -1;
        for (int d = 0; d < 4; d++)
          if (V[p] >> d & 1 && (q < 0 || (ant >= 0 && AX[ant] * AY[d] - AY[ant] * AX[d] < 0))) q = d;
        if (q < 0) break;
        V[p] &= ~(1 << q);
        ant = q;
        p += AX[q] + AY[q] * W;
        r.push_back({m.x0 + (double)(p % W) * m.celda, m.y0 - (double)(p / W) * m.celda});
      } while (p != p0);
      R.push_back(std::move(r));
    }
  std::sort(R.begin(), R.end(), [](auto& a, auto& b) { return a.size() > b.size(); });
  return R;
}
void cambia_sistema(const std::string& de, const std::string& a, std::vector<std::pair<double, double>>& p) {
  inicia();
  OGRSpatialReference s, t;
  if (s.SetFromUserInput(de.c_str()) != OGRERR_NONE || t.SetFromUserInput(a.c_str()) != OGRERR_NONE) throw Error("reproyeccion", "No se entiende el sistema de coordenadas.");
  s.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
  t.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
  std::unique_ptr<OGRCoordinateTransformation> q(OGRCreateCoordinateTransformation(&s, &t));
  std::vector<double> x, y;
  for (auto& w : p) x.push_back(w.first), y.push_back(w.second);
  if (!q || (!x.empty() && !q->Transform(x.size(), x.data(), y.data()))) throw Error("reproyeccion", "No se pudieron pasar las coordenadas de un sistema a otro.");
  for (size_t i = 0; i < p.size(); i++) p[i] = {x[i], y[i]};
}
void a_terreno(const Malla& m, double& x, double& y) {
  OGRSpatialReference a, b;
  a.importFromEPSG(4326);
  a.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
  b.importFromWkt(m.wkt.c_str());
  b.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
  std::unique_ptr<OGRCoordinateTransformation> t(OGRCreateCoordinateTransformation(&a, &b));
  if (!t || !t->Transform(1, &x, &y)) throw Error("reproyeccion", "No se pudieron pasar las coordenadas al sistema del terreno.");
}
CapaLeida lee_capa(const Malla& m, const std::string& ruta) {
  inicia();
  CapaLeida o;
  std::string ru = ruta;
  if (ru.size() > 4 && EQUAL(ru.c_str() + ru.size() - 4, ".kmz")) {  // el KML que lleva dentro
    char** l = VSIReadDir(("/vsizip/" + ru).c_str());
    for (int i = 0; l && l[i]; i++)
      if (const std::string f = l[i]; f.size() > 4 && EQUAL(f.c_str() + f.size() - 4, ".kml")) {
        ru = "/vsizip/" + ruta + "/" + f;
        break;
      }
    CSLDestroy(l);
  }
  std::unique_ptr<GDALDataset> d(GDALDataset::Open(ru.c_str(), GDAL_OF_VECTOR | GDAL_OF_READONLY));
  if (!d) throw Error("archivo", "No se pudo abrir la capa." + motivo());
  OGRSpatialReference b;
  b.importFromWkt(m.wkt.c_str());
  b.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
  std::int64_t n = 0;
  for (int k = 0; k < d->GetLayerCount(); k++) {
    OGRLayer* l = d->GetLayer(k);
    OGRSpatialReference a;
    if (auto* s = l->GetSpatialRef())
      a = *s;
    else {  // sin sistema declarado: grados si caben en ellos, y si no, el del terreno
      OGREnvelope e;
      if (l->GetExtent(&e) != OGRERR_NONE) continue;
      if (std::fabs(e.MinX) <= 180 && std::fabs(e.MaxX) <= 180 && std::fabs(e.MinY) <= 90 && std::fabs(e.MaxY) <= 90)
        a.importFromEPSG(4326);
      else
        a = b;
    }
    a.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
    std::unique_ptr<OGRCoordinateTransformation> t(OGRCreateCoordinateTransformation(&a, &b));
    if (!t) throw Error("reproyeccion", "No se entiende el sistema de coordenadas de la capa.");
    int cn = -1;
    for (int i = 0; i < l->GetLayerDefn()->GetFieldCount() && cn < 0; i++) {
      std::string q = l->GetLayerDefn()->GetFieldDefn(i)->GetNameRef();
      for (auto& c : q) c = (char)std::tolower((unsigned char)c);
      if (q == "nombre" || q == "name" || q == "nomb" || q == "estacion" || q == "rotulo") cn = i;
    }
    auto linea = [&](const OGRSimpleCurve* c) {
      CapaLeida::Linea v;
      for (int i = 0; i < c->getNumPoints(); i++) v.push_back({c->getX(i), c->getY(i)});
      n += v.size();
      return v;
    };
    std::function<void(OGRGeometry*, const std::string&)> pon = [&](OGRGeometry* g, const std::string& r) {
      if (!g || g->IsEmpty()) return;
      switch (wkbFlatten(g->getGeometryType())) {
        case wkbPoint:
          o.puntos.push_back({g->toPoint()->getX(), g->toPoint()->getY()});
          o.rotulos.push_back(r);
          n++;
          break;
        case wkbLineString: o.lineas.push_back(linea(g->toLineString())); break;
        case wkbPolygon:
          for (auto* a : *g->toPolygon()) o.poligonos.push_back(linea(a));
          break;
        case wkbMultiPoint: case wkbMultiLineString: case wkbMultiPolygon: case wkbGeometryCollection:
          for (auto* a : *g->toGeometryCollection()) pon(a, r);
          break;
        default: break;
      }
    };
    l->ResetReading();
    while (OGRFeature* f = l->GetNextFeature()) {
      std::string r = cn >= 0 ? f->GetFieldAsString(cn) : "";
      if (auto* g = f->GetGeometryRef())
        if (g->transform(t.get()) == OGRERR_NONE) pon(g, r);
      OGRFeature::DestroyFeature(f);
      if (n > 4000000) throw Error("tamano", "La capa tiene demasiados vértices. Recórtela a la zona de trabajo.");
    }
  }
  if (!n) throw Error("vacio", "La capa no tiene puntos, líneas ni polígonos que se puedan dibujar.");
  return o;
}
Proyector::Proyector(const std::string& wkt, int epsg, bool inverso) {
  inicia();
  OGRSpatialReference a, b;
  a.importFromWkt(wkt.c_str());
  b.importFromEPSG(epsg);
  a.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
  b.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
  t_ = inverso ? OGRCreateCoordinateTransformation(&b, &a) : OGRCreateCoordinateTransformation(&a, &b);
  if (!t_) throw Error("reproyeccion", "No se pudieron pasar las coordenadas." + motivo());
}
Proyector::~Proyector() {
  if (t_) OGRCoordinateTransformation::DestroyCT(static_cast<OGRCoordinateTransformation*>(t_));
}
void Proyector::pasa(std::vector<double>& x, std::vector<double>& y) const {
  if (!static_cast<OGRCoordinateTransformation*>(t_)->Transform(x.size(), x.data(), y.data()))
    throw Error("reproyeccion", "Hay puntos que no se pueden pasar a ese sistema.");
}
static double largo(const std::vector<std::pair<double, double>>& r) {
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) {
    auto &a = r[i], &b = r[(i + 1) % r.size()];
    s += std::hypot(a.first - b.first, a.second - b.second);
  }
  return s;
}
static std::vector<std::pair<double, double>> suaviza(const std::vector<std::pair<double, double>>& r, int w) {
  const int n = r.size();
  std::vector<std::pair<double, double>> o(n);
  if (n < 4 * w) return r;
  for (int i = 0; i < n; i++) {
    double x = 0, y = 0;
    for (int j = -w; j <= w; j++) {
      x += r[(i + j + n) % n].first;
      y += r[(i + j + n) % n].second;
    }
    o[i] = {x / (2 * w + 1), y / (2 * w + 1)};
  }
  return o;
}

Relleno::Relleno(std::shared_ptr<const Malla> m, const std::vector<float>& z) : m_(std::move(m)), sube_(z.size(), false) {
  for (size_t i = 0; i < z.size(); i++)
    if (z[i] > m_->z[i]) sube_[i] = true, v_.push_back({(int)i, z[i]});
  v_.shrink_to_fit();
}
float Relleno::operator[](int i) const {
  return sube_[i] ? std::lower_bound(v_.begin(), v_.end(), i, [](auto& a, int k) { return a.first < k; })->second : m_->z[i];
}
std::vector<float> largos(const Cuenca& c) {  // de la salida hacia arriba: cada celda suma un paso a la de abajo
  std::vector<float> L(c.dentro.size(), -1);
  for (int i : c.orden) {
    const int d = c.dir[i];
    L[i] = d < 0 ? 0 : L[i + DX[d] + DY[d] * c.m->nx] + (float)(PASO[d] * c.m->celda);
  }
  return L;
}
Cuenca delimita(const Malla& M, const Flujo& f, int s0, double umbral, const Contexto& ctx, const std::vector<int>& cortes) {
  std::vector<int> K(cortes);
  std::sort(K.begin(), K.end());
  if (s0 < 0 || s0 >= M.nx * M.ny || std::isnan(M.z[s0]))
    throw Error("fuera_de_intervalo", "El punto de salida está fuera del terreno.");
  Cuenca c;
  c.umbral = umbral;
  c.x = M.x(s0);
  c.y = M.y(s0);
  const double k = M.celda * M.celda / 1e6;
  // Sube por las celdas que drenan a la salida. Cada una tiene un solo camino, así que no se repite ninguna.
  std::vector<int> G{s0};
  std::vector<float> L{0};
  G.reserve(f.acum[s0]);
  L.reserve(f.acum[s0]);
  int cx0 = M.nx, cx1 = 0, cy0 = M.ny, cy1 = 0;
  for (size_t p = 0; p < G.size(); p++) {
    int i = G[p], x = i % M.nx, y = i / M.nx;
    cx0 = std::min(cx0, x);
    cx1 = std::max(cx1, x);
    cy0 = std::min(cy0, y);
    cy1 = std::max(cy1, y);
    if (p % 1000000 == 999999) ctx.informa(.2 * p / f.acum[s0]);
    for (int d = 0; d < 8; d++) {
      int a = x + DX[d], b = y + DY[d];
      if (a < 0 || b < 0 || a >= M.nx || b >= M.ny) {
        c.toca_borde = true;
        continue;
      }
      int j = M.i(a, b);
      if (std::isnan(M.z[j])) {
        if (!es_mar(M.z[j])) c.toca_borde = true;
        continue;
      }
      if (f.dir[j] == (d + 4) % 8 && !(K.size() && std::binary_search(K.begin(), K.end(), j))) {
        G.push_back(j);
        L.push_back(L[p] + (float)(PASO[d] * M.celda));
      }
    }
  }
  if (G.size() < 10) throw Error("cuenca_pequena", "La cuenca tiene menos de 10 celdas. Mueva la salida al cauce.");
  // Recorte con margen
  const int g = 8 + std::max(cx1 - cx0, cy1 - cy0) / 12;
  const int ox = std::max(0, cx0 - g), oy = std::max(0, cy0 - g), ex = std::min(M.nx - 1, cx1 + g),
            ey = std::min(M.ny - 1, cy1 + g);
  c.m = std::make_shared<Malla>();
  Malla& m = *c.m;
  m.nx = ex - ox + 1;
  m.ny = ey - oy + 1;
  m.x0 = M.x0 + ox * M.celda;
  m.y0 = M.y0 - oy * M.celda;
  m.celda = M.celda;
  m.wkt = M.wkt;
  m.crs = M.crs;
  m.epsg = M.epsg;
  m.origen = M.origen;
  m.reproyectada = M.reproyectada;
  const int n = m.nx * m.ny;
  m.z.resize(n);
  for (int y = 0; y < m.ny; y++)
    std::copy_n(M.z.begin() + M.i(ox, oy + y), m.nx, m.z.begin() + (size_t)y * m.nx);
  c.dentro.assign(n, 0);
  c.dir.assign(n, -1);
  c.acum.assign(n, 0);
  std::vector<float> lg(n, -1);
  c.orden.resize(G.size());
  float mx = 0;
  int lejos = 0;
  for (size_t p = 0; p < G.size(); p++) {
    int i = m.i(G[p] % M.nx - ox, G[p] / M.nx - oy);
    c.orden[p] = i;
    c.dentro[i] = 1;
    c.dir[i] = p ? f.dir[G[p]] : -1;
    c.acum[i] = f.acum[G[p]];
    lg[i] = L[p];
    if (!p || L[p] > mx) {
      mx = L[p];
      lejos = i;
    }
  }
  std::vector<int>().swap(G);
  std::vector<float>().swap(L);
  const int s = c.salida = c.orden[0];
  const std::vector<int>& celdas = c.orden;
  auto baja = [&](int i) { return i + DX[c.dir[i]] + DY[c.dir[i]] * m.nx; };
  {
    std::vector<float> R = m.z;
    for (int i : celdas)
      if (i != s) R[i] = std::max(R[i], R[baja(i)]);
    c.relleno = Relleno(c.m, R);
  }
  ctx.informa(.3);
  c.area = celdas.size() * k;
  Vec z;
  z.reserve(celdas.size());
  double sz = 0, sg = 0;
  size_t ng = 0;
  for (int i : celdas) {
    z.push_back(m.z[i]);
    sz += m.z[i];
    c.centroide_x += m.x(i);
    c.centroide_y += m.y(i);
    double gx, gy;
    if (pendiente_en(m, i, gx, gy)) {
      sg += std::hypot(gx, gy);
      ng++;
    }
  }
  c.zmed = sz / celdas.size();
  c.centroide_x /= celdas.size();
  c.centroide_y /= celdas.size();
  c.pendiente = 100 * sg / std::max<size_t>(1, ng);
  std::sort(z.begin(), z.end());
  c.zmin = z.front();
  c.zmax = z.back();
  auto cu = [&](double p) {
    double h = p * (z.size() - 1);
    size_t a = (size_t)h, b = std::min(z.size() - 1, a + 1);
    return z[a] + (h - a) * (z[b] - z[a]);
  };
  m.zmin = c.zmin;
  m.zmax = c.zmax;
  c.zmediana = cu(.5);
  for (int p = 0; p <= 40; p++) c.hipsometrica.push_back({100 - 2.5 * p, cu(p / 40.0)});
  for (int i = lejos; i != s; i = baja(i)) c.cauce.push_back(i);
  c.cauce.push_back(s);
  std::reverse(c.cauce.begin(), c.cauce.end());
  c.cauce_km = mx / 1000;
  c.desnivel = m.z[lejos] - m.z[s];
  {
    double mejor = 1e300;
    int paso = std::max<int>(1, c.cauce.size() / 600);
    for (size_t j = 0; j < c.cauce.size(); j++) {
      int i = c.cauce[j];
      double q = std::hypot(m.x(i) - c.centroide_x, m.y(i) - c.centroide_y);
      if (q < mejor) {
        mejor = q;
        c.lc_km = lg[i] / 1000;
      }
      if (j % paso == 0 || j + 1 == c.cauce.size()) c.perfil.push_back({lg[i], c.relleno[i]});
    }
  }
  ctx.informa(.5);
  c.contorno = contornos(m, c.dentro);
  for (auto& r : c.contorno) c.perimetro_celdas += largo(r) / 1000;
  c.perimetro_suave = largo(suaviza(c.contorno[0], 3)) / 1000;
  traza_red(c, umbral);
  ctx.informa(1);
  return c;
}
void traza_red(Cuenca& c, double umbral) {
  const Malla& m = *c.m;
  const double k = m.celda * m.celda / 1e6;
  const int s = c.salida;
  c.umbral = umbral;
  c.red.clear();
  c.ordenes.clear();
  c.grado = 0;
  // Red: celdas con más área que el umbral, orden de Strahler y tramos entre confluencias
  const std::uint32_t um = (std::uint32_t)std::max(1.0, std::round(umbral / k));
  auto rio = [&](int i) { return c.dentro[i] && c.acum[i] >= um; };
  auto& o = c.strahler;
  o.assign(m.z.size(), 0);
  std::map<int, std::pair<int, double>> R;
  std::vector<int> G;
  for (size_t p = c.orden.size(); p-- > 0;)  // de arriba hacia abajo
    if (rio(c.orden[p])) G.push_back(c.orden[p]);
  auto arriba = [&](int i, std::vector<int>& v) {
    v.clear();
    int x = i % m.nx, y = i / m.nx;
    for (int d = 0; d < 8; d++) {
      int a = x + DX[d], b = y + DY[d];
      if (a < 0 || b < 0 || a >= m.nx || b >= m.ny) continue;
      int j = m.i(a, b);
      if (rio(j) && c.dir[j] == (d + 4) % 8) v.push_back(j);
    }
  };
  std::vector<int> v;
  double tot = 0;
  for (int i : G) {
    arriba(i, v);
    int a = 0, b = 0;
    for (int j : v) {
      if (o[j] > a) {
        a = o[j];
        b = 1;
      } else if (o[j] == a)
        b++;
    }
    o[i] = v.empty() ? 1 : b > 1 ? a + 1 : a;
    c.grado = std::max<int>(c.grado, o[i]);
    if (i != s) {
      double q = PASO[c.dir[i]] * m.celda / 1000;
      tot += q;
      R[o[i]].second += q;
    }
  }
  c.dd = tot / c.area;
  for (int i : G) {
    arriba(i, v);
    bool ini = v.size() != 1;
    if (!ini) continue;
    Tramo t;
    t.orden = o[i];
    int q = i;
    while (true) {
      t.celdas.push_back(q);
      if (q == s) break;
      int d = c.dir[q], j = m.i(q % m.nx + DX[d], q / m.nx + DY[d]);
      arriba(j, v);
      if (v.size() > 1) {
        t.celdas.push_back(j);
        break;
      }
      q = j;
    }
    t.area_km2 = c.acum[t.celdas.size() > 1 ? t.celdas[t.celdas.size() - 2] : i] * k;
    c.red.push_back(t);
  }
  for (int i : G) {
    bool nace = o[i] == 1;
    arriba(i, v);
    if (nace ? v.empty() : std::none_of(v.begin(), v.end(), [&](int j) { return o[j] == o[i]; })) R[o[i]].first++;
  }
  for (auto& [q, w] : R) c.ordenes.push_back({(double)q, (double)w.first, w.second});
}

json cuenca_json(const Cuenca& c) {
  const Malla& m = *c.m;
  Resultado r;
  double lat = NaN, lon = NaN;
  {
    inicia();
    OGRSpatialReference a, b;
    a.importFromWkt(m.wkt.c_str());
    a.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
    b.importFromEPSG(4326);
    b.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
    if (auto* t = OGRCreateCoordinateTransformation(&a, &b)) {
      double x = m.x(c.salida), y = m.y(c.salida);
      if (t->Transform(1, &x, &y)) {
        lon = x;
        lat = y;
      }
      OCTDestroyCoordinateTransformation(t);
    }
  }
  r.da("area", "Área", "km²", c.area);
  r.da("perimetro", "Perímetro suavizado", "km", c.perimetro_suave);
  r.da("perimetro_celdas", "Perímetro por los bordes de celda", "km", c.perimetro_celdas);
  r.da("kc", "Índice de compacidad", "", c.perimetro_suave / (2 * std::sqrt(PI * c.area)));
  r.da("zmin", "Altitud mínima", "m", c.zmin);
  r.da("zmed", "Altitud media", "m", c.zmed);
  r.da("zmediana", "Altitud mediana", "m", c.zmediana);
  r.da("zmax", "Altitud máxima", "m", c.zmax);
  r.da("integral", "Integral hipsométrica", "", (c.zmed - c.zmin) / (c.zmax - c.zmin));
  r.da("pendiente", "Pendiente media de la cuenca", "%", c.pendiente);
  r.da("cauce", "Longitud del cauce principal", "km", c.cauce_km);
  r.da("desnivel", "Desnivel del cauce", "m", c.desnivel);
  r.da("pendiente_cauce", "Pendiente del cauce entre extremos", "%", c.desnivel / c.cauce_km / 10);
  r.da("lc", "Distancia por el cauce hasta frente al centroide", "km", c.lc_km);
  r.da("altura_media", "Altitud media menos altitud de la salida", "m", c.zmed - m.z[c.salida]);
  r.da("orden", "Orden de Strahler", "", c.grado);
  r.da("dd", "Densidad de drenaje", "km/km²", c.dd);
  r.da("x", "Salida, Este", "m", m.x(c.salida));
  r.da("y", "Salida, Norte", "m", m.y(c.salida));
  r.da("lat", "Salida, latitud", "°", lat);
  r.da("lon", "Salida, longitud", "°", lon);
  r.da("celda", "Tamaño de celda", "m", m.celda);
  if (c.toca_borde)
    r.avisa("grave",
            "La cuenca toca el borde del terreno: falta terreno y el área sale menor. Use un terreno más grande.");
  r.avisa("nota", "El perímetro y la densidad de drenaje cambian con el tamaño de celda y con el umbral de la red.");
  auto& H = r.tabla("hipsometrica", "Curva hipsométrica", {{"sobre", "Área por encima", "%"}, {"z", "Altitud", "m"}});
  H.filas = c.hipsometrica;
  auto& P = r.tabla("perfil", "Perfil del cauce principal", {{"s", "Distancia", "m"}, {"z", "Cota", "m"}});
  P.filas = c.perfil;
  auto& O = r.tabla("ordenes", "Cauces por orden", {{"o", "Orden", ""}, {"n", "Cauces", ""}, {"l", "Longitud", "km"}});
  O.filas = c.ordenes;
  r.graficos.push_back({"Curva hipsométrica", "hipsometrica", "sobre", "lineal", {{"z", "linea"}}});
  r.graficos.push_back({"Perfil del cauce principal", "perfil", "s", "lineal", {{"z", "linea"}}});
  r.paso("Relleno y dirección", "Relleno por prioridad (Barnes y otros, 2014) y D8 (O'Callaghan y Mark, 1984)");
  r.paso("Pendiente", "Método de Horn (1981) en cada celda");
  r.paso("Perímetro suavizado", "Media móvil de 7 vértices sobre el borde de las celdas");
  json o{{"metodo", "geo.cuenca"},
         {"nombre", "Cuenca delimitada"},
         {"version_metodo", "1.0"},
         {"version_motor", VERSION},
         {"estado", c.toca_borde ? "no_adoptar" : "calculado"}};
  json q = resultado_json(r);
  for (auto& [k, v] : q.items()) o[k] = v;
  return o;
}

std::vector<float> raster_sobre(const Malla& m, const std::string& ruta, int banda, bool vecino) {
  inicia();
  CPLErrorReset();
  std::unique_ptr<GDALDataset, void (*)(GDALDataset*)> d(
      GDALDataset::Open(ruta.c_str(), GDAL_OF_RASTER | GDAL_OF_READONLY), [](GDALDataset* q) { if (q) GDALClose(q); });
  if (!d) throw Error("archivo", "No se pudo abrir el ráster." + motivo());
  if (!d->GetSpatialRef()) throw Error("sin_referencia", "El ráster no dice en qué sistema de coordenadas está.");
  if (banda < 1 || banda > d->GetRasterCount()) throw Error("dato", "El ráster no tiene esa banda.");
  std::unique_ptr<GDALDataset, void (*)(GDALDataset*)> v(
      GetGDALDriverManager()->GetDriverByName("MEM")->Create("", m.nx, m.ny, 1, GDT_Float32, nullptr),
      [](GDALDataset* q) { if (q) GDALClose(q); });
  double g[6] = {m.x0, m.celda, 0, m.y0, 0, -m.celda};
  v->SetGeoTransform(g);
  v->SetProjection(m.wkt.c_str());
  v->GetRasterBand(1)->SetNoDataValue(-1e30);
  v->GetRasterBand(1)->Fill(-1e30);
  GDALWarpOptions* o = GDALCreateWarpOptions();
  o->nBandCount = 1;
  o->panSrcBands = (int*)CPLMalloc(sizeof(int));
  o->panDstBands = (int*)CPLMalloc(sizeof(int));
  o->panSrcBands[0] = banda;
  o->panDstBands[0] = 1;
  int hay;
  double nd = d->GetRasterBand(banda)->GetNoDataValue(&hay);
  if (hay) {
    o->padfSrcNoDataReal = (double*)CPLMalloc(sizeof(double));
    o->padfSrcNoDataReal[0] = nd;
  }
  o->padfDstNoDataReal = (double*)CPLMalloc(sizeof(double));
  o->padfDstNoDataReal[0] = -1e30;
  CPLErr e = GDALReprojectImage(d.get(), nullptr, v.get(), nullptr, vecino ? GRA_NearestNeighbour : GRA_Bilinear, 0, 0,
                                GDALDummyProgress, nullptr, o);
  GDALDestroyWarpOptions(o);
  std::vector<float> r(m.z.size());
  if (e != CE_None ||
      v->GetRasterBand(1)->RasterIO(GF_Read, 0, 0, m.nx, m.ny, r.data(), m.nx, m.ny, GDT_Float32, 0, 0) != CE_None)
    throw Error("reproyeccion", "No se pudo pasar el ráster al terreno." + motivo());
  int es = 0;
  double f = d->GetRasterBand(banda)->GetScale(&es), of = d->GetRasterBand(banda)->GetOffset();
  for (float& q : r) q = q < -1e29 ? NAN : es ? (float)(q * f + of) : q;
  return r;
}

void exporta_malla(const Malla& m, const std::vector<float>& v, const std::string& ruta) {
  inicia();
  auto* D = GetGDALDriverManager()->GetDriverByName("GTiff");
  char** o = nullptr;
  o = CSLSetNameValue(o, "COMPRESS", "DEFLATE");
  o = CSLSetNameValue(o, "TILED", "YES");
  GDALDataset* d = D->Create(ruta.c_str(), m.nx, m.ny, 1, GDT_Float32, o);
  CSLDestroy(o);
  if (!d) throw Error("archivo", "No se pudo escribir el archivo." + motivo());
  double g[6] = {m.x0, m.celda, 0, m.y0, 0, -m.celda};
  d->SetGeoTransform(g);
  d->SetProjection(m.wkt.c_str());
  auto* b = d->GetRasterBand(1);
  b->SetNoDataValue(NAN);
  CPLErr e = b->RasterIO(GF_Write, 0, 0, m.nx, m.ny, (void*)v.data(), m.nx, m.ny, GDT_Float32, 0, 0);
  GDALClose(d);
  if (e != CE_None) throw Error("archivo", "No se pudo escribir el archivo." + motivo());
}
void exporta_cuenca(const Cuenca& c, const json& at, const std::string& ruta) {
  const Malla& m = *c.m;
  inicia();
  size_t p = ruta.find_last_of('.');
  std::string e = p == std::string::npos ? "" : ruta.substr(p + 1);
  std::transform(e.begin(), e.end(), e.begin(), ::tolower);
  if (e == "kmz") {  // un KML dentro de un zip
    const std::string t = CPLFormFilename("", CPLGenerateTempFilename("yks"), "kml");
    exporta_cuenca(c, at, t);
    VSIUnlink(ruta.c_str());
    const bool ok = CPLCopyFile(("/vsizip/" + ruta + "/doc.kml").c_str(), t.c_str()) == 0;
    VSIUnlink(t.c_str());
    if (!ok) throw Error("archivo", "No se pudo escribir el KMZ." + motivo());
    return;
  }
  static const std::map<std::string, std::string> F{
      {"gpkg", "GPKG"}, {"geojson", "GeoJSON"}, {"shp", "ESRI Shapefile"}, {"kml", "KML"}};
  if (!F.count(e)) throw Error("formato", "Use la extensión .gpkg, .geojson, .shp, .kml o .kmz.");
  auto* D = GetGDALDriverManager()->GetDriverByName(F.at(e).c_str());
  if (!D) throw Error("formato", "Esta instalación no puede escribir ese formato.");
  OGRSpatialReference u, w;
  u.importFromWkt(m.wkt.c_str());
  u.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
  w.importFromEPSG(4326);
  w.SetAxisMappingStrategy(OAMS_TRADITIONAL_GIS_ORDER);
  bool geo = e == "geojson" || e == "kml";
  std::unique_ptr<OGRCoordinateTransformation> t(geo ? OGRCreateCoordinateTransformation(&u, &w) : nullptr);
  VSIUnlink(ruta.c_str());
  auto* poli = [&] {
    auto* g = new OGRPolygon();
    for (auto& r : c.contorno) {
      OGRLinearRing l;
      for (auto& q : r) l.addPoint(q.first, q.second);
      l.closeRings();
      g->addRing(&l);
    }
    return g;
  }();
  std::unique_ptr<OGRPolygon> pg(poli);
  if (t) pg->transform(t.get());
  auto crea = [&](const std::string& r, GDALDataset* d, const char* capa, OGRwkbGeometryType g) {
    auto* l = d->CreateLayer(capa, geo ? &w : &u, g, nullptr);
    if (!l) throw Error("archivo", "No se pudo crear la capa en " + r + "." + motivo());
    return l;
  };
  auto pon_cuenca = [&](OGRLayer* l) {
    std::vector<std::string> n;
    for (auto& v : at["valores"])
      if (v["v"].is_number()) {
        std::string id = v["id"].get<std::string>().substr(0, 10);
        OGRFieldDefn f(id.c_str(), OFTReal);
        if (l->CreateField(&f) == OGRERR_NONE) n.push_back(v["id"]);
      }
    OGRFeature* q = OGRFeature::CreateFeature(l->GetLayerDefn());
    int k = 0;
    for (auto& v : at["valores"])
      if (v["v"].is_number()) q->SetField(k++, v["v"].get<double>());
    q->SetGeometry(pg.get());
    OGRErr er = l->CreateFeature(q);
    OGRFeature::DestroyFeature(q);
    if (er != OGRERR_NONE) throw Error("archivo", "No se pudo escribir la cuenca." + motivo());
  };
  auto pon_red = [&](OGRLayer* l) {
    OGRFieldDefn a("orden", OFTInteger), b("area_km2", OFTReal);
    l->CreateField(&a);
    l->CreateField(&b);
    for (auto& r : c.red) {
      OGRLineString s;
      for (int i : r.celdas) s.addPoint(m.x(i), m.y(i));
      if (t) s.transform(t.get());
      OGRFeature* q = OGRFeature::CreateFeature(l->GetLayerDefn());
      q->SetField(0, r.orden);
      q->SetField(1, r.area_km2);
      q->SetGeometry(&s);
      OGRErr er = l->CreateFeature(q);
      OGRFeature::DestroyFeature(q);
      if (er != OGRERR_NONE) throw Error("archivo", "No se pudo escribir la red." + motivo());
    }
  };
  GDALDataset* d = D->Create(ruta.c_str(), 0, 0, 0, GDT_Unknown, nullptr);
  if (!d) throw Error("archivo", "No se pudo crear el archivo." + motivo());
  try {
    pon_cuenca(crea(ruta, d, "cuenca", wkbPolygon));
    if (e == "gpkg" || e == "kml") pon_red(crea(ruta, d, "red", wkbLineString));
  } catch (...) {
    GDALClose(d);
    throw;
  }
  GDALClose(d);
  if (e == "shp" || e == "geojson") {
    std::string r2 = ruta.substr(0, p) + "_red." + e;
    VSIUnlink(r2.c_str());
    GDALDataset* q = D->Create(r2.c_str(), 0, 0, 0, GDT_Unknown, nullptr);
    if (!q) throw Error("archivo", "No se pudo crear el archivo de la red." + motivo());
    try {
      pon_red(crea(r2, q, "red", wkbLineString));
    } catch (...) {
      GDALClose(q);
      throw;
    }
    GDALClose(q);
  }
}
}  // namespace ys
