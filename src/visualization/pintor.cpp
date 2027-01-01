#include "pintor.h"
#include <QPainter>
#include <QPainterPath>
#include <cmath>
#include "../core/hilos.h"
#include "tema.h"
namespace ys {
Relieve::Relieve(std::shared_ptr<const Malla> malla) : m(malla) {
  int nx = m->nx, ny = m->ny;
  const float* a = m->z.data();
  while (std::max(nx, ny) > 700) {
    Nivel q{(nx + 1) / 2, (ny + 1) / 2, {}};
    q.z.resize((size_t)q.nx * q.ny);
    en_paralelo(q.ny, [&](int y0, int y1) {
      for (int y = y0; y < y1; y++)
        for (int x = 0; x < q.nx; x++) {
          double s = 0;
          int c = 0, mar = 0, t = 0;
          for (int j = 2 * y; j < std::min(ny, 2 * y + 2); j++)
            for (int i = 2 * x; i < std::min(nx, 2 * x + 2); i++) {
              float v = a[(size_t)j * nx + i];
              t++;
              if (!std::isnan(v))
                s += v, c++;
              else
                mar += es_mar(v);
            }
          q.z[(size_t)y * q.nx + x] = 2 * c >= t && c ? (float)(s / c) : mar ? celda_mar() : NAN;
        }
    });
    n.push_back(std::move(q));
    nx = n.back().nx;
    ny = n.back().ny;
    a = n.back().z.data();
  }
  std::vector<float> u;
  for (size_t i = 0; i < (size_t)nx * ny; i++)
    if (!std::isnan(a[i])) u.push_back(a[i]);
  if (u.size() > 10) {
    auto q = [&](double p) {
      size_t i = p * (u.size() - 1);
      std::nth_element(u.begin(), u.begin() + i, u.end());
      return (double)u[i];
    };
    z0 = q(.005);
    z1 = std::max(z0 + 1, q(.995));
  }
}
RedGeneral::RedGeneral(const Malla& m, const Flujo& f, double minimo) {
  static const int DX[8] = {1, 1, 0, -1, -1, -1, 0, 1}, DY[8] = {0, 1, 1, 1, 0, -1, -1, -1};
  const double k = m.celda * m.celda / 1e6;
  const std::uint32_t um = std::max(1.0, minimo / k);
  auto rio = [&](int i) { return f.acum[i] >= um; };
  auto nace = [&](int i) {  // naciente o confluencia
    int x = i % m.nx, y = i / m.nx, c = 0;
    for (int d = 0; d < 8; d++) {
      int a = x + DX[d], b = y + DY[d];
      if (a < 0 || b < 0 || a >= m.nx || b >= m.ny) continue;
      int j = m.i(a, b);
      if (rio(j) && f.dir[j] == (d + 4) % 8) c++;
    }
    return c != 1;
  };
  std::mutex mx;
  en_paralelo(m.ny, [&](int y0, int y1) {
    std::vector<Rio> l;
    for (int y = y0; y < y1; y++)
      for (int x = 0; x < m.nx; x++) {
        int i = m.i(x, y);
        if (!rio(i) || !nace(i)) continue;
        Rio q;
        int j = i;
        q.x0 = q.x1 = x + .5f;
        q.y0 = q.y1 = y + .5f;
        while (true) {
          float a = j % m.nx + .5f, b = j / m.nx + .5f;
          q.p.push_back({a, b});
          q.x0 = std::min(q.x0, a);
          q.x1 = std::max(q.x1, a);
          q.y0 = std::min(q.y0, b);
          q.y1 = std::max(q.y1, b);
          if (j != i && nace(j)) break;
          q.area = f.acum[j] * k;
          if (f.dir[j] < 0) break;
          j += DX[(int)f.dir[j]] + DY[(int)f.dir[j]] * m.nx;
        }
        if (q.p.size() > 1) l.push_back(std::move(q));
      }
    std::lock_guard<std::mutex> g(mx);
    for (auto& q : l) r.push_back(std::move(q));
  });
  std::sort(r.begin(), r.end(), [](auto& a, auto& b) {
    return a.area > b.area || (a.area == b.area && std::tie(a.x0, a.y0) < std::tie(b.x0, b.y0));
  });
}
QColor color_rampa(Rampa r, double t) {
  using P = std::vector<std::array<double, 4>>;
  static const P ALT{{0, 96, 148, 108},    {.12, 139, 176, 116}, {.28, 201, 209, 142}, {.45, 236, 214, 150},
                     {.62, 214, 168, 112}, {.78, 172, 122, 92},  {.9, 176, 158, 152},  {1, 250, 250, 250}},
      PEN{{0, 47, 128, 86}, {.2, 150, 190, 96}, {.4, 245, 224, 110}, {.65, 232, 130, 56}, {1, 158, 28, 38}},
      ROS{{0, 214, 69, 65},    {.125, 233, 160, 59}, {.25, 230, 214, 76}, {.375, 120, 184, 84}, {.5, 52, 152, 130},
          {.625, 58, 132, 190}, {.75, 84, 92, 178},   {.875, 162, 84, 160}, {1, 214, 69, 65}},
      AZU{{0, 226, 240, 247}, {.25, 158, 206, 229}, {.5, 84, 158, 203}, {.75, 27, 104, 168}, {1, 8, 44, 92}},
      CAL{{0, 255, 247, 214}, {.3, 253, 206, 115}, {.6, 238, 120, 58}, {.85, 183, 36, 44}, {1, 101, 10, 32}},
      VER{{0, 247, 250, 226}, {.35, 180, 214, 134}, {.7, 66, 148, 80}, {1, 12, 74, 48}},
      DIV{{0, 158, 60, 38}, {.25, 226, 150, 96}, {.5, 244, 243, 236}, {.75, 110, 172, 200}, {1, 20, 88, 140}};
  const P& p = r == Rampa::Altitud     ? ALT
               : r == Rampa::Pendiente ? PEN
               : r == Rampa::Rosa      ? ROS
               : r == Rampa::Calor     ? CAL
               : r == Rampa::Verde     ? VER
               : r == Rampa::Divergente ? DIV
                                        : AZU;
  t = std::isnan(t) ? 0 : std::clamp(t, 0.0, 1.0);
  for (size_t i = 1; i < p.size(); i++)
    if (t <= p[i][0]) {
      double q = (t - p[i - 1][0]) / (p[i][0] - p[i - 1][0]);
      auto c = [&](int j) { return (int)std::lround(p[i - 1][j] + q * (p[i][j] - p[i - 1][j])); };
      return QColor(c(1), c(2), c(3));
    }
  return QColor(p.back()[1], p.back()[2], p.back()[3]);
}
// Mapa base: coordenadas de Web Mercator (en teselas) de cada esquina de una rejilla de 32 píxeles
struct RejillaBase {
  static constexpr int P = 32;
  int nx = 0, ny = 0;
  std::vector<float> u, v;
  double u0 = 0, v0 = 0;
  RejillaBase(const Escena& e, const Encuadre& q) {
    if (e.zoom < 0 || e.teselas.isEmpty()) return;
    nx = q.t.width() / P + 2;
    ny = q.t.height() / P + 2;
    const Malla& m = *e.relieve->m;
    std::vector<double> X(nx * ny), Y(nx * ny);
    for (int j = 0; j < ny; j++)
      for (int i = 0; i < nx; i++) {
        X[j * nx + i] = m.x0 + (i * P / q.k + q.o.x()) * m.celda;
        Y[j * nx + i] = m.y0 - (j * P / q.k + q.o.y()) * m.celda;
      }
    try {
      Proyector(m.wkt, 3857).pasa(X, Y);
    } catch (const Error&) {
      nx = 0;
      return;
    }
    const double R = 20037508.342789244, T = std::pow(2.0, e.zoom);
    u.resize(nx * ny);
    v.resize(nx * ny);
    for (int i = 0; i < nx * ny; i++) {
      double a = (X[i] + R) / (2 * R) * T, b = (R - Y[i]) / (2 * R) * T;
      if (!i) u0 = std::floor(a), v0 = std::floor(b);
      u[i] = a - u0;
      v[i] = b - v0;
    }
  }
  void en(int x, int y, double& a, double& b) const {
    int i = x / P, j = y / P, k = j * nx + i;
    float s = (x % P) / (float)P, t = (y % P) / (float)P;
    auto f = [&](const std::vector<float>& w) {
      return (1 - t) * ((1 - s) * w[k] + s * w[k + 1]) + t * ((1 - s) * w[k + nx] + s * w[k + nx + 1]);
    };
    a = u0 + f(u);
    b = v0 + f(v);
  }
};
QImage pinta_fondo(const Escena& e, const Encuadre& q, const std::atomic<bool>* paro) {
  QImage im(q.t, QImage::Format_RGB32);
  const bool osc = e.oscuro;
  const QRgb vacio = osc ? qRgb(17, 24, 23) : qRgb(236, 240, 239), mar = osc ? qRgb(20, 42, 54) : qRgb(203, 222, 232);
  if (!e.relieve) {
    im.fill(vacio);
    return im;
  }
  const Relieve& R = *e.relieve;
  int L = 0;
  while (L < (int)R.n.size() && 1.35 / q.k > (2 << L)) L++;
  const int nx = L ? R.n[L - 1].nx : R.m->nx, ny = L ? R.n[L - 1].ny : R.m->ny;
  const float* Z = L ? R.n[L - 1].z.data() : R.m->z.data();
  const double s = 1 << L, inv = 1 / (q.k * s), celda = R.m->celda * s;
  const bool fino = inv < .8;  // más de un píxel por celda: se interpola
  const double ex = 1 + .4 * std::max(0.0, std::log2(R.m->celda / q.k / 30));
  double z0 = R.z0, z1 = R.z1;
  const Cuenca* C = e.activa.get();
  if (C) z0 = C->zmin, z1 = std::max(C->zmin + 1, C->zmax);
  QRgb A[256], T[256];
  for (int i = 0; i < 256; i++) A[i] = color_rampa(Rampa::Altitud, i / 255.0).rgb();
  const Tematico* M = e.tema.get();
  if (M)
    for (int i = 0; i < 256; i++) T[i] = color_rampa(M->rampa, i / 255.0).rgb();
  // De celdas del terreno a celdas de un recorte
  auto desfase = [&](const Malla& m) {
    return QPointF((m.x0 - R.m->x0) / m.celda, (R.m->y0 - m.y0) / m.celda);
  };
  QPointF dC = C ? desfase(*C->m) : QPointF(), dM = M ? desfase(*M->m) : QPointF();
  const double rM = M ? R.m->celda / M->m->celda : 1;
  const RejillaBase base(e, q);
  const double lz = std::sin(PI / 4), lh = std::cos(PI / 4);
  static const double AZ[3][3] = {{-.7071, .7071, .55}, {-1, 0, .25}, {0, 1, .2}};
  en_paralelo(q.t.height(), [&](int y0, int y1) {
    for (int y = y0; y < y1; y++) {
      if (paro && *paro) return;
      auto* l = reinterpret_cast<QRgb*>(im.scanLine(y));
      const double fy = (y + .5) / q.k + q.o.y(), v = fy / s - .5;
      for (int x = 0; x < q.t.width(); x++) {
        const double fx = (x + .5) / q.k + q.o.x(), u = fx / s - .5;
        QRgb b = vacio;
        bool hay = false;
        if (base.nx) {
          double a, c;
          base.en(x, y, a, c);
          int tx = (int)a, ty = (int)c;
          auto it = e.teselas.constFind(clave_tesela(e.zoom, tx, ty));
          int g = 0;
          double fa = a - tx, fc = c - ty;
          while (it == e.teselas.constEnd() && ++g < 7 && e.zoom - g >= 0) {  // mientras llega, la más gruesa
            it = e.teselas.constFind(clave_tesela(e.zoom - g, tx >> g, ty >> g));
            if (it != e.teselas.constEnd()) {
              double w = 1 << g;
              fa = a / w - (tx >> g);
              fc = c / w - (ty >> g);
            }
          }
          if (it != e.teselas.constEnd()) {
            const QImage& t = *it;
            b = reinterpret_cast<const QRgb*>(
                t.constScanLine(std::min(t.height() - 1, int(fc * t.height()))))[std::min(t.width() - 1, int(fa * t.width()))];
            if (osc) b = qRgb(qRed(b) * .72, qGreen(b) * .72, qBlue(b) * .74);
            hay = true;
          }
        }
        const int i = (int)std::floor(u + .5), j = (int)std::floor(v + .5);
        if (i < 0 || j < 0 || i >= nx || j >= ny) {
          l[x] = b;
          continue;
        }
        const float zc = Z[(size_t)j * nx + i];
        if (std::isnan(zc)) {
          l[x] = hay ? b : es_mar(zc) ? mar : vacio;
          continue;
        }
        double sh = .72, g1 = 0;  // g1: metros de desnivel por píxel
        double z = zc;
        if (e.sombra || e.curvas > 0) {
          auto en = [&](int a, int c) {
            a = std::clamp(a, 0, nx - 1);
            c = std::clamp(c, 0, ny - 1);
            float w = Z[(size_t)c * nx + a];
            return std::isnan(w) ? zc : w;
          };
          double gx, gy;
          if (fino) {
            int a = (int)std::floor(u), c = (int)std::floor(v);
            double p = u - a, r = v - c;
            float w[4][4];
            for (int n = 0; n < 4; n++)
              for (int o = 0; o < 4; o++) w[n][o] = en(a - 1 + o, c - 1 + n);
            auto dx = [&](int o, int n) { return (w[n][o + 1] - w[n][o - 1]) * .5; };
            auto dy = [&](int o, int n) { return (w[n - 1][o] - w[n + 1][o]) * .5; };
            gx = (1 - r) * ((1 - p) * dx(1, 1) + p * dx(2, 1)) + r * ((1 - p) * dx(1, 2) + p * dx(2, 2));
            gy = (1 - r) * ((1 - p) * dy(1, 1) + p * dy(2, 1)) + r * ((1 - p) * dy(1, 2) + p * dy(2, 2));
            z = (1 - r) * ((1 - p) * w[1][1] + p * w[1][2]) + r * ((1 - p) * w[2][1] + p * w[2][2]);
          } else {
            gx = (en(i + 1, j) - en(i - 1, j)) * .5;
            gy = (en(i, j - 1) - en(i, j + 1)) * .5;
          }
          g1 = std::hypot(gx, gy) * inv;
          gx *= ex / celda;
          gy *= ex / celda;
          const double nn = 1 / std::sqrt(1 + gx * gx + gy * gy);
          sh = 0;
          for (auto& a : AZ) sh += a[2] * std::max(0.0, (-gx * a[0] * lh - gy * a[1] * lh + lz) * nn);
        }
        // Dentro de la cuenca activa, color; fuera, gris suave
        bool en = !C;
        if (C) {
          int a = (int)std::floor(fx - dC.x()), c = (int)std::floor(fy - dC.y());
          en = a >= 0 && c >= 0 && a < C->m->nx && c < C->m->ny && C->dentro[(size_t)c * C->m->nx + a];
        }
        double r, g, z3;
        if (hay) {
          double f = e.sombra ? (en || !e.atenua ? .5 + .72 * sh : .62 + .52 * sh) : 1;
          r = qRed(b) * f, g = qGreen(b) * f, z3 = qBlue(b) * f;
          if (en && C && e.altitud && !M) {
            QRgb t = A[(int)std::clamp(255 * (z - z0) / (z1 - z0), 0.0, 255.0)];
            double f2 = .42 + .82 * sh;
            r = .45 * r + .55 * qRed(t) * f2, g = .45 * g + .55 * qGreen(t) * f2, z3 = .45 * z3 + .55 * qBlue(t) * f2;
          }
        } else if (e.altitud && (en || !e.atenua)) {
          QRgb t = A[(int)std::clamp(255 * (z - z0) / (z1 - z0), 0.0, 255.0)];
          double f = (osc ? .3 : .4) + (osc ? .72 : .84) * sh;
          r = qRed(t) * f, g = qGreen(t) * f, z3 = qBlue(t) * f;
        } else {
          double f = osc ? 26 + 78 * sh : 150 + 118 * sh;
          r = f, g = f * 1.005, z3 = f * 1.004;
        }
        if (M && en) {
          double a = (fx - dM.x()) * rM, c = (fy - dM.y()) * rM;
          int i2 = (int)std::floor(a), j2 = (int)std::floor(c);
          if (i2 >= 0 && j2 >= 0 && i2 < M->m->nx && j2 < M->m->ny) {
            float w = M->v[(size_t)j2 * M->m->nx + i2];
            if (!std::isnan(w) && (e.frente < 0 || w <= e.frente)) {
              QRgb t;
              if (M->rampa == Rampa::Clases) {
                int n = (int)w;
                t = n >= 0 && n < M->clases.size() ? M->clases[n].second.rgb() : qRgb(128, 128, 128);
              } else {
                double p = M->logaritmica ? std::log(std::max(1e-9, (double)w) / std::max(1e-9, M->v0)) /
                                                std::log(M->v1 / std::max(1e-9, M->v0))
                                          : (w - M->v0) / (M->v1 - M->v0);
                if (e.frente >= 0) {  // onda que avanza: más oscura donde acaba de llegar
                  double d = (e.frente - w) / std::max(1e-9, M->v1 - M->v0);
                  p = .92 - .62 * std::min(1.0, d / .22);
                } else if (M->paso > 0)
                  p = (std::floor(w / M->paso) * M->paso + M->paso / 2 - M->v0) / (M->v1 - M->v0);
                t = T[(int)std::clamp(255 * p, 0.0, 255.0)];
              }
              double f = e.sombra ? .5 + .72 * sh : 1, o = e.opaco;
              r = (1 - o) * r + o * qRed(t) * f, g = (1 - o) * g + o * qGreen(t) * f,
              z3 = (1 - o) * z3 + o * qBlue(t) * f;
            }
          }
        }
        if (e.curvas > 0 && en && g1 > 0) {
          const double k = std::round(z / e.curvas), d = std::fabs(z - k * e.curvas) / g1;
          const bool maestra = std::fmod(std::fabs(k), 5) < .5;
          double o = std::clamp((maestra ? 1.15 : .75) - d, 0.0, 1.0) * (maestra ? .75 : .5) * std::clamp(e.curvas / g1 / 5 - .4, 0.0, 1.0);
          r = (1 - o) * r + o * 70, g = (1 - o) * g + o * 45, z3 = (1 - o) * z3 + o * 25;
        }
        l[x] = qRgb(std::clamp((int)r, 0, 255), std::clamp((int)g, 0, 255), std::clamp((int)z3, 0, 255));
      }
    }
  });
  if (e.rios && e.red && !(paro && *paro)) {
    QPainter p(&im);
    p.setRenderHint(QPainter::Antialiasing);
    pinta_rios(p, e, q, 1);
  }
  return im;
}
void pinta_rios(QPainter& p, const Escena& e, const Encuadre& q, double dpr) {
  const double mpp = e.relieve->m->celda / q.k, minimo = std::max(.8, mpp * mpp * 900 / 1e6);
  const double x0 = q.o.x(), y0 = q.o.y(), x1 = x0 + q.t.width() / q.k, y1 = y0 + q.t.height() / q.k;
  const int salto = std::max(1, (int)(1.2 / q.k));
  QColor c = e.oscuro ? QColor("#6aa8dc") : QColor("#2a6db4");
  if (e.activa) c.setAlpha(110);
  int n = 0;
  for (auto& r : e.red->r) {
    if (r.area < minimo || n > 6000) break;
    if (r.x1 < x0 || r.x0 > x1 || r.y1 < y0 || r.y0 > y1) continue;
    n++;
    QPolygonF l;
    for (size_t i = 0; i < r.p.size(); i += salto) l << QPointF((r.p[i].first - x0) * q.k, (r.p[i].second - y0) * q.k);
    l << QPointF((r.p.back().first - x0) * q.k, (r.p.back().second - y0) * q.k);
    p.setPen(QPen(c, dpr * std::clamp(.7 + .55 * std::log10(r.area / minimo), .7, 3.2), Qt::SolidLine, Qt::RoundCap,
                  Qt::RoundJoin));
    p.drawPolyline(l);
  }
}
}  // namespace ys
