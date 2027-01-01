#include "grafica.h"
#include <QApplication>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QDate>
#include <QFileDialog>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QSvgGenerator>
#include <cmath>
#include <numeric>
#include "tema.h"
namespace ys {
static QString qs(const json& j) { return j.is_string() ? QString::fromStdString(j.get<std::string>()) : QString(); }
QString numero_es(double v, int c) {
  if (!std::isfinite(v)) return "–";
  if (v == 0) return "0";
  double a = std::fabs(v);
  QString s;
  if (a >= 1e9 || a < 1e-4) {
    int e = (int)std::floor(std::log10(a));
    double m = v / std::pow(10, e);
    static const char16_t U[] = {0x2070, 0xB9, 0xB2, 0xB3, 0x2074, 0x2075, 0x2076, 0x2077, 0x2078, 0x2079};
    s = QString::number(m, 'g', c) + " × 10" + (e < 0 ? QString(QChar(0x207B)) : "");
    for (QChar q : QString::number(std::abs(e))) s += QChar(U[q.digitValue()]);
    return s.replace('-', QChar(0x2212));
  }
  int d = std::max(0, c - 1 - (int)std::floor(std::log10(a)));
  s = QString::number(v, 'f', std::min(d, 10));
  if (s.contains('.')) {
    while (s.endsWith('0')) s.chop(1);
    if (s.endsWith('.')) s.chop(1);
  }
  int p = s.indexOf('.');
  if (p < 0) p = s.size();
  int ini = s.startsWith('-');
  if (p - ini > 4)
    for (int i = p - 3; i > ini; i -= 3) s.insert(i, QChar(0x202F));
  return s.replace('-', QChar(0x2212));
}
Grafica::Grafica(QWidget* p) : QWidget(p) {
  setMouseTracking(true);
  setFocusPolicy(Qt::ClickFocus);
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  t_.setInterval(16);
  connect(&t_, &QTimer::timeout, this, [this] {
    prog_ = std::min(1.0, prog_ + paso_);
    if (prog_ >= 1) t_.stop();
    update();
  });
}
static double a_dias(double f) {  // aaaammdd → número de día
  int v = (int)f;
  QDate d(v / 10000, v / 100 % 100, v % 100);
  return d.isValid() ? (double)d.toJulianDay() : NaN;
}
void Grafica::pon(const json& g, const json& T, bool anima) {
  titulo_ = qs(g["titulo"]);
  std::string e = g.value("escala_x", "lineal");
  logy_ = e == "loglog" || e == "semilog" || g.value("escala_y", "") == std::string("log");
  escala_ = e == "log" || e == "loglog" ? 1 : e == "gumbel" ? 2 : e == "clases" ? 3 : e == "fecha" ? 4 : 0;
  rosa_ = e == "rosa";
  x_.clear();
  s_.clear();
  rotulos_.clear();
  ley_.clear();
  marcas_.clear();
  caja_.clear();
  ejeY_ = qs(g.value("eje_y", json("")));
  if (g.contains("marcas"))
    for (auto& q : g["marcas"]) {
      double a = q.contains("x") && q["x"].is_number() ? q["x"].get<double>() : NaN;
      if (escala_ == 4 && !std::isnan(a)) a = a_dias(a);
      marcas_.push_back({a, q.contains("y") && q["y"].is_number() ? q["y"].get<double>() : NaN, qs(q.value("texto", json("")))});
    }
  if (g.contains("caja"))
    for (auto& q : g["caja"]) caja_ << qs(q);
  sobre_ = -1;
  marca_ = NaN;
  z0_ = 0;
  z1_ = 1;
  const json* t = nullptr;
  for (auto& q : T)
    if (q["id"] == g["tabla"]) t = &q;
  if (!t) return;
  auto col = [&](const std::string& id) {
    for (size_t i = 0; i < (*t)["columnas"].size(); i++)
      if ((*t)["columnas"][i]["id"] == id) return (int)i;
    return 0;
  };
  int kx = col(g["x"]);
  ejeX_ = qs((*t)["columnas"][kx]["nombre"]);
  unidadX_ = qs((*t)["columnas"][kx]["unidad"]);
  entero_ = true;
  if (t->contains("rotulos"))
    for (auto& r : (*t)["rotulos"]) rotulos_ << qs(r);
  int n = 0;
  for (auto& f : (*t)["filas"]) {
    double v = f[kx].is_null() ? NaN : f[kx].get<double>();
    if (escala_ == 4) v = a_dias(v);
    if (v != std::floor(v)) entero_ = false;
    if (escala_ == 3 || rosa_) {
      if (rotulos_.size() <= n) rotulos_ << numero_es(v);
      v = n;
    }
    x_.push_back(v);
    n++;
  }
  std::map<std::string, int> C;
  for (auto& s : g["series"]) {
    S q;
    std::string id = s["columna"];
    int k = col(id);
    q.nombre = qs((*t)["columnas"][k]["nombre"]);
    q.unidad = qs((*t)["columnas"][k]["unidad"]);
    q.tipo = qs(s["tipo"]);
    q.arriba = s.value("eje_invertido", false);
    if (q.tipo.endsWith("2")) {
      q.abajo = true;
      q.tipo.chop(1);
    }
    for (auto& f : (*t)["filas"]) q.y.push_back(f[k].is_null() ? NaN : f[k].get<double>());
    bool banda = q.tipo.startsWith("banda");
    if (!C.count(id) && !banda) {
      int m = C.size();
      C[id] = m;
    }
    q.color = banda ? 0 : s.value("color", C[id]);
    q.medido = g["series"].size() > 1 && !q.arriba && !q.abajo && (q.nombre.startsWith("Observad") || q.nombre.startsWith("Medid") || q.nombre.startsWith("Datos"));
    s_.push_back(q);
  }
  static const QRegularExpression anios("^(T = |Q, |Q )?\\d+ años$");
  grados_ = s_.size() > 3 && std::all_of(s_.begin(), s_.end(), [](const S& q) { return anios.match(q.nombre).hasMatch(); }) ? (int)s_.size() : 0;
  if (grados_) {  // el periodo más corto lleva siempre el primer color
    auto num = [](const QString& n) { return n.section(' ', -2, -2).toDouble(); };
    for (auto& q : s_) q.color = std::count_if(s_.begin(), s_.end(), [&](const S& o) { return num(o.nombre) < num(q.nombre); });
  }
  if (!(escala_ == 3 || rosa_) && !std::is_sorted(x_.begin(), x_.end())) {  // de menor a mayor
    std::vector<size_t> o(x_.size());
    std::iota(o.begin(), o.end(), 0);
    std::stable_sort(o.begin(), o.end(), [&](size_t a, size_t b) { return x_[a] < x_[b]; });
    auto pasa = [&](std::vector<double>& v) {
      std::vector<double> w;
      for (size_t i : o) w.push_back(v[i]);
      v.swap(w);
    };
    pasa(x_);
    for (auto& q : s_) pasa(q.y);
  }
  setAccessibleName(titulo_);
  prog_ = 1;
  if (anima && isVisible() && QApplication::isEffectEnabled(Qt::UI_AnimateMenu)) {
    prog_ = 0;
    paso_ = .045;
    t_.start();
  }
  update();
}
void Grafica::sin_titulo(bool s) {
  sin_titulo_ = s;
  update();
}
void Grafica::reproduce() {
  prog_ = 0;
  paso_ = 16.0 / std::clamp<double>(x_.size() * 18.0, 2500, 9000);
  z0_ = 0;
  z1_ = 1;
  t_.start();
}
void Grafica::marca_x(double x) {
  marca_ = x;
  update();
}
double Grafica::fx(double v) const {
  return escala_ == 1 ? std::log10(v) : escala_ == 2 ? -std::log(-std::log(1 - 1 / v)) : v;
}
QString Grafica::texto_x(double v, bool largo) const {
  if (escala_ == 4) {
    static const char* const M[] = {"ene", "feb", "mar", "abr", "may", "jun", "jul", "ago", "set", "oct", "nov", "dic"};
    const QDate d = QDate::fromJulianDay((qint64)v);
    return (largo ? QString::number(d.day()) + " " : QString()) + M[d.month() - 1] + " " + QString::number(d.year());
  }
  if (escala_ == 3 || rosa_) return v >= 0 && v < rotulos_.size() ? rotulos_[(int)v] : QString();
  if (entero_ && !escala_ && v >= 1500 && v <= 2300) return QString::number((int)v);
  return numero_es(v);
}
static double paso_bonito(double r, int n) {
  if (!(r > 0)) return 1;
  double b = r / n, e = std::pow(10, std::floor(std::log10(b))), m = b / e;
  return (m < 1.5 ? 1 : m < 3 ? 2 : m < 7 ? 5 : 10) * e;
}
Grafica::Marco Grafica::marco(const QRectF& r, const QFontMetricsF& f) const {
  Marco m;
  double x0 = INF, x1 = -INF, y0 = INF, y1 = -INF, l1 = 0, c0 = INF, c1 = -INF, ymin = INF;
  bool barras = false, arriba = false, abajo = false, hay_barras = false;
  for (double v : x_)
    if (std::isfinite(fx(v))) x0 = std::min(x0, fx(v)), x1 = std::max(x1, fx(v));
  if (escala_ == 3) x0 = -.5, x1 = x_.size() - .5;
  for (auto& s : s_)
    if (s.tipo == "barras" && x_.size() > 1 && escala_ != 3) hay_barras = true;
  if (!(x1 > x0)) x0 -= 1, x1 += 1;
  bool puntos = false;
  for (auto& s : s_) puntos |= s.tipo == "puntos";
  if (hay_barras) {
    double w = (x1 - x0) / (x_.size() - 1) / 2;
    x0 -= w, x1 += w;
  } else if (puntos && escala_ != 3) {  // que ningún punto quede sobre el marco
    const double w = (x1 - x0) * .025;
    x0 -= w, x1 += w;
  }
  const double an0 = x1 - x0, v0 = x0 + z0_ * an0, v1 = x0 + z1_ * an0;
  for (auto& s : s_) {
    if (s.oculta) continue;
    if (s.arriba) arriba = true;
    else if (s.abajo) abajo = true;
    else barras |= s.tipo == "barras" || s.tipo == "area";
    for (size_t i = 0; i < x_.size(); i++) {
      double v = s.y[i], x = fx(x_[i]);
      if (!std::isfinite(v) || !(x >= v0 - 1e-9 && x <= v1 + 1e-9)) continue;
      if (s.arriba) l1 = std::max(l1, v);
      else if (s.abajo) c0 = std::min(c0, v), c1 = std::max(c1, v);
      else {
        y0 = std::min(y0, v), y1 = std::max(y1, v);
        if (v > 0) ymin = std::min(ymin, v);
      }
    }
  }
  if (!(y1 >= y0)) y0 = 0, y1 = 1;
  auto redondea = [](double& a, double& b, int n) {
    if (b <= a) b += std::max(1.0, std::fabs(b) * .1), a -= a ? std::fabs(a) * .1 : 0;
    double p = paso_bonito(b - a, n);
    a = std::floor(a / p + 1e-9) * p;
    b = std::ceil(b / p - 1e-9) * p;
  };
  double an = 0;
  m.ly = logy_ && std::isfinite(ymin) && y1 > 0;
  if (m.ly) {
    ymin = std::max(ymin, y1 * 1e-5);
    m.y0 = std::log10(ymin), m.y1 = std::log10(y1);
    const double g = std::max(.04 * (m.y1 - m.y0), .02);
    m.y0 -= g, m.y1 += g;
    if (m.y1 - m.y0 < .6) m.y0 = m.y1 - .6;
    for (int e = (int)std::ceil(m.y0); e <= m.y1; e++) an = std::max(an, f.horizontalAdvance(numero_es(std::pow(10, e))));
    an = std::max(an, f.horizontalAdvance("0.5"));
  } else {
    if (barras || (y0 > 0 && y0 < .4 * y1)) y0 = std::min(0.0, y0);
    redondea(y0, y1, 5);
    m.y0 = y0, m.y1 = y1;
    double p = paso_bonito(y1 - y0, 5);
    for (double v = y0; v <= y1 + p / 2; v += p) an = std::max(an, f.horizontalAdvance(numero_es(std::fabs(v) < p / 1e6 ? 0 : v)));
  }
  if (abajo && c1 >= c0) {
    if (c0 > 0 && c0 < .5 * c1) c0 = 0;
    redondea(c0, c1, 2);
  } else
    c0 = 0, c1 = 1;
  if (arriba) {
    const double p = paso_bonito(l1, 2);
    l1 = std::ceil(l1 / p - 1e-9) * p;
    an = std::max(an, f.horizontalAdvance(numero_es(l1, 3)));
  }
  if (abajo) an = std::max({an, f.horizontalAdvance(numero_es(c1, 4)), f.horizontalAdvance(numero_es(c0, 4))});
  const double h = f.height();
  // Leyenda: dentro si hay sitio; si no, encima en uno o más renglones
  double lw = 0, lx = 0;
  int n = 0, fl = 1;
  for (int i : leyenda()) {
    const double w = f.horizontalAdvance(nombre_ley(i)) + 38;
    if (lx + w > r.width() - an - 40 && lx > 0) lx = 0, fl++;
    lx += w, lw = std::max(lw, w), n++;
  }
  const double cab = sin_titulo_ ? h * .45 : h * 2.05;
  const double altoP = r.height() - cab - h * 2.7;
  m.dentro = n > 1 && n <= 5 && lw < .46 * (r.width() - an) && n * h * 1.25 < .36 * altoP && escala_ != 3;
  m.p = QRectF(r.left() + an + h * 1.15 + 16, r.top() + cab + (n > 1 && !m.dentro ? h * 1.15 * fl + 4 : 0), 0, 0);
  m.p.setRight(r.right() - 14);
  m.p.setBottom(r.bottom() - h * 2.55);
  if (arriba) {
    m.a = m.p;
    m.a.setHeight(m.p.height() * .22);
    m.p.setTop(m.a.bottom() + h * .55);
  }
  if (abajo) {
    m.b = m.p;
    m.b.setTop(m.p.bottom() - m.p.height() * .27);
    m.p.setBottom(m.b.top() - h * .6);
  }
  m.x0 = v0, m.x1 = v1, m.c0 = c0, m.c1 = c1;
  m.l1 = l1 > 0 ? l1 : 1;
  return m;
}
std::vector<int> Grafica::leyenda() const {
  std::vector<int> L;
  bool banda = false;
  for (size_t i = 0; i < s_.size(); i++) {
    if (s_[i].abajo) continue;
    if (s_[i].tipo.startsWith("banda")) {
      if (!banda) L.push_back(i);
      banda = true;
      continue;
    }
    bool ya = false;
    for (int q : L) ya |= s_[q].nombre == s_[i].nombre;
    if (!ya) L.push_back(i);
  }
  return L;
}
QString Grafica::nombre_ley(int i) const { return s_[i].tipo.startsWith("banda") ? QString("Banda") : s_[i].nombre; }
static QRectF caja_en(const QRectF& p, QSizeF t, int e) {  // 0 arriba izq., 1 arriba der., 2 abajo izq., 3 abajo der.
  const double g = 9;
  return QRectF(QPointF(e % 2 ? p.right() - g - t.width() : p.left() + g, e < 2 ? p.top() + g : p.bottom() - g - t.height()), t);
}
void Grafica::dibuja_rosa(QPainter& p, const QRectF& r, bool imp) const {
  const Colores& c = colores();
  QColor ti = imp ? QColor("#15211f") : c.tinta, t2 = imp ? QColor("#4d5c5a") : c.tinta2, li = imp ? QColor("#d5dcdb") : c.linea;
  QFontMetricsF f(p.font(), p.device());
  const double h = f.height(), R = std::min(r.width() / 2 - 3.2 * h, (r.height() - 3.2 * h) / 2 - 1.3 * h);
  const QPointF o(r.center().x(), r.top() + 3 * h + R + .4 * h);
  if (s_.empty() || R < 10) return;
  const int n = std::min<int>(8, x_.size());
  double mx = 0;
  for (int i = 0; i < n; i++) mx = std::max(mx, s_[0].y[i]);
  double q = paso_bonito(mx, 3);
  mx = std::ceil(mx / q) * q;
  p.setBrush(Qt::NoBrush);
  for (double v = q; v <= mx + q / 2; v += q) {
    p.setPen(QPen(li, 1));
    p.drawEllipse(o, R * v / mx, R * v / mx);
    p.setPen(t2);
    p.drawText(o + QPointF(4, -R * v / mx - 2), numero_es(v) + " " + s_[0].unidad);
  }
  static const char* N[8] = {"N", "NE", "E", "SE", "S", "SO", "O", "NO"};
  for (int i = 0; i < n; i++) {
    double a = i * 45.0, e = R * s_[0].y[i] / mx * prog_;
    QRectF b(o.x() - e, o.y() - e, 2 * e, 2 * e);
    QColor k = imp ? QColor("#0072b5") : c.series[0];
    k.setAlpha(i == sobre_ ? 255 : 190);
    p.setPen(QPen(imp ? QColor(Qt::white) : c.lienzo, 1.5));
    p.setBrush(k);
    p.drawPie(b, (int)((90 - a - 20) * 16), 40 * 16);
    p.setPen(ti);
    double g = a * 3.14159265 / 180;
    p.drawText(QRectF(o.x() + std::sin(g) * (R + h) - 30, o.y() - std::cos(g) * (R + h) - h / 2, 60, h), Qt::AlignCenter, N[i]);
  }
}
bool Grafica::echadas(const QRectF& r, const QFontMetricsF& f) const {
  if (escala_ != 3 || s_.size() != 1 || s_[0].tipo != "barras" || x_.size() < 3) return false;
  double w = 0;
  for (auto& t : rotulos_) w = std::max(w, f.horizontalAdvance(t));
  return w + 8 > (r.width() - 60) / x_.size();
}
void Grafica::dibuja_echadas(QPainter& p, const QRectF& r, bool imp) const {
  const Colores& c = colores();
  const QColor ti = imp ? QColor("#15211f") : c.tinta, t2 = imp ? QColor("#4d5c5a") : c.tinta2, li = imp ? QColor("#d5dcdb") : c.linea;
  QFontMetricsF f(p.font(), p.device());
  const double h = f.height();
  const S& s = s_[0];
  double an = 0, mx = 0;
  for (auto& t : rotulos_) an = std::max(an, f.horizontalAdvance(t));
  an = std::min(an, r.width() * .42);
  for (double v : s.y)
    if (std::isfinite(v)) mx = std::max(mx, v);
  if (mx <= 0) return;
  QRectF q(r.left() + 12 + an + 10, r.top() + h * (sin_titulo_ ? 1.6 : 2.9), 0, 0);
  q.setRight(r.right() - 14 - f.horizontalAdvance("00 000"));
  q.setBottom(r.bottom() - 8);
  p.setPen(t2);
  p.drawText(QPointF(q.left(), q.top() - .45 * h), s.nombre + (s.unidad.isEmpty() ? "" : " (" + s.unidad + ")"));
  const double paso = q.height() / x_.size(), g = std::min(paso * .66, 24.0);
  p.setPen(QPen(li, 1));
  p.drawLine(q.topLeft(), q.bottomLeft());
  for (size_t i = 0; i < x_.size(); i++) {
    const double y = q.top() + (i + .5) * paso, w = std::isfinite(s.y[i]) ? q.width() * s.y[i] / mx * (imp ? 1 : prog_) : 0;
    p.setPen(ti);
    p.drawText(QRectF(r.left() + 12, y - h / 2, an, h), Qt::AlignRight | Qt::AlignVCenter, f.elidedText(rotulos_.value(i), Qt::ElideRight, an));
    p.setPen(Qt::NoPen);
    p.setBrush(imp ? QColor("#0072b5") : c.series[0]);
    if (w > 0) p.drawRoundedRect(QRectF(q.left(), y - g / 2, w, g), 2.5, 2.5);
    p.setPen(t2);
    p.drawText(QPointF(q.left() + w + 6, y + f.ascent() - h / 2), std::isfinite(s.y[i]) ? numero_es(s.y[i], 4) : "–");
  }
}
void Grafica::dibuja(QPainter& p, const QRectF& r, bool imp) const {
  static const QVector<QColor> SI{"#0072b5", "#d2691e", "#159a80", "#8a4fbf", "#b98a00", "#c23b6b", "#5b7a99"};
  const Colores& c = colores();
  const QColor lz = imp ? QColor(Qt::white) : c.lienzo, ti = imp ? QColor("#15211f") : c.tinta, t2 = imp ? QColor("#3f4d4b") : c.tinta2,
               li = imp ? QColor("#e1e7e6") : tema_oscuro() ? QColor("#26322f") : QColor("#e6ebea"), eje = imp ? QColor("#4b5a58") : tema_oscuro() ? QColor("#7d8d89") : QColor("#5a6b68"), ll = imp ? QColor("#8cc4e6") : c.lluvia;
  auto cs = [&](int i) {
    if (grados_ > 3) {
      static const QColor A[] = {"#d98e04", "#4c9f38", "#12908e", "#1f66b0", "#5a2d91"}, B[] = {"#f2c14e", "#7fcf7a", "#4fc9c4", "#74acf2", "#bd9cf2"};
      const double u = 4.0 * std::clamp(i, 0, grados_ - 1) / (grados_ - 1);
      const int k = std::min(3, (int)u);
      const QColor *P = !imp && tema_oscuro() ? B : A, &a = P[k], &b = P[k + 1];
      const double f = u - k;
      return QColor(a.red() + f * (b.red() - a.red()), a.green() + f * (b.green() - a.green()), a.blue() + f * (b.blue() - a.blue()));
    }
    return imp ? SI[i % SI.size()] : c.series[i % c.series.size()];
  };
  const double prog = imp ? 1 : prog_;
  p.setRenderHint(QPainter::Antialiasing);
  p.fillRect(r, lz);
  QFont fn = p.font(), fb = fn;
  fb.setWeight(QFont::DemiBold);
  QFontMetricsF f(fn, p.device());
  const double h = f.height();
  if (!sin_titulo_) {
    p.setPen(ti);
    p.setFont(fb);
    p.drawText(QRectF(r.left() + 12, r.top() + 6, r.width() - 24, h * 1.2), Qt::AlignLeft | Qt::AlignVCenter, QFontMetricsF(fb, p.device()).elidedText(titulo_, Qt::ElideRight, r.width() - 56));
    p.setFont(fn);
  }
  if (x_.empty() || s_.empty()) return;
  if (rosa_) {
    dibuja_rosa(p, r, imp);
    return;
  }
  if (echadas(r, f)) {
    ley_.clear();
    dibuja_echadas(p, r, imp);
    return;
  }
  const Marco m = marco(r, f);
  ult_ = m;
  auto X = [&](double v) { return m.p.left() + (fx(v) - m.x0) / (m.x1 - m.x0) * m.p.width(); };
  auto Y = [&](double v) { return m.p.bottom() - ((m.ly ? std::log10(std::max(v, 1e-300)) : v) - m.y0) / (m.y1 - m.y0) * m.p.height(); };
  auto Y2 = [&](double v) { return m.b.bottom() - (v - m.c0) / (m.c1 - m.c0) * m.b.height(); };
  auto color = [&](const S& s) {
    if (s.arriba && s.tipo == "barras" && s.color == 0) return ll;
    if (s.medido || s.tipo == "guia") return ti;
    return cs(s.color);
  };
  const auto L = leyenda();
  // Rejilla y marcas de los ejes
  auto marcas_y = [&](const QRectF& q, auto YY, const std::vector<double>& T, const std::vector<double>& M) {
    for (double v : T) {
      const double y = YY(v);
      if (y > q.top() + 1 && y < q.bottom() - 1) {
        p.setPen(QPen(li, 1));
        p.drawLine(QPointF(q.left(), y), QPointF(q.right(), y));
      }
      p.setPen(t2);
      p.drawText(QRectF(r.left(), y - h / 2, q.left() - r.left() - 7, h), Qt::AlignRight | Qt::AlignVCenter, numero_es(v));
    }
    p.setPen(QPen(eje, 1));
    for (double v : T)
      for (double s : {q.left(), q.right()}) p.drawLine(QPointF(s, YY(v)), QPointF(s + (s == q.left() ? 5 : -5), YY(v)));
    for (double v : M)
      if (double y = YY(v); y > q.top() && y < q.bottom())
        for (double s : {q.left(), q.right()}) p.drawLine(QPointF(s, y), QPointF(s + (s == q.left() ? 3 : -3), y));
  };
  auto subdivide = [](double a, double b, double p) {
    std::vector<double> T, M;
    const double e = std::pow(10, std::floor(std::log10(p) + 1e-9)), k = p / e;
    const double q = k > 1.5 && k < 3 ? p / 4 : p / 5;
    for (double v = a; v <= b + p / 1e6; v += p) T.push_back(std::fabs(v) < p / 1e6 ? 0 : v);
    for (double v = a; v <= b; v += q) M.push_back(v);
    return std::pair{T, M};
  };
  std::vector<double> TY, MY;
  if (m.ly) {
    for (int e = (int)std::floor(m.y0); e <= m.y1; e++)
      for (int k = 1; k < 10; k++) {
        const double v = k * std::pow(10, e), g = std::log10(v);
        if (g < m.y0 || g > m.y1) continue;
        (k == 1 || (m.y1 - m.y0 < 1.6 && (k == 2 || k == 5)) ? TY : MY).push_back(v);
      }
  } else
    std::tie(TY, MY) = subdivide(m.y0, m.y1, paso_bonito(m.y1 - m.y0, 5));
  marcas_y(m.p, Y, TY, MY);
  std::vector<double> tx, mx;
  if (escala_ == 3)
    tx = x_;
  else if (escala_ == 2)
    tx = {1.01, 1.1, 1.5, 2, 5, 10, 25, 50, 100, 200, 500, 1000, 2000, 5000, 10000};
  else if (escala_ == 1) {
    for (int e = (int)std::floor(m.x0) - 1; e <= m.x1 + 1; e++)
      for (int k = 1; k < 10; k++) (k == 1 || k == 2 || k == 5 ? tx : mx).push_back(k * std::pow(10, e));
  } else if (escala_ == 4) {
    double meses = (m.x1 - m.x0) / 30.44, q = meses / std::max(3.0, m.p.width() / 95);
    int e = 1;
    for (int k : {1, 2, 3, 6, 12, 24, 60, 120, 240}) {
      e = k;
      if (k >= q) break;
    }
    QDate d = QDate::fromJulianDay((qint64)m.x0);
    int k = (d.year() * 12 + d.month() - 1) / e * e;
    for (int i = 0; i < 400; i++, k += e) {
      double v = QDate(k / 12, k % 12 + 1, 1).toJulianDay();
      if (v > m.x1) break;
      tx.push_back(v);
    }
    if (e >= 12)
      for (int y = d.year(); y < d.year() + 400; y++) {
        double v = QDate(y, 1, 1).toJulianDay();
        if (v > m.x1) break;
        mx.push_back(v);
      }
  } else {
    double q = paso_bonito(m.x1 - m.x0, std::max(3, (int)(m.p.width() / 85)));
    if (entero_) q = std::max(1.0, std::round(q));
    if (unidadX_ == "h" && m.x1 - m.x0 > 10)
      for (double k : {1., 2., 3., 6., 12., 24., 48.})
        if (k >= q * .8) {
          q = k;
          break;
        }
    std::tie(tx, mx) = subdivide(std::ceil(m.x0 / q - 1e-9) * q - q, m.x1, q);
    if (entero_ && q < 5) mx.clear();
  }
  const QRectF ultimo = m.b.isNull() ? m.p : m.b;
  QVector<QRectF> marcos;
  if (!m.a.isNull()) marcos << m.a;
  marcos << m.p;
  if (!m.b.isNull()) marcos << m.b;
  const bool anual = escala_ == 4 && (m.x1 - m.x0) > 365 * 5;
  double ult = -1e9;
  const double hueco = escala_ == 3 ? m.p.width() / std::max<size_t>(1, x_.size()) - 6 : 1e9;
  for (double v : mx) {
    const double a = X(v);
    if (!std::isfinite(a) || a <= m.p.left() || a >= m.p.right()) continue;
    p.setPen(QPen(eje, 1));
    for (auto& q : marcos) p.drawLine(QPointF(a, q.bottom()), QPointF(a, q.bottom() - 3)), p.drawLine(QPointF(a, q.top()), QPointF(a, q.top() + 3));
  }
  for (double v : tx) {
    double a = X(v);
    if (!std::isfinite(a) || a < m.p.left() - 1 || a > m.p.right() + 1) continue;
    if (escala_ != 3)
      for (auto& q : marcos) {
        p.setPen(QPen(li, 1));
        p.drawLine(QPointF(a, q.top()), QPointF(a, q.bottom()));
      }
    p.setPen(QPen(eje, 1));
    if (escala_ != 3)
      for (auto& q : marcos) p.drawLine(QPointF(a, q.bottom()), QPointF(a, q.bottom() - 5)), p.drawLine(QPointF(a, q.top()), QPointF(a, q.top() + 5));
    QString s = anual ? QDate::fromJulianDay((qint64)v).toString("yyyy") : texto_x(v);
    if (escala_ == 3) {
      s = s.section(',', 0, 0);
      s = f.elidedText(s, Qt::ElideRight, std::max(hueco, 24.0));
    }
    double w = f.horizontalAdvance(s);
    if (a - w / 2 < ult + (escala_ == 3 ? 3 : 8)) continue;
    p.setPen(t2);
    p.drawText(QPointF(std::clamp(a - w / 2, r.left() + 2, r.right() - w - 2), ultimo.bottom() + 5 + f.ascent()), s);
    ult = a + w / 2;
  }
  // Nombres de los ejes, con la unidad entre paréntesis
  auto con_unidad = [](const QString& n, const QString& u) { return u.isEmpty() ? n : n + " (" + u + ")"; };
  p.setPen(ti);
  p.drawText(QRectF(m.p.left(), ultimo.bottom() + 7 + h, m.p.width(), h * 1.2), Qt::AlignCenter, f.elidedText(con_unidad(escala_ == 4 && anual ? QString("Año") : ejeX_, unidadX_), Qt::ElideRight, m.p.width()));
  auto lado = [&](const QRectF& q, const QString& n, const QString& u) {
    const double al = q.height() + (marcos.size() > 1 ? 6 : 40);
    QString t = con_unidad(n, u);
    if (f.horizontalAdvance(t) > al && !u.isEmpty()) t = f.horizontalAdvance(n.section(' ', 0, 0) + " (" + u + ")") <= al ? n.section(' ', 0, 0) + " (" + u + ")" : u;
    p.save();
    p.setPen(ti);
    p.translate(r.left() + 5 + h / 2, q.center().y());
    p.rotate(-90);
    p.drawText(QRectF(-al / 2 - 20, -h / 2, al + 40, h), Qt::AlignCenter, f.elidedText(t, Qt::ElideRight, al + 20));
    p.restore();
  };
  QString ny, uy;
  int nb = 0, ns = 0;
  for (auto& s : s_)
    if (!s.tipo.startsWith("banda") && !s.arriba && !s.abajo) {
      if (!ns++) ny = s.nombre, uy = s.unidad;
      nb += s.tipo == "barras" && !s.oculta;
    }
  if (ns > 1) ny = ejeY_.isEmpty() ? (uy == "m³/s" ? "Caudal" : uy == "mm" ? "Lámina" : uy == "°C" ? "Temperatura" : uy == "m" ? "Altura" : "") : ejeY_;
  else if (!ejeY_.isEmpty()) ny = ejeY_;
  ny.isEmpty() ? lado(m.p, uy, "") : lado(m.p, ny, uy);
  double paso = 30;
  if (escala_ == 3)
    paso = m.p.width() / x_.size() * .78;
  else if (x_.size() > 1)
    paso = std::fabs(X(x_[1]) - X(x_[0]));
  const double corte = m.p.left() + prog * (m.p.width() + 4);
  // Lluvia, colgada de arriba
  if (!m.a.isNull()) {
    QString na = "Lluvia", ua = "mm";
    int cuantas = 0;
    for (auto& s : s_)
      if (s.arriba) cuantas++, na = s.nombre, ua = s.unidad;
    lado(m.a, cuantas > 1 ? "Lluvia" : na, ua);
    p.setPen(t2);
    p.drawText(QRectF(r.left(), m.a.bottom() - h * .8, m.a.left() - r.left() - 7, h), Qt::AlignRight | Qt::AlignVCenter, numero_es(m.l1, 3));
    p.drawText(QRectF(r.left(), m.a.top() - h * .3, m.a.left() - r.left() - 7, h), Qt::AlignRight | Qt::AlignVCenter, "0");
    p.save();
    p.setClipRect(QRectF(m.a.left(), m.a.top(), corte - m.a.left(), m.a.height() + 1));
    int na2 = 0, ka = 0;
    for (auto& s : s_) na2 += s.arriba && !s.oculta;
    std::vector<double> pila(x_.size(), 0);  // si hay varias, una encima de otra
    for (auto& s : s_)
      if (s.arriba && !s.oculta) {
        for (size_t i = 0; i < x_.size(); i++)
          if (std::isfinite(s.y[i]) && s.y[i] > 0) {
            double w = std::max(1.0, paso - (paso > 4 ? 1.5 : 0));
            p.fillRect(QRectF(X(x_[i]) - w / 2, m.a.top() + (na2 > 1 ? 0 : pila[i]), w, s.y[i] / m.l1 * m.a.height()), ka ? cs(s.color) : color(s));
          }
        ka++;
      }
    p.restore();
  }
  // Una línea larga se dibuja con el mínimo y el máximo de cada píxel: no se pierde ningún pico
  auto traza = [&](const S& s, auto Yy, const QRectF& z) {
    std::vector<QPolygonF> t(1);
    double px = -1e9, mn = 0, mxx = 0, pri = 0, ulti = 0;
    int n = 0;
    auto suelta = [&] {
      if (!n) return;
      t.back() << QPointF(px, pri);
      if (n > 2) t.back() << QPointF(px, mn) << QPointF(px, mxx);
      if (n > 1) t.back() << QPointF(px, ulti);
      n = 0;
    };
    for (size_t i = 0; i < x_.size(); i++) {
      double a = X(x_[i]);
      if (!std::isfinite(s.y[i]) || !std::isfinite(a) || (m.ly && s.y[i] <= 0)) {
        if (s.tipo == "guia") continue;
        // En una curva de frecuencia la tabla alterna filas de la curva, de la banda y de los datos: no es un corte
        if (escala_ == 1 || escala_ == 2) continue;
        suelta();
        if (!t.back().isEmpty()) t.push_back({});
        continue;
      }
      if (a < z.left() - 60 || a > z.right() + 60) continue;
      double b = Yy(s.y[i]);
      if (n && a - px < .6) {
        mn = std::min(mn, b), mxx = std::max(mxx, b), ulti = b, n++;
        continue;
      }
      suelta();
      if (s.tipo == "escalon" && !t.back().isEmpty()) t.back() << QPointF(a, t.back().last().y());
      px = a, pri = mn = mxx = ulti = b, n = 1;
    }
    suelta();
    return t;
  };
  auto serie = [&](const S& s, auto Yy, const QRectF& z, double base, int& kb) {
    const QColor k = color(s);
    if (s.tipo == "barras") {
      double w = std::max(1.0, (paso - (paso > 5 ? 2 : 0)) / std::max(1, s.abajo ? 1 : nb)), y0 = Yy(base);
      p.setPen(Qt::NoPen);
      for (size_t i = 0; i < x_.size(); i++)
        if (std::isfinite(s.y[i])) {
          double y = y0 + (Yy(s.y[i]) - y0) * (escala_ == 3 ? prog : 1);
          double x = X(x_[i]) - (s.abajo ? w / 2 : w * nb / 2 - kb * w);
          QRectF b(x + (nb > 1 ? .5 : 0), std::min(y, y0), w - (nb > 1 ? 1 : 0), std::fabs(y0 - y));
          QColor u = k;
          if ((int)i == sobre_) u = u.lighter(118);
          p.fillRect(b, u);
        }
      if (!s.abajo) kb++;
      return;
    }
    if (s.tipo == "puntos") {
      int n = 0;
      for (double v : s.y) n += std::isfinite(v);
      const double q = n > 600 ? 1.8 : n > 120 ? 2.6 : 3.8;
      QColor rel = n > 120 ? k : lz;
      if (n > 120) rel.setAlpha(60);
      p.setPen(QPen(k, n > 600 ? .9 : 1.5));
      p.setBrush(rel);
      for (size_t i = 0; i < x_.size(); i++)
        if (std::isfinite(s.y[i]) && std::isfinite(X(x_[i])) && !(m.ly && s.y[i] <= 0)) p.drawEllipse(QPointF(X(x_[i]), Yy(s.y[i])), q, q);
      p.setBrush(Qt::NoBrush);
      return;
    }
    auto t = traza(s, Yy, z);
    if (s.tipo == "area")
      for (auto& l : t) {
        if (l.size() < 2) continue;
        QPolygonF q = l;
        q << QPointF(l.last().x(), z.bottom()) << QPointF(l.first().x(), z.bottom());
        QColor a = k;
        a.setAlpha(34);
        p.setPen(Qt::NoPen);
        p.setBrush(a);
        p.drawPolygon(q);
      }
    p.setBrush(Qt::NoBrush);
    if (s.tipo == "guia")
      p.setPen(QPen(k, 1.2, Qt::DashLine));
    else
      p.setPen(QPen(k, x_.size() > 2500 ? 1.15 : 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    for (auto& l : t) p.drawPolyline(l);
    if (x_.size() <= 14 && escala_ != 4 && s.tipo != "guia") {  // pocos valores: se ve cada uno
      p.setBrush(lz);
      p.setPen(QPen(k, 1.5));
      for (auto& l : t)
        for (auto& q : l) s.color % 2 ? p.drawRect(QRectF(q.x() - 3, q.y() - 3, 6, 6)) : p.drawEllipse(q, 3.3, 3.3);
      p.setBrush(Qt::NoBrush);
    }
  };
  p.save();
  p.setClipRect(QRectF(m.p.left() - 1, m.p.top() - 1, corte - m.p.left() + (prog < 1 ? 0 : 2), m.p.height() + 2));
  const S *bi = nullptr, *bs = nullptr;
  for (auto& s : s_) {
    if (s.tipo == "banda_inf") bi = &s;
    if (s.tipo == "banda_sup") bs = &s;
  }
  if (bi && bs && !bi->oculta) {
    QColor k = cs(0);
    k.setAlpha(escala_ == 3 ? 150 : 52);
    p.setPen(Qt::NoPen);
    p.setBrush(k);
    if (escala_ == 3) {  // intervalos de una barra por clase
      for (size_t i = 0; i < x_.size(); i++)
        if (std::isfinite(bi->y[i]) && std::isfinite(bs->y[i])) p.drawRect(QRectF(X(x_[i]) - 4, Y(bs->y[i]), 8, Y(bi->y[i]) - Y(bs->y[i])));
    } else {
      QPolygonF a, b;
      for (size_t i = 0; i < x_.size(); i++)
        if (std::isfinite(bi->y[i]) && std::isfinite(bs->y[i])) {
          a << QPointF(X(x_[i]), Y(bi->y[i]));
          b.prepend(QPointF(X(x_[i]), Y(bs->y[i])));
        }
      p.drawPolygon(a + b);
    }
    p.setBrush(Qt::NoBrush);
  }
  int kb = 0;
  for (int capa = 0; capa < 3; capa++)
    for (auto& s : s_) {
      int q = s.tipo == "puntos" ? 2 : s.tipo == "barras" || s.tipo == "area" ? 0 : 1;
      if (q == capa && !s.arriba && !s.abajo && !s.oculta && !s.tipo.startsWith("banda")) serie(s, Y, m.p, m.ly ? std::pow(10, m.y0) : std::max(0.0, m.y0), kb);
    }
  p.restore();
  if (!m.b.isNull()) {
    marcas_y(m.b, Y2, {m.c0, (m.c0 + m.c1) / 2, m.c1}, {});
    p.save();
    int kk = 0;
    for (auto& s : s_)
      if (s.abajo) {
        if (!kk) lado(m.b, s.nombre, s.unidad);
        kk = 1;
        p.setClipRect(QRectF(m.b.left(), m.b.top(), corte - m.b.left(), m.b.height()));
        int z = 0;
        serie(s, Y2, m.b, std::max(0.0, m.c0), z);
        p.setClipping(false);
      }
    p.restore();
  }
  // Señales del estudio: el pico, un valor elegido, un corte
  QVector<QRectF> ocupado;
  if (prog >= 1)
    for (auto& q : marcas_) {
      p.setPen(QPen(ti, 1, Qt::DashLine));
      const double a = std::isnan(q.x) ? NaN : X(q.x), b = std::isnan(q.y) ? NaN : Y(q.y);
      if (std::isfinite(a) && a > m.p.left() && a < m.p.right()) p.drawLine(QPointF(a, std::isfinite(b) ? b : m.p.top()), QPointF(a, m.p.bottom()));
      if (std::isfinite(b) && b > m.p.top() && b < m.p.bottom()) p.drawLine(QPointF(m.p.left(), b), QPointF(std::isfinite(a) ? a : m.p.right(), b));
      if (std::isfinite(a) && std::isfinite(b)) {
        p.setPen(QPen(lz, 1.4));
        p.setBrush(imp ? QColor("#c0392b") : c.error);
        p.drawEllipse(QPointF(a, b), 4, 4);
        p.setBrush(Qt::NoBrush);
      }
      if (!q.t.isEmpty()) {
        // A la derecha del punto, o a la izquierda; si no cabe en ninguna, en dos líneas
        QStringList l{q.t};
        auto ancho = [&] {
          double w = 0;
          for (auto& t : l) w = std::max<double>(w, f.horizontalAdvance(t));
          return w;
        };
        double w = ancho();
        const bool pa = std::isfinite(a);
        const double x0 = pa ? a + 8 : m.p.left() + 10, x1 = pa ? a - 8 : m.p.right() - 4;
        if (x0 + w > m.p.right() - 4 && x1 - w < m.p.left() + 4) l = q.t.split(", "), w = ancho();
        double x = x0, y = std::isfinite(b) ? b - 5 : m.p.top() + f.ascent() + 4;
        if (x + w > m.p.right() - 4) x = x1 - w;
        x = std::max(x, m.p.left() + 4);
        if (y - f.ascent() < m.p.top() + 2) y = m.p.top() + 2 + f.ascent();
        p.setPen(Qt::NoPen);
        QColor fo = lz;
        fo.setAlpha(215);
        p.setBrush(fo);
        const QRectF z(x - 2, y - f.ascent(), w + 4, h * l.size());
        p.drawRect(z);
        ocupado << z;
        if (pa && std::isfinite(b)) ocupado << QRectF(a - 6, b - 6, 12, 12);
        p.setBrush(Qt::NoBrush);
        p.setPen(ti);
        for (int k = 0; k < l.size(); k++) p.drawText(QPointF(x, y + k * h), l[k]);
      }
    }
  p.setBrush(Qt::NoBrush);
  p.setPen(QPen(eje, 1.1));
  for (auto& q : marcos) p.drawRect(q);
  // Leyenda: cada nombre prende y apaga su serie
  ley_.clear();
  auto muestra = [&](int i, double x, double y) {
    auto& s = s_[i];
    const bool ba = s.tipo.startsWith("banda");
    QColor k = ba ? cs(0) : color(s);
    if (s.oculta) k = li.darker(115);
    if (ba) k.setAlpha(90);
    if (s.tipo == "barras" || s.tipo == "area" || ba)
      p.fillRect(QRectF(x, y + h * .22, 18, h * .56), k);
    else if (s.tipo == "puntos") {
      p.setPen(QPen(k, 1.5));
      p.setBrush(lz);
      p.drawEllipse(QPointF(x + 9, y + h / 2), 3.6, 3.6);
      p.setBrush(Qt::NoBrush);
    } else {
      p.setPen(QPen(k, s.tipo == "guia" ? 1.3 : 2, s.tipo == "guia" ? Qt::DashLine : Qt::SolidLine, Qt::FlatCap));
      p.drawLine(QPointF(x, y + h / 2), QPointF(x + 18, y + h / 2));
    }
    p.setPen(s.oculta ? t2 : ti);
    p.drawText(QPointF(x + 24, y + f.ascent()), nombre_ley(i));
  };
  // Dónde estorba menos: se cuentan los trozos de curva y los rótulos que caen en cada lugar
  auto lugar = [&](const QVector<QRectF>& C) {
    QRectF mejor = C[0];
    double n0 = 1e18;
    for (int e = 0; e < C.size(); e++) {
      const QRectF b = C[e].adjusted(-5, -5, 5, 5);
      if (b.bottom() > m.p.bottom() + 6) continue;
      double n = .4 * e;
      for (auto& o : ocupado)
        if (b.intersects(o)) n += 400;
      for (auto& s : s_) {
        if (s.arriba || s.abajo || s.oculta) continue;
        QPointF u;
        bool hay = false;
        const size_t salto = std::max<size_t>(1, x_.size() / 700);
        for (size_t i = 0; i < x_.size(); i += salto) {
          if (!std::isfinite(s.y[i])) continue;
          const QPointF q(X(x_[i]), Y(s.y[i]));
          const int k = s.tipo == "puntos" || s.tipo == "barras" || !hay ? 1 : 5;
          for (int v = 1; v <= k; v++) {
            const QPointF z = hay ? u + (q - u) * v / k : q;
            if (b.contains(z)) n += 1. / k;
            else if ((s.tipo == "barras" || s.tipo == "area") && z.x() > b.left() && z.x() < b.right() && z.y() < b.bottom()) n += .5 / k;
          }
          u = q, hay = true;
        }
      }
      if (n < n0) n0 = n, mejor = C[e];
    }
    ocupado << mejor;
    return mejor;
  };
  auto esquinas = [&](QSizeF t) { return QVector<QRectF>{caja_en(m.p, t, 1), caja_en(m.p, t, 0), caja_en(m.p, t, 3), caja_en(m.p, t, 2)}; };
  QRectF usada;
  if (L.size() > 1) {
    if (m.dentro) {
      double w = 0;
      for (int i : L) w = std::max(w, f.horizontalAdvance(nombre_ley(i)));
      const QSizeF t(w + 42, L.size() * h * 1.22 + 9);
      auto E = esquinas(t);
      for (double x : {.5, .25, .75}) E << QRectF(QPointF(m.p.left() + x * (m.p.width() - t.width()), E[0].top()), t);
      const QRectF b = usada = lugar(E);
      QColor fo = lz;
      fo.setAlpha(232);
      p.setPen(QPen(eje, .9));
      p.setBrush(fo);
      p.drawRect(b);
      p.setBrush(Qt::NoBrush);
      double y = b.top() + 5;
      for (int i : L) {
        muestra(i, b.left() + 9, y);
        ley_.push_back({QRectF(b.left(), y, b.width(), h * 1.22), i});
        y += h * 1.22;
      }
    } else {
      double x = m.p.left(), y = r.top() + (sin_titulo_ ? h * .35 : h * 1.95);
      for (int i : L) {
        double w = f.horizontalAdvance(nombre_ley(i));
        if (x + w + 38 > r.right() && x > m.p.left()) x = m.p.left(), y += h * 1.15;
        muestra(i, x, y);
        ley_.push_back({QRectF(x - 4, y - 2, w + 32, h + 4), i});
        x += w + 40;
      }
    }
  }
  if (!caja_.isEmpty()) {
    double w = 0;
    for (auto& t : caja_) w = std::max(w, f.horizontalAdvance(t));
    const QSizeF t(w + 18, caja_.size() * h * 1.2 + 8);
    auto C = esquinas(t);
    if (!usada.isNull()) {  // también debajo de la leyenda o a su lado
      C << QRectF(QPointF(usada.center().x() > m.p.center().x() ? usada.right() - t.width() : usada.left(), usada.bottom() + 6), t)
        << QRectF(QPointF(usada.center().x() > m.p.center().x() ? usada.left() - t.width() - 6 : usada.right() + 6, usada.top()), t);
    }
    const QRectF b = lugar(C);
    QColor fo = lz;
    fo.setAlpha(232);
    p.setPen(QPen(eje, .9));
    p.setBrush(fo);
    p.drawRect(b);
    p.setPen(ti);
    for (int i = 0; i < caja_.size(); i++) p.drawText(QPointF(b.left() + 9, b.top() + 4 + i * h * 1.2 + f.ascent()), caja_[i]);
    p.setBrush(Qt::NoBrush);
  }
  if (imp) return;
  // Cabeza de la animación y marca
  if (prog < 1 && escala_ != 3)
    for (auto& s : s_)
      if (!s.arriba && !s.abajo && !s.oculta && (s.tipo == "linea" || s.tipo == "area")) {
        for (size_t i = 1; i < x_.size(); i++)
          if (X(x_[i]) >= corte && X(x_[i - 1]) < corte && std::isfinite(s.y[i]) && std::isfinite(s.y[i - 1])) {
            double q = (corte - X(x_[i - 1])) / std::max(1e-9, X(x_[i]) - X(x_[i - 1])), v = s.y[i - 1] + q * (s.y[i] - s.y[i - 1]);
            p.setPen(QPen(lz, 2));
            p.setBrush(color(s));
            p.drawEllipse(QPointF(corte, Y(v)), 5, 5);
            p.setPen(ti);
            if (paso_ < .02) p.drawText(QPointF(std::min(corte + 9, r.right() - 60), Y(v) - 6), numero_es(v, 3));
            break;
          }
      }
  if (std::isfinite(marca_)) {
    double a = X(marca_);
    if (a >= m.p.left() && a <= m.p.right()) {
      p.setPen(QPen(QColor("#c0392b"), 1.6));
      p.drawLine(QPointF(a, m.p.top()), QPointF(a, ultimo.bottom()));
    }
  }
  if (sobre_ >= 0 && sobre_ < (int)x_.size() && prog >= 1) {
    double a = X(x_[sobre_]);
    if (escala_ != 3) {
      p.setPen(QPen(t2, 1, Qt::DashLine));
      p.drawLine(QPointF(a, m.a.isNull() ? m.p.top() : m.a.top()), QPointF(a, ultimo.bottom()));
    }
    QStringList t{texto_x(x_[sobre_], true) + (unidadX_.isEmpty() || escala_ >= 3 ? "" : " " + unidadX_)};
    QVector<QColor> K{QColor()};
    for (auto& s : s_) {
      if (s.oculta || !std::isfinite(s.y[sobre_])) continue;
      QString n = s.nombre + ": " + numero_es(s.y[sobre_], 4) + (s.unidad.isEmpty() ? "" : " " + s.unidad);
      if (t.contains(n)) continue;
      t << n;
      K << color(s);
      if (s.tipo != "barras" && !s.arriba && !s.tipo.startsWith("banda")) {
        p.setPen(QPen(lz, 2));
        p.setBrush(color(s));
        p.drawEllipse(QPointF(a, s.abajo ? Y2(s.y[sobre_]) : Y(s.y[sobre_])), 4.5, 4.5);
      }
    }
    double w = 0;
    for (auto& s : t) w = std::max(w, f.horizontalAdvance(s));
    QRectF b(a + 14, m.p.top() + 6, w + 34, h * 1.25 * t.size() + 12);
    if (b.right() > r.right() - 4) b.moveRight(a - 14);
    if (b.left() < r.left() + 2) b.moveLeft(r.left() + 2);
    QColor pn = c.panel;
    pn.setAlpha(246);
    p.setPen(QPen(li, 1));
    p.setBrush(pn);
    p.drawRoundedRect(b, 6, 6);
    for (int i = 0; i < t.size(); i++) {
      double y = b.top() + 6 + i * h * 1.25;
      if (K[i].isValid()) {
        p.setPen(Qt::NoPen);
        p.setBrush(K[i]);
        p.drawEllipse(QPointF(b.left() + 13, y + h * .55), 4, 4);
      }
      p.setPen(i ? ti : t2);
      p.drawText(QPointF(b.left() + (i ? 24 : 9), y + f.ascent()), t[i]);
    }
  }
}
void Grafica::paintEvent(QPaintEvent*) {
  QPainter p(this);
  dibuja(p, rect());
  if (animable() && !sin_titulo_ && !t_.isActive()) {  // botón para verlo paso a paso
    const Colores& c = colores();
    QPointF o(width() - 22, 18);
    p.setPen(Qt::NoPen);
    p.setBrush(underMouse() ? c.acentoF : c.fondo);
    p.drawEllipse(o, 11, 11);
    p.setBrush(c.acento);
    p.drawPolygon(QPolygonF({o + QPointF(-3, -5), o + QPointF(6, 0), o + QPointF(-3, 5)}));
  }
}
int Grafica::cerca(double px) const {
  if (x_.empty() || ult_.p.width() <= 0) return -1;
  double v = ult_.x0 + (px - ult_.p.left()) / ult_.p.width() * (ult_.x1 - ult_.x0), mj = INF;
  int k = -1;
  for (size_t i = 0; i < x_.size(); i++) {
    double d = std::fabs(fx(x_[i]) - v);
    if (d < mj) mj = d, k = i;
  }
  return k;
}
void Grafica::mousePressEvent(QMouseEvent* e) {
  if (animable() && !sin_titulo_ && QLineF(e->position(), QPointF(width() - 22, 18)).length() < 14) {
    reproduce();
    return;
  }
  for (auto& [r, i] : ley_)
    if (r.contains(e->position())) {
      int vis = 0;
      for (auto& [q, j] : ley_) vis += !s_[j].oculta;
      if (vis > 1 || s_[i].oculta) {
        const bool o = !s_[i].oculta, ba = s_[i].tipo.startsWith("banda");
        for (auto& s : s_)
          if (s.nombre == s_[i].nombre || (ba && s.tipo.startsWith("banda"))) s.oculta = o;
        update();
      }
      return;
    }
  ini_ = e->position();
  iz0_ = z0_;
  iz1_ = z1_;
  arrastra_ = z1_ - z0_ < .999 && e->button() == Qt::LeftButton;
}
void Grafica::mouseReleaseEvent(QMouseEvent*) { arrastra_ = false; }
void Grafica::mouseMoveEvent(QMouseEvent* e) {
  if (echadas(rect(), fontMetrics())) return;
  if (rosa_) {
    QFontMetricsF f(font());
    const double h = f.height(), R = std::min(width() / 2 - 3.2 * h, (height() - 3.2 * h) / 2 - 1.3 * h);
    QPointF d = e->position() - QPointF(width() / 2.0, 3 * h + R + .4 * h);
    int k = std::hypot(d.x(), d.y()) < R ? (int)std::floor((std::atan2(d.x(), -d.y()) * 180 / 3.14159265 + 360 + 22.5) / 45) % 8 : -1;
    if (k != sobre_) {
      sobre_ = k;
      setToolTip(k >= 0 && k < rotulos_.size() ? rotulos_[k] + ": " + numero_es(s_[0].y[k], 3) + " " + s_[0].unidad : "");
      update();
    }
    return;
  }
  if (arrastra_) {
    double d = (ini_.x() - e->position().x()) / ult_.p.width() * (iz1_ - iz0_), a = iz1_ - iz0_;
    z0_ = std::clamp(iz0_ + d, 0.0, 1 - a);
    z1_ = z0_ + a;
    update();
    return;
  }
  QRectF z = ult_.p;
  if (!ult_.a.isNull()) z.setTop(ult_.a.top());
  if (!ult_.b.isNull()) z.setBottom(ult_.b.bottom());
  bool ley = animable() && !sin_titulo_ && QLineF(e->position(), QPointF(width() - 22, 18)).length() < 14;
  for (auto& [r, i] : ley_) ley |= r.contains(e->position());
  setCursor(ley ? Qt::PointingHandCursor : Qt::ArrowCursor);
  int k = z.adjusted(-8, -8, 8, 8).contains(e->position()) ? cerca(e->position().x()) : -1;
  if (k != sobre_) {
    sobre_ = k;
    emit senala(k < 0 ? NaN : x_[k]);
    update();
  }
}
void Grafica::mouseDoubleClickEvent(QMouseEvent*) {
  z0_ = 0;
  z1_ = 1;
  update();
}
void Grafica::wheelEvent(QWheelEvent* e) {
  if (rosa_ || escala_ == 3 || x_.size() < 12 || !(e->modifiers() & Qt::ControlModifier || z1_ - z0_ < .999 || hasFocus())) {
    e->ignore();
    return;
  }
  double c = std::clamp((e->position().x() - ult_.p.left()) / ult_.p.width(), 0.0, 1.0), a = z1_ - z0_, q = z0_ + c * a;
  a = std::clamp(a * std::pow(.9985, e->angleDelta().y()), std::min(1.0, 8.0 / x_.size()), 1.0);
  z0_ = std::clamp(q - c * a, 0.0, 1 - a);
  z1_ = z0_ + a;
  update();
}
void Grafica::leaveEvent(QEvent*) {
  sobre_ = -1;
  emit senala(NaN);
  update();
}
void Grafica::focusOutEvent(QFocusEvent*) {
  sobre_ = -1;
  update();
}
void Grafica::keyPressEvent(QKeyEvent* e) {
  if (x_.empty() || (e->key() != Qt::Key_Left && e->key() != Qt::Key_Right)) {
    QWidget::keyPressEvent(e);
    return;
  }
  int n = x_.size();
  sobre_ = sobre_ < 0 ? 0 : std::clamp(sobre_ + (e->key() == Qt::Key_Right ? 1 : -1), 0, n - 1);
  update();
}
QImage Grafica::imagen(QSize t, double e, bool titulo) const {
  QImage i(t * e, QImage::Format_RGB32);
  i.setDevicePixelRatio(e);
  QPainter p(&i);
  p.setFont(font());
  const bool antes = sin_titulo_;
  const_cast<Grafica*>(this)->sin_titulo_ = !titulo;
  dibuja(p, QRectF(QPointF(0, 0), t), true);
  const_cast<Grafica*>(this)->sin_titulo_ = antes;
  return i;
}
void Grafica::guarda(const QString& f) {
  const QSize t(900, 540);
  bool ok = true;
  if (f.endsWith(".svg", Qt::CaseInsensitive)) {
    QSvgGenerator g;
    g.setFileName(f);
    g.setSize(t);
    g.setViewBox(QRect(QPoint(0, 0), t));
    QPainter p;
    ok = p.begin(&g);
    if (ok) {
      p.setFont(font());
      const bool antes = sin_titulo_;
      sin_titulo_ = false;
      dibuja(p, QRectF(QPointF(0, 0), t), true);
      sin_titulo_ = antes;
    }
  } else
    ok = imagen(t, 3).save(f);
  if (!ok) QMessageBox::warning(this, "Guardar la figura", "No se pudo escribir el archivo. Revise la carpeta y el permiso.");
}
void Grafica::copia_imagen() { QApplication::clipboard()->setImage(imagen({900, 540}, 2)); }
void Grafica::copia_datos() {
  const QChar dec = QLocale::system().decimalPoint().at(0);
  QStringList l{ejeX_ + (unidadX_.isEmpty() ? "" : " (" + unidadX_ + ")")};
  for (auto& s : s_) l << s.nombre + (s.unidad.isEmpty() ? "" : " (" + s.unidad + ")");
  QString t = l.join('\t') + "\n";
  for (size_t i = 0; i < x_.size(); i++) {
    l = {escala_ >= 3 || rosa_ ? texto_x(x_[i], true) : QString::number(x_[i], 'g', 10).replace('.', dec)};
    for (auto& s : s_) l << (std::isfinite(s.y[i]) ? QString::number(s.y[i], 'g', 8).replace('.', dec) : "");
    t += l.join('\t') + "\n";
  }
  QApplication::clipboard()->setText(t);
}
void Grafica::guarda_dialogo() {
  QString n = titulo_;
  n.remove(QRegularExpression("[\\\\/:*?\"<>|]"));
  QString f = QFileDialog::getSaveFileName(this, "Guardar la figura", n + ".png", "Imagen PNG (*.png);;Dibujo SVG (*.svg)");
  if (!f.isEmpty()) guarda(f);
}
void Grafica::contextMenuEvent(QContextMenuEvent* e) {
  if (x_.empty()) return;
  QMenu m(this);
  if (animable()) m.addAction("Ver paso a paso", this, [this] { reproduce(); });
  if (z1_ - z0_ < .999)
    m.addAction("Ver todo", this, [this] {
      z0_ = 0;
      z1_ = 1;
      update();
    });
  if (m.actions().size()) m.addSeparator();
  m.addAction("Copiar la imagen", this, &Grafica::copia_imagen);
  m.addAction("Copiar los datos", this, &Grafica::copia_datos);
  m.addAction("Guardar la figura…", this, &Grafica::guarda_dialogo);
  m.exec(e->globalPos());
}
}  // namespace ys
