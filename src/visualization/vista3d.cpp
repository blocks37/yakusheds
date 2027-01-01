#include "vista3d.h"
#include <QMouseEvent>
#include <QPainter>
#include <QFile>
#include <cmath>
#include "../core/hilos.h"
#include "../core/numerico.h"
#include "grafica.h"
#include "tema.h"
namespace ys {
Vista3D::Vista3D(QWidget* p) : QWidget(p) {
  setMinimumSize(320, 240);
  setFocusPolicy(Qt::StrongFocus);
  setCursor(Qt::OpenHandCursor);
  setAttribute(Qt::WA_OpaquePaintEvent);
  setAccessibleName("Relieve en 3D");
  setAccessibleDescription("Flechas para girar, más y menos para acercar, Inicio para volver a la vista inicial");
  t_.setInterval(33);
  connect(&t_, &QTimer::timeout, this, [this] {
    if (giro_) a_ += .012;
    for (auto& g : gotas_) {
      g.s += g.v;
      if (g.s >= vias_[g.via].size() - 1) g.s = 0;
    }
    update();
  });
  fino_.setSingleShot(true);
  fino_.setInterval(140);
  connect(&fino_, &QTimer::timeout, this, [this] {
    mueve_ = false;
    update();
  });
}
void Vista3D::pon(std::shared_ptr<const Cuenca> c, const QImage& t) {
  c_ = c;
  tex_ = t.convertToFormat(QImage::Format_RGB32);
  gotas_.clear();
  vias_.clear();
  if (c_) {
    const Malla& m = *c_->m;
    const double L = std::max(m.nx, m.ny) / 2.0;
    auto en = [&](int i) {
      return std::array<float, 3>{float((i % m.nx + .5 - m.nx / 2.0) / L), float((m.ny / 2.0 - i / m.nx - .5) / L), c_->relleno[i]};
    };
    Azar az(7);
    for (auto& r : c_->red) {
      if (r.orden < std::max(2, c_->grado - 2) || r.celdas.size() < 4) continue;
      std::vector<std::array<float, 3>> v;
      for (size_t k = 0; k < r.celdas.size(); k++) v.push_back(en(r.celdas[k]));
      vias_.push_back(std::move(v));
      int n = std::max<int>(1, vias_.back().size() / 34);
      for (int k = 0; k < n; k++)
        gotas_.push_back({(int)vias_.size() - 1, float(az.u() * (vias_.back().size() - 1)), float(.5 + .22 * r.orden)});
    }
  }
  pon_entorno(entorno_);
}
void Vista3D::pon_textura(const QImage& t) {
  tex_ = t.convertToFormat(QImage::Format_RGB32);
  update();
}
void Vista3D::pon_exageracion(double e) {
  ex_ = e;
  update();
}
void Vista3D::pon_entorno(bool si) {
  entorno_ = si;
  fina_ = arma(900);
  gruesa_ = arma(300);
  update();
}
void Vista3D::gira(bool si) {
  giro_ = si;
  giro_ || agua_ ? t_.start() : t_.stop();
  update();
}
void Vista3D::agua(bool si) {
  agua_ = si;
  giro_ || agua_ ? t_.start() : t_.stop();
  update();
}
void Vista3D::vista(double g, double h) {
  a_ = g;
  p_ = h;
  px_ = 0;
  py_ = .1;
  d_ = 2.55;
  update();
}
Vista3D::Red Vista3D::arma(int lado) const {
  Red r;
  if (!c_) return r;
  const Malla& m = *c_->m;
  r.paso = std::max(1, (int)std::ceil(std::max(m.nx, m.ny) / (double)lado));
  r.nx = (m.nx - 1) / r.paso + 1;
  r.ny = (m.ny - 1) / r.paso + 1;
  const double L = std::max(m.nx, m.ny) / 2.0;
  const size_t n = (size_t)r.nx * r.ny;
  r.x.resize(n);
  r.y.resize(n);
  r.z.resize(n);
  r.en.resize(n);
  for (int j = 0; j < r.ny; j++)
    for (int i = 0; i < r.nx; i++) {
      int a = std::min(m.nx - 1, i * r.paso), b = std::min(m.ny - 1, j * r.paso), k = m.i(a, b);
      size_t q = (size_t)j * r.nx + i;
      r.x[q] = (a + .5 - m.nx / 2.0) / L;
      r.y[q] = (m.ny / 2.0 - b - .5) / L;
      float z = m.z[k];
      r.en[q] = entorno_ ? 1 : c_->dentro[k];
      r.z[q] = std::isnan(z) ? (entorno_ ? 0.f : (float)c_->zmin) : z;
    }
  return r;
}
std::array<float, 3> Vista3D::proyecta(float x, float y, float z, QSizeF t) const {
  const Malla& m = *c_->m;
  const double L = std::max(m.nx, m.ny) / 2.0 * m.celda, Z = (z - (c_->zmin + c_->zmax) / 2) / L * ex_;
  const double ca = std::cos(a_), sa = std::sin(a_), cp = std::cos(p_), sp = std::sin(p_);
  double X = x * ca - y * sa, Y = x * sa + y * ca, xc = X + px_, yc = Y * sp + Z * cp + py_, D = d_ + Y * cp - Z * sp;
  double F = 1.55 * std::min(t.width() / 1.25, t.height());
  D = std::max(.15, D);
  return {float(t.width() / 2 + F * xc / D), float(t.height() / 2 - F * yc / D), float(D)};
}
void Vista3D::rasteriza(QImage& im, const Red& r, std::vector<float>* prof, bool suave) const {
  const int W = im.width(), H = im.height();
  std::vector<float> zb((size_t)W * H, 1e9f);
  const size_t n = r.x.size();
  std::vector<std::array<float, 3>> P(n);
  std::vector<float> U(n), V(n);
  const Malla& m = *c_->m;
  const float tw = tex_.width() - 1, th = tex_.height() - 1;
  en_paralelo(r.ny, [&](int a, int b) {
    for (size_t q = (size_t)a * r.nx; q < (size_t)b * r.nx; q++) {
      P[q] = proyecta(r.x[q], r.y[q], r.z[q], im.size());
      U[q] = std::min<float>(tw, (std::min<int>(m.nx - 1, int(q % r.nx) * r.paso) + .5f) / m.nx * tw);
      V[q] = std::min<float>(th, (std::min<int>(m.ny - 1, int(q / r.nx) * r.paso) + .5f) / m.ny * th);
    }
  });
  const double base = c_->zmin - .06 * (c_->zmax - c_->zmin) - .02 * std::max(m.nx, m.ny) * m.celda / ex_;
  auto* pix = reinterpret_cast<QRgb*>(im.bits());
  const auto* tx = reinterpret_cast<const QRgb*>(tex_.constBits());
  const int tl = tex_.bytesPerLine() / 4, il = im.bytesPerLine() / 4;
  const bool osc = tema_oscuro();
  en_paralelo(H, [&](int y0, int y1) {
    struct Q {
      float x, y, z, u, v;
    };
    auto tri = [&](const Q& a, const Q& b, const Q& c, int luz) {  // luz < 0: textura; si no, muro de ese tono
      float mny = std::min({a.y, b.y, c.y}), mxy = std::max({a.y, b.y, c.y});
      if (mxy < y0 || mny >= y1) return;
      float mnx = std::min({a.x, b.x, c.x}), mxx = std::max({a.x, b.x, c.x});
      if (mxx < 0 || mnx >= W) return;
      float A = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
      if (std::fabs(A) < 1e-6f) return;
      A = 1 / A;
      int iy0 = std::max(y0, (int)std::floor(mny)), iy1 = std::min(y1 - 1, (int)std::ceil(mxy)),
          ix0 = std::max(0, (int)std::floor(mnx)), ix1 = std::min(W - 1, (int)std::ceil(mxx));
      const float e = -.02f;
      for (int y = iy0; y <= iy1; y++)
        for (int x = ix0; x <= ix1; x++) {
          float px = x + .5f - a.x, py = y + .5f - a.y;
          float s = (px * (c.y - a.y) - (c.x - a.x) * py) * A, t = ((b.x - a.x) * py - px * (b.y - a.y)) * A;
          if (s < e || t < e || s + t > 1 - e) continue;
          float z = a.z + s * (b.z - a.z) + t * (c.z - a.z);
          size_t k = (size_t)y * W + x;
          if (z >= zb[k]) continue;
          zb[k] = z;
          if (luz >= 0) {
            pix[(size_t)y * il + x] = osc ? qRgb(luz * .42, luz * .38, luz * .34) : qRgb(luz, luz * .9, luz * .78);
          } else {
            float u = a.u + s * (b.u - a.u) + t * (c.u - a.u), v = a.v + s * (b.v - a.v) + t * (c.v - a.v);
            if (!suave) {
              int i = std::clamp((int)(u + .5f), 0, (int)tw), j = std::clamp((int)(v + .5f), 0, (int)th);
              pix[(size_t)y * il + x] = tx[(size_t)j * tl + i];
            } else {
              u = std::clamp(u, 0.f, tw - .01f), v = std::clamp(v, 0.f, th - .01f);
              int i = (int)u, j = (int)v;
              float a1 = u - i, b1 = v - j, w[4] = {(1 - a1) * (1 - b1), a1 * (1 - b1), (1 - a1) * b1, a1 * b1};
              QRgb q[4] = {tx[(size_t)j * tl + i], tx[(size_t)j * tl + i + 1], tx[(size_t)(j + 1) * tl + i], tx[(size_t)(j + 1) * tl + i + 1]};
              float R = 0, G = 0, B = 0;
              for (int k2 = 0; k2 < 4; k2++) R += w[k2] * qRed(q[k2]), G += w[k2] * qGreen(q[k2]), B += w[k2] * qBlue(q[k2]);
              pix[(size_t)y * il + x] = qRgb((int)R, (int)G, (int)B);
            }
          }
        }
    };
    auto en = [&](size_t q) { return Q{P[q][0], P[q][1], P[q][2], U[q], V[q]}; };
    auto hay = [&](int i, int j, int k) {  // triángulo k (0 o 1) de la celda i, j
      if (i < 0 || j < 0 || i >= r.nx - 1 || j >= r.ny - 1) return false;
      size_t a = (size_t)j * r.nx + i;
      return k ? r.en[a + 1] && r.en[a + r.nx + 1] && r.en[a + r.nx] : r.en[a] && r.en[a + 1] && r.en[a + r.nx];
    };
    auto muro = [&](size_t a, size_t b) {
      auto p = proyecta(r.x[a], r.y[a], base, im.size()), q = proyecta(r.x[b], r.y[b], base, im.size());
      float g = std::atan2(r.y[b] - r.y[a], r.x[b] - r.x[a]);
      int l = 128 + (int)(7 * std::cos(2 * (g - .8f)));
      Q A = en(a), B = en(b), C{p[0], p[1], p[2], 0, 0}, D{q[0], q[1], q[2], 0, 0};
      tri(A, B, C, l);
      tri(B, D, C, l);
    };
    for (int j = 0; j < r.ny - 1; j++)
      for (int i = 0; i < r.nx - 1; i++) {
        size_t a = (size_t)j * r.nx + i, b = a + 1, c = a + r.nx, d = c + 1;
        bool t0 = hay(i, j, 0), t1 = hay(i, j, 1);
        if (t0) {
          tri(en(a), en(b), en(c), -1);
          if (!t1) muro(b, c);
          if (!hay(i, j - 1, 1)) muro(a, b);
          if (!hay(i - 1, j, 1)) muro(c, a);
        }
        if (t1) {
          tri(en(b), en(d), en(c), -1);
          if (!t0) muro(b, c);
          if (!hay(i, j + 1, 0)) muro(d, c);
          if (!hay(i + 1, j, 0)) muro(b, d);
        }
      }
  });
  if (prof) prof->swap(zb);
}
static void cielo(QImage& im) {
  const bool o = tema_oscuro();
  QLinearGradient g(0, 0, 0, im.height());
  g.setColorAt(0, o ? QColor("#0f1a1e") : QColor("#dbe9f0"));
  g.setColorAt(1, o ? QColor("#1a2422") : QColor("#f7f9f8"));
  QPainter(&im).fillRect(im.rect(), g);
}
void Vista3D::dibuja_gotas(QPainter& p, const std::vector<float>& prof, QSize t) const {
  p.setRenderHint(QPainter::Antialiasing);
  for (auto& g : gotas_) {
    auto& v = vias_[g.via];
    int i = std::min<int>(v.size() - 2, (int)g.s);
    float q = g.s - i;
    float x = v[i][0] + q * (v[i + 1][0] - v[i][0]), y = v[i][1] + q * (v[i + 1][1] - v[i][1]), z = v[i][2] + q * (v[i + 1][2] - v[i][2]);
    auto s = proyecta(x, y, z, t);
    int a = (int)s[0], b = (int)s[1];
    if (a < 0 || b < 0 || a >= t.width() || b >= t.height() || s[2] > prof[(size_t)b * t.width() + a] + .025f) continue;
    double r = std::clamp(5.2 / s[2], 1.1, 4.0) * t.height() / 700.0;
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(120, 205, 255, 90));
    p.drawEllipse(QPointF(s[0], s[1]), r * 1.8, r * 1.8);
    p.setBrush(QColor(240, 252, 255, 240));
    p.drawEllipse(QPointF(s[0], s[1]), r * .8, r * .8);
  }
}
QImage Vista3D::imagen(QSize t) {
  QImage im(t, QImage::Format_RGB32);
  cielo(im);
  if (!c_ || tex_.isNull()) return im;
  std::vector<float> z;
  rasteriza(im, fina_, &z, true);
  if (agua_) {
    QPainter p(&im);
    dibuja_gotas(p, z, t);
  }
  return im;
}
void Vista3D::paintEvent(QPaintEvent*) {
  QPainter p(this);
  const double e = devicePixelRatioF();
  const bool rapido = mueve_ || giro_ || agua_;
  const double f = rapido ? std::min(1.0, 900.0 / std::max(1, width())) : e < 1.5 ? 1.6 : 1;  // quieto, con más puntos y suavizado
  QSize t(std::max(1, int(width() * e * f)), std::max(1, int(height() * e * f)));
  QImage im(t, QImage::Format_RGB32);
  cielo(im);
  if (c_ && !tex_.isNull()) {
    std::vector<float> z;
    rasteriza(im, rapido ? gruesa_ : fina_, &z, !rapido);
    if (agua_) {
      QPainter q(&im);
      dibuja_gotas(q, z, t);
    }
  }
  p.setRenderHint(QPainter::SmoothPixmapTransform);
  p.drawImage(rect(), im);
  const auto& c = colores();
  p.setRenderHint(QPainter::Antialiasing);
  if (!c_) {
    p.setPen(c.tinta2);
    p.drawText(rect(), Qt::AlignCenter, "Delimite una cuenca para verla en 3D");
    return;
  }
  // Norte: gira con la vista
  QPointF o(width() - 40, height() - 44);
  p.setPen(Qt::NoPen);
  QColor pn = c.panel;
  pn.setAlpha(225);
  p.setBrush(pn);
  p.drawEllipse(o, 25, 25);
  QPointF n(-std::sin(a_) * -18, -std::cos(a_) * std::max(.35, std::sin(p_)) * 18);
  n.setX(-18 * std::sin(a_));
  p.setPen(QPen(c.tinta, 2, Qt::SolidLine, Qt::RoundCap));
  p.drawLine(o - n * .6, o + n * .6);
  p.setBrush(QColor("#c0392b"));
  p.setPen(Qt::NoPen);
  p.drawEllipse(o + n * .6, 3.4, 3.4);
  p.setPen(c.tinta);
  p.drawText(QRectF(o.x() + n.x() * 1.15 - 10, o.y() + n.y() * 1.15 - 8, 20, 16), Qt::AlignCenter, "N");
  p.setPen(c.tinta2);
  p.drawText(QPointF(14, height() - 14), "Alturas exageradas " + numero_es(ex_, 2) + " veces");
}
void Vista3D::mousePressEvent(QMouseEvent* e) {
  ant_ = e->pos();
  setFocus();
  setCursor(Qt::ClosedHandCursor);
}
void Vista3D::mouseMoveEvent(QMouseEvent* e) {
  if (!e->buttons()) return;
  QPoint d = e->pos() - ant_;
  ant_ = e->pos();
  if (e->buttons() & Qt::RightButton || e->modifiers() & Qt::ShiftModifier) {
    px_ += d.x() * d_ / (1.55 * height());
    py_ -= d.y() * d_ / (1.55 * height());
  } else {
    a_ -= d.x() * .0085;
    p_ = std::clamp(p_ + d.y() * .006, .06, 1.5);
  }
  mueve_ = true;
  fino_.start();
  update();
}
void Vista3D::mouseReleaseEvent(QMouseEvent*) {
  setCursor(Qt::OpenHandCursor);
  mueve_ = false;
  update();
}
void Vista3D::mouseDoubleClickEvent(QMouseEvent*) { vista(-.5, .62); }
void Vista3D::wheelEvent(QWheelEvent* e) {
  d_ = std::clamp(d_ * std::pow(.9989, e->angleDelta().y()), .7, 7.0);
  mueve_ = true;
  fino_.start();
  update();
}
void Vista3D::keyPressEvent(QKeyEvent* e) {
  switch (e->key()) {
    case Qt::Key_Left: a_ += .08; break;
    case Qt::Key_Right: a_ -= .08; break;
    case Qt::Key_Up: p_ = std::min(1.5, p_ + .06); break;
    case Qt::Key_Down: p_ = std::max(.06, p_ - .06); break;
    case Qt::Key_Plus: d_ = std::max(.7, d_ / 1.1); break;
    case Qt::Key_Minus: d_ = std::min(7.0, d_ * 1.1); break;
    case Qt::Key_Home: vista(-.5, .62); return;
    default: QWidget::keyPressEvent(e); return;
  }
  mueve_ = true;
  fino_.start();
  update();
}
// GIF animado: paleta común de 252 colores y compresión LZW
static void lzw(QByteArray& o, const std::vector<std::uint8_t>& d) {
  o.append((char)8);
  std::uint32_t acc = 0;
  int nb = 0;
  QByteArray blo;
  auto saca = [&](int c, int n) {
    acc |= (std::uint32_t)c << nb;
    nb += n;
    while (nb >= 8) {
      blo.append((char)(acc & 255));
      acc >>= 8;
      nb -= 8;
      if (blo.size() == 255) {
        o.append((char)255);
        o.append(blo);
        blo.clear();
      }
    }
  };
  std::vector<std::int16_t> T(4096 * 256, -1);
  int sig = 258, bits = 9;
  saca(256, bits);
  int w = d[0];
  for (size_t i = 1; i < d.size(); i++) {
    auto& t = T[w * 256 + d[i]];
    if (t >= 0) {
      w = t;
      continue;
    }
    saca(w, bits);
    if (sig < 4096) {
      t = sig++;
      if (sig > (1 << bits) && bits < 12) bits++;
    } else {
      saca(256, bits);
      std::fill(T.begin(), T.end(), -1);
      sig = 258;
      bits = 9;
    }
    w = d[i];
  }
  saca(w, bits);
  saca(257, bits);
  if (nb) saca(0, 8 - nb);
  if (blo.size()) {
    o.append((char)blo.size());
    o.append(blo);
  }
  o.append((char)0);
}
bool Vista3D::graba_gif(const QString& ruta, QSize t, int n, const std::function<bool(double)>& avance) {
  QByteArray o("GIF89a");
  auto u16 = [&](int v) {
    o.append((char)(v & 255));
    o.append((char)(v >> 8));
  };
  u16(t.width());
  u16(t.height());
  o.append((char)0xF7);
  o.append((char)0);
  o.append((char)0);
  for (int i = 0; i < 252; i++) {  // 6 × 7 × 6
    o.append((char)(i / 42 * 51));
    o.append((char)(i / 6 % 7 * 42));
    o.append((char)(i % 6 * 51));
  }
  for (int i = 0; i < 12; i++) o.append((char)0);
  o.append("\x21\xFF\x0BNETSCAPE2.0\x03\x01", 16);
  u16(0);
  o.append((char)0);
  const double a = a_;
  static const int B[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  for (int k = 0; k < n; k++) {
    if (avance && !avance(k / (double)n)) {
      a_ = a;
      return false;
    }
    a_ = a + 2 * 3.14159265358979 * k / n;
    for (auto& g : gotas_) {
      g.s += g.v * 2;
      if (g.s >= vias_[g.via].size() - 1) g.s = 0;
    }
    QImage im = imagen(t);
    std::vector<std::uint8_t> d((size_t)t.width() * t.height());
    en_paralelo(t.height(), [&](int y0, int y1) {
      for (int y = y0; y < y1; y++) {
        auto* l = reinterpret_cast<const QRgb*>(im.constScanLine(y));
        for (int x = 0; x < t.width(); x++) {
          double q = (B[y & 3][x & 3] + .5) / 16 - .5;
          int r = std::clamp((int)std::lround(qRed(l[x]) / 51.0 + q), 0, 5), g = std::clamp((int)std::lround(qGreen(l[x]) / 42.5 + q), 0, 6),
              b = std::clamp((int)std::lround(qBlue(l[x]) / 51.0 + q), 0, 5);
          d[(size_t)y * t.width() + x] = r * 42 + g * 6 + b;
        }
      }
    });
    o.append("\x21\xF9\x04\x00", 4);
    u16(6);
    o.append((char)0);
    o.append((char)0);
    o.append((char)0x2C);
    u16(0);
    u16(0);
    u16(t.width());
    u16(t.height());
    o.append((char)0);
    lzw(o, d);
  }
  o.append((char)0x3B);
  a_ = a;
  update();
  QFile f(ruta);
  return f.open(QIODevice::WriteOnly) && f.write(o) == o.size();
}
}  // namespace ys
