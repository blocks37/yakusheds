#include "mapa.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <cmath>
#include "grafica.h"
#include "tema.h"
#include "teselas.h"
namespace ys {
Mapa::Mapa(QWidget* p) : QWidget(p), te_(new Teselas(this)) {
  setMouseTracking(true);
  setFocusPolicy(Qt::StrongFocus);
  setMinimumSize(280, 200);
  setAccessibleName("Mapa");
  setAccessibleDescription("Flechas para mover, más y menos para acercar, Inicio para ver la cuenca, Suprimir para quitarla");
  setAttribute(Qt::WA_OpaquePaintEvent);
  hilo_.setMaxThreadCount(1);
  agua_.setInterval(40);
  connect(&agua_, &QTimer::timeout, this, [this] {
    fase_ -= 1.1;
    update();
  });
  espera_.setSingleShot(true);
  espera_.setInterval(90);
  connect(&espera_, &QTimer::timeout, this, &Mapa::pide);
  connect(te_, &Teselas::llego, this, [this] {
    if (!espera_.isActive()) espera_.start();
  });
}
Mapa::~Mapa() {
  paro_ = true;
  hilo_.waitForDone();
}
const CuencaMapa* Mapa::la_activa() const {
  for (auto& c : cu_)
    if (c.id == activa_) return &c;
  return nullptr;
}
void Mapa::pon_terreno(std::shared_ptr<const Relieve> r) {
  r_ = r;
  f_.reset();
  red_.reset();
  tema_.reset();
  cu_.clear();
  activa_.clear();
  l_.clear();
  fondo_ = {};
  ajustada_ = false;
  encuadra("todo");
}
void Mapa::pon_flujo(std::shared_ptr<const Flujo> f, std::shared_ptr<const RedGeneral> red) {
  f_ = f;
  red_ = red;
  pide();
}
void Mapa::pon_cuencas(const QVector<CuencaMapa>& c, const QString& a) {
  cu_ = c;
  activa_ = a;
  // El nombre de cada cuenca va en la parte que ninguna otra, más pequeña, tapa
  for (auto& u : cu_) {
    u.letrero = {u.c->centroide_x, u.c->centroide_y};
    std::vector<const Cuenca*> otras;
    for (auto& w : cu_)
      if (w.visible && w.c->area < u.c->area && w.id != u.id) otras.push_back(w.c.get());
    if (otras.empty()) continue;
    const size_t salto = std::max<size_t>(1, u.c->orden.size() / 8000);
    std::vector<QPointF> P;
    QPointF s;
    for (size_t i = 0; i < u.c->orden.size(); i += salto) {
      const QPointF q(u.c->m->x(u.c->orden[i]), u.c->m->y(u.c->orden[i]));
      if (std::any_of(otras.begin(), otras.end(), [&](const Cuenca* o) { const int k = o->m->celda_en(q.x(), q.y()); return k >= 0 && o->dentro[k]; })) continue;
      P.push_back(q), s += q;
    }
    if (P.empty() || P.size() == (u.c->orden.size() + salto - 1) / salto) continue;
    s /= P.size();
    u.letrero = *std::min_element(P.begin(), P.end(), [&](const QPointF& x, const QPointF& y) { return QLineF(x, s).length() < QLineF(y, s).length(); });
  }
  pide();
  update();
}
void Mapa::pon_tema(std::shared_ptr<const Tematico> t) {
  tema_ = t;
  frente_ = -1;
  pide();
  update();
}
void Mapa::pon_capas(const QVector<CapaPropia>& c) {
  capas_ = c;
  update();
}
void Mapa::pon_ver(const QString& c, bool v) {
  if (v)
    ver_.insert(c);
  else
    ver_.remove(c);
  pide();
  update();
}
void Mapa::pon_base(const QString& id) {
  te_->usa(id);
  pide();
}
void Mapa::pon_opaco(double o) {
  opaco_ = o;
  pide();
}
void Mapa::pon_frente(double f) {
  frente_ = f;
  pide();
}
void Mapa::pon_marca(double x, double y) {
  marca_ = {x, y};
  update();
}
void Mapa::pon_espera(const QString& t, double a) {
  espera_t_ = t;
  espera_a_ = a;
  update();
}
void Mapa::modo(Modo m) {
  modo_ = m;
  iman_ = -1;
  if (m != Medir && m != Perfil) l_.clear();
  setCursor(m == Mover ? Qt::OpenHandCursor : Qt::CrossCursor);
  pide();
  update();
}
void Mapa::anima_agua(bool si) {
  si ? agua_.start() : agua_.stop();
  update();
}
void Mapa::retema() {
  pide();
  update();
}
QString Mapa::credito() const { return te_->activa() ? te_->fuente().credito : QString(); }
double Mapa::curvas(const Encuadre& v) const {
  if (!r_) return 0;
  const double mpp = r_->m->celda / v.k;  // unas 8 líneas por centímetro en una ladera de 50 %
  for (double c : {2., 5., 10., 20., 25., 50., 100., 200., 500.})
    if (c >= mpp * 4.5) return c;
  return 1000;
}
Escena Mapa::escena() const {
  Escena e;
  e.relieve = r_;
  e.tema = tema_;
  if (auto* a = la_activa()) e.activa = a->c;
  // La red de todo el terreno solo se enseña para elegir una salida, o si se pide
  e.red = red_;
  e.rios = modo_ == Salida || cu_.isEmpty() || ver_.contains("rios");
  if (modo_ == Salida) e.activa.reset();
  e.sombra = ver_.contains("sombra");
  e.altitud = ver_.contains("altitud");
  e.atenua = ver_.contains("atenua");
  e.oscuro = tema_oscuro();
  e.frente = frente_;
  e.opaco = opaco_;
  if (ver_.contains("curvas")) e.curvas = curvas(v_);
  if (te_->activa() && r_) {
    const double mpp = r_->m->celda / v_.k;
    e.zoom = std::clamp((int)std::lround(std::log2(156543.034 * .97 / mpp)), 2, te_->fuente().maximo);
    e.teselas = te_->listas();
    e.wkt = QString::fromStdString(r_->m->wkt);
  }
  return e;
}
void Mapa::pide_teselas() {
  if (!te_->activa() || !r_) return;
  const Malla& m = *r_->m;
  std::vector<double> X, Y;
  for (double a : {0., .5, 1.})
    for (double b : {0., .5, 1.}) {
      X.push_back(m.x0 + (v_.o.x() + a * v_.t.width() / v_.k) * m.celda);
      Y.push_back(m.y0 - (v_.o.y() + b * v_.t.height() / v_.k) * m.celda);
    }
  try {
    Proyector(m.wkt, 3857).pasa(X, Y);
  } catch (const Error&) {
    return;
  }
  const double R = 20037508.342789244;
  int z = escena().zoom;
  for (int g : {std::max(2, z - 3), z}) {
    double T = std::pow(2.0, g);
    auto tx = [&](double x) { return (int)std::floor((x + R) / (2 * R) * T); };
    auto ty = [&](double y) { return (int)std::floor((R - y) / (2 * R) * T); };
    auto [x0, x1] = std::minmax_element(X.begin(), X.end());
    auto [y0, y1] = std::minmax_element(Y.begin(), Y.end());
    te_->pide(g, tx(*x0), ty(*y1), tx(*x1), ty(*y0));
  }
}
void Mapa::showEvent(QShowEvent* e) {
  QWidget::showEvent(e);
  if (sucio_ && !curso_) lanza();
}
void Mapa::pide() {
  sucio_ = true;
  if (!curso_ && isVisible()) lanza();
}
void Mapa::lanza() {
  if (!r_ || v_.t.isEmpty()) return;
  sucio_ = false;
  curso_ = true;
  pide_teselas();
  hilo_.start([this, e = escena(), v = v_] {
    QImage im = pinta_fondo(e, v, &paro_);
    if (paro_) return;
    QMetaObject::invokeMethod(this, [this, im, v] {
      fondo_ = im;
      vf_ = v;
      curso_ = false;
      update();
      if (sucio_) lanza();
    });
  });
}
QPointF Mapa::a_px(double x, double y, const Encuadre& v) const {
  const Malla& m = *r_->m;
  return {((x - m.x0) / m.celda - v.o.x()) * v.k, ((m.y0 - y) / m.celda - v.o.y()) * v.k};
}
QPointF Mapa::a_mapa(QPointF p) const {
  const Malla& m = *r_->m;
  p *= dpr();
  return {m.x0 + (p.x() / v_.k + v_.o.x()) * m.celda, m.y0 - (p.y() / v_.k + v_.o.y()) * m.celda};
}
Encuadre Mapa::encuadre_de(const QString& id, QSize t, double margen) const {
  Encuadre v;
  v.t = t;
  if (!r_) return v;
  const Malla& m = *r_->m;
  double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
  for (auto& c : cu_)
    if ((id == "activa" && c.id == activa_) || c.id == id || (id == "cuencas" && c.visible))
      for (auto& [x, y] : c.c->contorno[0]) {
        double a = (x - m.x0) / m.celda, b = (m.y0 - y) / m.celda;
        x0 = std::min(x0, a), x1 = std::max(x1, a), y0 = std::min(y0, b), y1 = std::max(y1, b);
      }
  if (id == "tema" && tema_ && tema_->m) {  // donde el mapa temático tiene valores
    const Malla& q = *tema_->m;
    for (int i = 0; i < (int)tema_->v.size(); i++)
      if (!std::isnan(tema_->v[i])) {
        const double a = (q.x(i) - m.x0) / m.celda, b = (m.y0 - q.y(i)) / m.celda;
        x0 = std::min(x0, a - .5), x1 = std::max(x1, a + .5), y0 = std::min(y0, b - .5), y1 = std::max(y1, b + .5);
      }
    margen = .25;
  }
  if (x0 > x1) {
    x0 = y0 = 0, x1 = m.nx, y1 = m.ny;
    margen = 0;
    if (id != "todo" && id != "activa" && !cu_.isEmpty()) return encuadre_de("activa", t, margen);
  }
  v.k = std::min(t.width() / ((x1 - x0) * (1 + 2 * margen)), t.height() / ((y1 - y0) * (1 + 2 * margen)));
  v.o = {(x0 + x1) / 2 - t.width() / 2.0 / v.k, (y0 + y1) / 2 - t.height() / 2.0 / v.k};
  return v;
}
void Mapa::encuadra(const QString& id) {
  if (!r_ || width() < 10) return;
  const QSize pie(0, id == "todo" || height() < 300 ? 0 : (int)(58 * dpr()));
  v_ = encuadre_de(id, size() * dpr() - pie);
  v_.t = size() * dpr();
  ajustada_ = true;
  fija_ = id;
  pide();
  update();
  emit movido();
}
void Mapa::limita() {
  if (!r_) return;
  const Malla& m = *r_->m;
  double mn = std::min(v_.t.width() / (double)m.nx, v_.t.height() / (double)m.ny) * .5;
  v_.k = std::clamp(v_.k, mn, 60.0);
  double w = v_.t.width() / v_.k, h = v_.t.height() / v_.k;
  v_.o = {std::clamp(v_.o.x(), -w * .8, m.nx - w * .2), std::clamp(v_.o.y(), -h * .8, m.ny - h * .2)};
}
void Mapa::acerca(double f) {
  fija_.clear();
  QPointF c(v_.t.width() / 2.0, v_.t.height() / 2.0), q = c / v_.k + v_.o;
  v_.k *= f;
  limita();
  v_.o = q - c / v_.k;
  limita();
  pide();
  update();
  emit movido();
}
double Mapa::escala() const { return r_ ? r_->m->celda / (v_.k / 1) * dpr() / .0002645833 : 0; }

void dibuja_norte(QPainter& p, QPointF c, double r, const QColor& t) {
  p.save();
  p.translate(c);
  p.setPen(Qt::NoPen);
  p.setBrush(t);
  p.drawPolygon(QPolygonF({{0, -r}, {r * .5, r * .75}, {0, r * .42}}));
  QColor q = t;
  q.setAlpha(120);
  p.setBrush(q);
  p.drawPolygon(QPolygonF({{0, -r}, {-r * .5, r * .75}, {0, r * .42}}));
  p.setPen(t);
  QFont f = p.font();
  f.setBold(true);
  p.setFont(f);
  p.drawText(QRectF(-20, -r - QFontMetricsF(f).height(), 40, QFontMetricsF(f).height()), Qt::AlignCenter, "N");
  p.restore();
}
void dibuja_escala(QPainter& p, QPointF b, double mpp, double ancho, const QColor& t) {
  double L = ancho * mpp, e = std::pow(10, std::floor(std::log10(L))), q = L / e, r = (q >= 5 ? 5 : q >= 2 ? 2 : 1) * e, W = r / mpp;
  p.save();
  double h = std::max(3.0, QFontMetricsF(p.font()).height() * .24);
  for (int i = 0; i < 4; i++) {
    p.setPen(QPen(t, .8));
    p.setBrush(i % 2 ? QBrush(Qt::white) : QBrush(t));
    p.drawRect(QRectF(b.x() + W * i / 4, b.y() - h, W / 4, h));
  }
  p.setPen(t);
  auto te = [&](double v) { return r >= 1000 ? numero_es(v / 1000) : numero_es(v); };
  QFontMetricsF f(p.font());
  p.drawText(QPointF(b.x(), b.y() - h - 4), "0");
  QString m = te(r / 2), u = te(r) + (r >= 1000 ? " km" : " m");
  if (W > 90) p.drawText(QPointF(b.x() + W / 2 - f.horizontalAdvance(m) / 2, b.y() - h - 4), m);
  p.drawText(QPointF(b.x() + W - f.horizontalAdvance(te(r)) / 2, b.y() - h - 4), u);
  p.restore();
}
static bool numeradas(const Tematico& t) { return t.rampa == Rampa::Clases && !t.rotulos.isEmpty() && t.clases.size() > 9; }
QSizeF tam_leyenda(const Tematico& t, const QFontMetricsF& f, bool areas) {
  double h = f.height(), w = f.horizontalAdvance(t.nombre + (t.unidad.isEmpty() ? "" : ", " + t.unidad));
  if (t.rampa != Rampa::Clases) return {std::max(w, h * 11), 2.9 * h};
  if (numeradas(t))  // van numeradas en el mapa; en las láminas, además, con su área
    return {std::max(w, areas ? h * 21 : 0), h * 1.1 + (areas && t.areas.size() == t.clases.size() ? h * 1.25 * ((t.clases.size() + 3) / 4) : 0)};
  int n = std::min<int>(14, t.clases.size());
  for (int i = 0; i < n; i++) w = std::max(w, 1.6 * h + f.horizontalAdvance(t.clases[i].first));
  return {w, h * 1.25 * (n + 1) + (t.clases.size() > 14 ? h : 0)};
}
void dibuja_leyenda(QPainter& p, QRectF r, const Tematico& t, const QColor& tinta, bool areas) {
  p.save();
  QFontMetricsF f(p.font());
  const double h = f.height();
  p.setPen(tinta);
  QFont b = p.font();
  b.setWeight(QFont::DemiBold);
  QFont n = p.font();
  p.setFont(b);
  p.drawText(QPointF(r.x(), r.y() + f.ascent()), t.nombre + (t.unidad.isEmpty() ? "" : ", " + t.unidad));
  p.setFont(n);
  if (numeradas(t)) {
    if (areas && t.areas.size() == t.clases.size()) {
      const int nf = (t.clases.size() + 3) / 4;
      const double w = r.width() / 4;
      p.drawText(QPointF(r.x() + f.horizontalAdvance(t.nombre) * 1.12, r.y() + f.ascent()), "y su área en km²");
      for (int i = 0; i < t.clases.size(); i++) {
        const QRectF q(r.x() + (i / nf) * w, r.y() + h * 1.25 * (i % nf + 1), h * 1.7, h * .98);
        p.fillRect(q, t.clases[i].second);
        const QColor& c = t.clases[i].second;
        p.setPen(c.lightnessF() < .48 ? Qt::white : QColor("#14302f"));
        p.drawText(q, Qt::AlignCenter, t.clases[i].first.section(' ', -1));
        p.setPen(tinta);
        p.drawText(QPointF(q.right() + h * .35, q.top() + f.ascent()), numero_es(t.areas[i], 3));
      }
    }
  } else if (t.rampa == Rampa::Clases) {
    int m = std::min<int>(14, t.clases.size());
    for (int i = 0; i < m; i++) {
      double y = r.y() + h * 1.25 * (i + 1);
      p.fillRect(QRectF(r.x(), y + h * .1, h, h * .8), t.clases[i].second);
      p.drawText(QPointF(r.x() + 1.5 * h, y + f.ascent()), t.clases[i].first);
    }
    if (t.clases.size() > 14) p.drawText(QPointF(r.x(), r.y() + h * 1.25 * (m + 1) + f.ascent() * .8), QString("y %1 más").arg(t.clases.size() - m));
  } else {
    double w = r.width(), y = r.y() + h * 1.2;
    for (int i = 0; i < (int)w; i++) p.fillRect(QRectF(r.x() + i, y, 1.6, h * .6), color_rampa(t.rampa, i / (w - 1)));
    double mid = t.logaritmica ? std::sqrt(t.v0 * t.v1) : (t.v0 + t.v1) / 2;
    p.drawText(QPointF(r.x(), y + h * .7 + f.ascent()), numero_es(t.v0, 3));
    QString q = numero_es(mid, 3), z = numero_es(t.v1, 3);
    p.drawText(QPointF(r.x() + w / 2 - f.horizontalAdvance(q) / 2, y + h * .7 + f.ascent()), q);
    p.drawText(QPointF(r.right() - f.horizontalAdvance(z), y + h * .7 + f.ascent()), z);
  }
  p.restore();
}
static void halo(QPainter& p, QPointF c, const QString& t, const QColor& tinta, const QColor& fondo, double g) {
  QPainterPath q;
  QFontMetricsF f(p.font());
  double y = c.y();
  for (auto& s : t.split('\n')) {
    q.addText(c.x() - f.horizontalAdvance(s) / 2, y + f.ascent() / 2, p.font(), s);
    y += f.height();
  }
  p.strokePath(q, QPen(fondo, g, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  p.fillPath(q, tinta);
}
void Mapa::dibuja_capas(QPainter& p, const Encuadre& v, double e, const Tematico* T) const {
  if (!r_) return;
  const bool osc = tema_oscuro();
  p.setRenderHint(QPainter::Antialiasing);
  const QRectF caja(-20, -20, v.t.width() + 40, v.t.height() + 40);
  auto camino = [&](auto& pts, auto pasa) {
    QPolygonF l;
    QPointF u;
    for (auto& q : pts) {
      QPointF a = pasa(q);
      if (l.isEmpty() || std::fabs(a.x() - u.x()) + std::fabs(a.y() - u.y()) > .9 * e) l << a, u = a;
    }
    return l;
  };
  QVector<QRectF> puestos;  // los nombres no se pisan
  // Las capas van debajo de la cuenca; los puntos y los nombres, encima de todo
  auto pinta = [&](const CapaPropia& c, bool arriba) {
    if (!c.visible) return;
    auto xy = [&](const QPointF& q) { return a_px(q.x(), q.y(), v); };
    if (!arriba) {
      p.setPen(QPen(c.color, c.grosor * e));
      QColor r = c.color;
      r.setAlpha(c.relleno ? 60 : 0);
      p.setBrush(r);
      for (auto& l : c.poligonos) p.drawPolygon(camino(l, xy));
      p.setBrush(Qt::NoBrush);
      for (auto& l : c.lineas) p.drawPolyline(camino(l, xy));
    }
    if (!arriba) return;
    for (int i = 0; i < c.puntos.size(); i++) {
      QPointF q = xy(c.puntos[i]);
      if (c.letrero && std::isfinite(q.x()) && i < c.poligonos.size()) {  // el nombre, en el centro de lo que se ve
        const QPolygonF l = camino(c.poligonos[i], xy);
        const QRectF z = l.boundingRect() & caja.adjusted(60 * e, 40 * e, -60 * e, -40 * e);
        if (z.isEmpty()) continue;
        q = z.center();
        double d0 = l.containsPoint(q, Qt::OddEvenFill) ? 0 : 1e18;
        for (int k = 0; d0 > 0 && k < 81; k++) {
          const QPointF w(z.left() + (k % 9 + .5) / 9 * z.width(), z.top() + (k / 9 + .5) / 9 * z.height());
          const double d = std::hypot(w.x() - z.center().x(), w.y() - z.center().y()) + 1e-6;
          if (d < d0 && l.containsPoint(w, Qt::OddEvenFill)) d0 = d, q = w;
        }
        if (d0 > 1e17) continue;
      }
      if (!caja.contains(q)) continue;
      if (c.letrero) {
        const QString t = c.rotulos.value(i);
        const QFontMetricsF f(p.font());
        const double w = f.horizontalAdvance(t) + 8 * e, h = f.height();
        const QRectF z(q.x() - w / 2, q.y() - h / 2, w, h);
        bool choca = i < c.poligonos.size() && camino(c.poligonos[i], xy).boundingRect().width() < w * .8;
        for (auto& o : puestos) choca |= o.intersects(z);
        if (choca || !ver_.contains("rotulos")) continue;
        puestos << z;
        halo(p, q, t, c.color, osc ? QColor("#10211f") : QColor(255, 255, 255, 225), 3 * e);
        continue;
      }
      p.setPen(QPen(Qt::white, 1.4 * e));
      p.setBrush(c.color);
      p.drawPolygon(QPolygonF({q + QPointF(0, -7 * e), q + QPointF(6.5 * e, 5 * e), q + QPointF(-6.5 * e, 5 * e)}));
      if (i >= c.rotulos.size() || !ver_.contains("rotulos")) continue;
      const QFontMetricsF f(p.font());
      const QRectF z(q.x() - f.horizontalAdvance(c.rotulos[i]) / 2 - 2 * e, q.y() + 15 * e - f.height() / 2, f.horizontalAdvance(c.rotulos[i]) + 4 * e, f.height());
      bool choca = false;
      for (auto& o : puestos) choca |= o.intersects(z);
      if (choca) continue;
      puestos << z;
      halo(p, q + QPointF(0, 15 * e), c.rotulos[i], osc ? QColor("#f2f6f5") : QColor("#10211f"),
             osc ? QColor("#10211f") : Qt::white, 3 * e);
    }
  };
  for (auto& c : capas_) pinta(c, false);
  for (int paso = 0; paso < 2; paso++)  // la activa, encima
    for (auto& c : cu_) {
      const bool act = c.id == activa_ && modo_ != Salida;
      if (act != (paso == 1) || (!c.visible && !act)) continue;
      const Malla& m = *c.c->m;
      auto cel = [&](int i) { return a_px(m.x(i), m.y(i), v); };
      if (ver_.contains("limites"))
        for (auto& r : c.c->contorno) {
          auto l = camino(r, [&](auto& q) { return a_px(q.first, q.second, v); });
          if (!l.boundingRect().intersects(caja)) continue;
          p.setBrush(Qt::NoBrush);
          p.setPen(QPen(osc ? QColor(0, 0, 0, 150) : QColor(255, 255, 255, 200), (act ? 4.6 : 3.4) * e, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
          p.drawPolygon(l);
          p.setPen(QPen(act ? (osc ? QColor("#f2f6f5") : QColor("#10211f")) : c.color, (act ? 2.1 : 1.7) * e, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
          p.drawPolygon(l);
        }
      if (act && ver_.contains("red")) {
        const double mpp = r_->m->celda / v.k * e, minimo = mpp * mpp * 500 / 1e6;
        const QColor rio = osc ? QColor("#7db9ef") : QColor("#1f66b0");
        QVector<QPair<QPolygonF, double>> L;
        for (auto& r : c.c->red) {
          if (r.area_km2 < minimo && r.orden < 2) continue;
          auto l = camino(r.celdas, cel);
          if (!l.boundingRect().adjusted(-1, -1, 1, 1).intersects(caja)) continue;
          double g = (.6 + .62 * r.orden) * e;
          p.setPen(QPen(rio, g, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
          p.drawPolyline(l);
          if (r.orden > 1) L.push_back({l, g});
        }
        if (ver_.contains("cauce")) {
          auto l = camino(c.c->cauce, cel);
          p.setPen(QPen(QColor(255, 255, 255, osc ? 60 : 150), 5.4 * e, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
          p.drawPolyline(l);
          p.setPen(QPen(QColor("#0088cc"), 3 * e, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
          p.drawPolyline(l);
        }
        if (agua_.isActive())
          for (auto& [l, g] : L) {
            QPen q(QColor(235, 250, 255, 230), std::max(1.2 * e, g * .5), Qt::CustomDashLine, Qt::RoundCap);
            q.setDashPattern({1.5, 7});
            q.setDashOffset(fase_ / std::max(1.2, g * .5 / e) * 1.6);
            p.setPen(q);
            p.drawPolyline(l);
          }
      }
      if (act && T && frente_ < 0) {
        QFont f = p.font();
        f.setWeight(QFont::DemiBold);
        p.save();
        p.setFont(f);
        for (auto& [q, t] : T->rotulos) halo(p, a_px(q.x(), q.y(), v), t, QColor("#10211f"), QColor(255, 255, 255, 225), 3.5 * e);
        p.restore();
      }
      QPointF s = a_px(c.c->x, c.c->y, v);
      p.setPen(QPen(Qt::white, 1.8 * e));
      p.setBrush(act ? QColor("#c0392b") : c.color);
      p.drawEllipse(s, (act ? 6 : 4.5) * e, (act ? 6 : 4.5) * e);
      if (ver_.contains("rotulos") && cu_.size() > 1) {
        QFont f = p.font();
        f.setWeight(QFont::DemiBold);
        p.save();
        p.setFont(f);
        halo(p, a_px(c.letrero.x(), c.letrero.y(), v), c.nombre + "\n" + numero_es(c.c->area, 4) + " km²",
             osc ? QColor("#f2f6f5") : QColor("#10211f"), osc ? QColor(16, 33, 31, 210) : QColor(255, 255, 255, 215), 4 * e);
        p.restore();
      }
    }
  for (auto& c : capas_) pinta(c, true);
}
void Mapa::dibuja_espera(QPainter& p) const {
  if (espera_t_.isEmpty()) return;
  const auto& c = colores();
  p.setRenderHint(QPainter::Antialiasing);
  QFontMetricsF q(p.font());
  double w = std::max(260.0, q.horizontalAdvance(espera_t_) + 40);
  QRectF b((width() - w) / 2, 16, w, q.height() + 30);
  QColor pn = c.panel;
  pn.setAlpha(245);
  p.setPen(QPen(c.linea, 1));
  p.setBrush(pn);
  p.drawRoundedRect(b, 7, 7);
  p.setPen(c.tinta);
  p.drawText(b.adjusted(0, 7, 0, -16), Qt::AlignCenter, espera_t_);
  QRectF l(b.left() + 18, b.bottom() - 13, w - 36, 4);
  p.setPen(Qt::NoPen);
  p.setBrush(c.linea);
  p.drawRoundedRect(l, 2, 2);
  l.setWidth(l.width() * std::clamp(espera_a_, 0.0, 1.0));
  p.setBrush(c.acento);
  p.drawRoundedRect(l, 2, 2);
}
void Mapa::paintEvent(QPaintEvent*) {
  QPainter p(this);
  const auto& c = colores();
  if (!r_) {
    p.fillRect(rect(), c.fondo);
    dibuja_espera(p);
    return;
  }
  const double e = dpr();
  p.fillRect(rect(), tema_oscuro() ? QColor(17, 24, 23) : QColor(236, 240, 239));
  p.save();
  p.scale(1 / e, 1 / e);
  if (!fondo_.isNull()) {
    double s = v_.k / vf_.k;
    p.setRenderHint(QPainter::SmoothPixmapTransform, std::fabs(s - 1) > 1e-6 && !arrastra_);
    p.drawImage(QRectF((vf_.o - v_.o) * v_.k, QSizeF(fondo_.size()) * s), fondo_);
  }
  QFont f = font();
  f.setPixelSize(std::max(1, (int)std::lround(QFontInfo(font()).pixelSize() * e)));
  p.setFont(f);
  dibuja_capas(p, v_, e, tema_.get());
  p.restore();
  p.setRenderHint(QPainter::Antialiasing);
  if (iman_ >= 0 && modo_ == Salida) {
    const Malla& m = *r_->m;
    QPointF s = a_px(m.x(iman_), m.y(iman_), v_) / e;
    p.setPen(QPen(Qt::white, 3));
    p.setBrush(QColor("#c0392b"));
    p.drawEllipse(s, 7, 7);
    QString t = numero_es(f_->acum[iman_] * m.celda * m.celda / 1e6, 4) + " km²";
    QFontMetricsF q(p.font());
    QRectF b(s + QPointF(14, -q.height() - 10), QSizeF(q.horizontalAdvance(t) + 18, q.height() + 8));
    if (b.right() > width()) b.moveRight(s.x() - 14);
    if (b.top() < 0) b.moveTop(s.y() + 12);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(16, 33, 31, 235));
    p.drawRoundedRect(b, 5, 5);
    p.setPen(Qt::white);
    p.drawText(b, Qt::AlignCenter, t);
  }
  if (!l_.isEmpty()) {
    QPolygonF l;
    for (auto& q : l_) l << a_px(q.x(), q.y(), v_) / e;
    if (underMouse() && (modo_ == Medir || modo_ == Perfil)) l << raton_;
    p.setPen(QPen(Qt::white, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolyline(l);
    p.setPen(QPen(QColor("#c0392b"), 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolyline(l);
    p.setBrush(Qt::white);
    for (auto& q : l) p.drawEllipse(q, 4, 4);
  }
  if (!std::isnan(marca_.x())) {
    QPointF s = a_px(marca_.x(), marca_.y(), v_) / e;
    p.setPen(QPen(Qt::white, 3));
    p.setBrush(QColor("#1c62a8"));
    p.drawEllipse(s, 7, 7);
  }
  // Escala, norte, leyenda y créditos
  QColor pn = c.panel;
  pn.setAlpha(232);
  auto tarjeta = [&](QRectF b) {
    p.setPen(Qt::NoPen);
    p.setBrush(pn);
    p.drawRoundedRect(b, 6, 6);
  };
  QFontMetricsF q(p.font());
  tarjeta({12, height() - q.height() - 32, 172, q.height() + 20});
  dibuja_escala(p, {24, height() - 21.0}, r_->m->celda / v_.k * e, 120, c.tinta);
  tarjeta({width() - 46., height() - 62., 34, 50});
  dibuja_norte(p, {width() - 29., height() - 32.}, 13, c.tinta);
  Tematico alt;
  const Tematico* t = tema_.get();
  if (!t && ver_.contains("altitud") && modo_ != Salida) {
    alt.nombre = "Altitud";
    alt.unidad = "m";
    alt.rampa = Rampa::Altitud;
    auto* a = la_activa();
    alt.v0 = a ? a->c->zmin : r_->z0;
    alt.v1 = a ? a->c->zmax : r_->z1;
    t = &alt;
  }
  if (t) {
    QSizeF s = tam_leyenda(*t, q);
    QRectF b(194, height() - 12 - s.height() - 16, s.width() + 24, s.height() + 16);
    if (t->rampa == Rampa::Clases) b.moveBottomLeft({12, height() - q.height() - 40});
    if (b.left() < 60 && b.top() < 275) b.moveLeft(60);  // las herramientas del mapa ocupan esa esquina
    tarjeta(b);
    dibuja_leyenda(p, b.adjusted(12, 8, -12, -8), *t, c.tinta);
  }
  if (QString k = credito(); !k.isEmpty()) {
    QFont g = p.font();
    g.setPointSizeF(g.pointSizeF() * .8);
    p.setFont(g);
    QFontMetricsF z(g);
    QRectF b(width() - 52 - z.horizontalAdvance(k) - 12, height() - z.height() - 14, z.horizontalAdvance(k) + 10, z.height() + 4);
    tarjeta(b);
    p.setPen(c.tinta2);
    p.drawText(b, Qt::AlignCenter, k);
  }
  dibuja_espera(p);
  if (hasFocus() && focusPolicy() != Qt::NoFocus && property("teclado").toBool()) {
    p.setPen(QPen(c.acento, 2));
    p.setBrush(Qt::NoBrush);
    p.drawRect(rect().adjusted(1, 1, -1, -1));
  }
}
QImage Mapa::imagen(QSize t, double e, bool adornos, const QString& id) {
  Escena s = escena();
  if (auto* a = la_activa()) s.activa = a->c;
  s.rios = ver_.contains("rios") || cu_.isEmpty();
  Encuadre v = encuadre_de(id, t * e, .05);
  QImage im = pinta_fondo(s, v);
  QPainter p(&im);
  QFont f = font();
  f.setPixelSize(std::max(1, (int)std::lround(QFontInfo(font()).pixelSize() * e)));
  p.setFont(f);
  dibuja_capas(p, v, e, tema_.get());
  if (adornos) {
    QFontMetricsF q(f);
    QRectF b(12 * e, t.height() * e - q.height() - 32 * e, 172 * e, q.height() + 20 * e);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 225));
    p.drawRoundedRect(b, 6 * e, 6 * e);
    dibuja_escala(p, {24 * e, t.height() * e - 21 * e}, r_->m->celda / v.k, 120 * e, QColor("#15211f"));
    if (ver_.contains("altitud") || tema_) {
      Tematico alt;
      alt.nombre = "Altitud";
      alt.unidad = "m";
      alt.rampa = Rampa::Altitud;
      alt.v0 = s.activa ? s.activa->zmin : r_->z0;
      alt.v1 = s.activa ? s.activa->zmax : r_->z1;
      const Tematico& l = tema_ ? *tema_ : alt;
      p.save();
      p.scale(e, e);
      p.setFont(font());
      QSizeF k = tam_leyenda(l, QFontMetricsF(p.font()));
      QRectF c(194, t.height() - 12 - k.height() - 16, k.width() + 24, k.height() + 16);
      p.setPen(Qt::NoPen);
      p.setBrush(QColor(255, 255, 255, 225));
      p.drawRoundedRect(c, 6, 6);
      dibuja_leyenda(p, c.adjusted(12, 8, -12, -8), l, QColor("#15211f"));
      p.restore();
    }
  }
  p.end();
  im.setDevicePixelRatio(e);
  return im;
}
int Mapa::busca_cauce(QPointF l) const {
  if (!r_ || !f_) return -1;
  const Malla& m = *r_->m;
  QPointF q = a_mapa(l);
  int c = m.celda_en(q.x(), q.y());
  if (c < 0 || std::isnan(m.z[c])) return -1;
  const int R = std::clamp((int)std::ceil(9 * dpr() / v_.k), 1, 60);
  int mj = c;
  double mejor = -1;
  for (int y = std::max(0, c / m.nx - R); y <= std::min(m.ny - 1, c / m.nx + R); y++)
    for (int x = std::max(0, c % m.nx - R); x <= std::min(m.nx - 1, c % m.nx + R); x++) {
      double d = std::hypot(x - c % m.nx, y - c / m.nx) / R;
      if (d > 1) continue;
      int i = m.i(x, y);
      double a = f_->acum[i] * std::pow(1 - .65 * d, 2);  // cerca del ratón pesa más
      if (a > mejor) mejor = a, mj = i;
    }
  return mj;
}
void Mapa::wheelEvent(QWheelEvent* e) {
  if (!r_) return;
  QPointF c = e->position() * dpr(), q = c / v_.k + v_.o;
  fija_.clear();
  v_.k *= std::pow(1.0016, e->angleDelta().y());
  limita();
  v_.o = q - c / v_.k;
  limita();
  pide();
  update();
  emit movido();
}
void Mapa::mousePressEvent(QMouseEvent* e) {
  setFocus();
  ini_ = ant_ = e->pos();
  arrastra_ = false;
}
void Mapa::mouseMoveEvent(QMouseEvent* e) {
  if (!r_) return;
  raton_ = e->position();
  if (e->buttons() & (Qt::LeftButton | Qt::MiddleButton)) {
    if ((e->pos() - ini_).manhattanLength() > 5) arrastra_ = true;
    if (arrastra_) {
      setCursor(Qt::ClosedHandCursor);
      fija_.clear();
      v_.o -= QPointF(e->pos() - ant_) * dpr() / v_.k;
      limita();
      pide();
      update();
      emit movido();
    }
    ant_ = e->pos();
  } else if (modo_ == Salida) {
    int i = busca_cauce(raton_);
    if (i != iman_) {
      iman_ = i;
      update();
    }
  } else if (!l_.isEmpty())
    update();
  QPointF q = a_mapa(raton_);
  int i = r_->m->celda_en(q.x(), q.y());
  emit sobre(q.x(), q.y(), i < 0 ? NaN : (double)r_->m->z[i]);
}
void Mapa::mouseReleaseEvent(QMouseEvent* e) {
  setCursor(modo_ == Mover ? Qt::OpenHandCursor : Qt::CrossCursor);
  if (arrastra_) {
    arrastra_ = false;
    update();
    return;
  }
  if (!r_ || e->button() != Qt::LeftButton) return;
  QPointF q = a_mapa(e->position());
  if (modo_ == Salida) {
    int i = busca_cauce(e->position());
    if (i >= 0) emit salida(r_->m->x(i), r_->m->y(i));
  } else if (modo_ == Medir || modo_ == Perfil) {
    l_ << q;
    emit linea(l_, false);
    update();
  } else
    for (auto& c : cu_) {
      int i = c.c->m->celda_en(q.x(), q.y());
      if (c.visible && i >= 0 && c.c->dentro[i] && c.id != activa_) {
        emit elige(c.id);
        break;
      }
    }
}
void Mapa::mouseDoubleClickEvent(QMouseEvent* e) {
  if ((modo_ == Medir || modo_ == Perfil) && l_.size() > 1) {
    emit linea(l_, true);
    auto l = l_;
    modo(Mover);
    l_ = l;
    update();
  } else if (modo_ == Mover) {
    QPointF c = e->position() * dpr(), q = c / v_.k + v_.o;
    v_.k *= 2;
    limita();
    v_.o = q - c / v_.k;
    limita();
    pide();
    update();
    emit movido();
  }
}
void Mapa::leaveEvent(QEvent*) {
  iman_ = -1;
  update();
}
void Mapa::changeEvent(QEvent* e) {
  if (e->type() == QEvent::PaletteChange) retema();
  QWidget::changeEvent(e);
}
void Mapa::keyPressEvent(QKeyEvent* e) {
  double d = 60 * dpr() / v_.k;
  setProperty("teclado", true);
  if (e->key() >= Qt::Key_Left && e->key() <= Qt::Key_Down) fija_.clear();
  switch (e->key()) {
    case Qt::Key_Left: v_.o.rx() -= d; break;
    case Qt::Key_Right: v_.o.rx() += d; break;
    case Qt::Key_Up: v_.o.ry() -= d; break;
    case Qt::Key_Down: v_.o.ry() += d; break;
    case Qt::Key_Plus:
    case Qt::Key_Equal: acerca(1.3); return;
    case Qt::Key_Minus: acerca(1 / 1.3); return;
    case Qt::Key_Home: encuadra("activa"); return;
    case Qt::Key_Escape: modo(Mover); emit linea({}, true); return;
    case Qt::Key_Delete: emit borra(); return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
      if (r_ && modo_ == Salida) {
        int i = busca_cauce(QPointF(width() / 2.0, height() / 2.0));
        if (i >= 0) emit salida(r_->m->x(i), r_->m->y(i));
      }
      return;
    default: QWidget::keyPressEvent(e); return;
  }
  limita();
  pide();
  update();
  emit movido();
}
void Mapa::resizeEvent(QResizeEvent*) {
  QSize t = size() * dpr();
  if (!ajustada_ || v_.t.isEmpty() || !fija_.isEmpty()) {
    encuadra(fija_.isEmpty() ? "activa" : fija_);
    return;
  }
  v_.o += QPointF(v_.t.width() - t.width(), v_.t.height() - t.height()) / 2 / v_.k;
  v_.t = t;
  limita();
  pide();
}
}  // namespace ys
