#include "cinta.h"
#include <QTimer>
#include <QButtonGroup>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QStackedWidget>
#include <QStyle>
#include <QVBoxLayout>
#include "../visualization/tema.h"
namespace ys {
Orden::Orden(const QString& ic, const QString& t, const QString& ay, bool g) : ic_(ic), tx_(t), g_(g) {
  setToolTip(ay.isEmpty() ? t : ay);
  setAccessibleName(t);
  setText(t);
  setObjectName("orden");
  setFocusPolicy(Qt::TabFocus);
  setCursor(Qt::ArrowCursor);
  setAttribute(Qt::WA_Hover);
  setSizePolicy(g ? QSizePolicy::Fixed : QSizePolicy::Preferred, QSizePolicy::Fixed);
  retema();
}
void Orden::retema() { setIcon(icono_color(ic_)); }
void Orden::corto(bool s) {
  if (corto_ == s || g_) return;
  corto_ = s;
  updateGeometry();
  update();
}
QStringList Orden::renglones() const {
  if (!tx_.contains(' ')) return {tx_};
  QFontMetrics f(font());
  QString a = tx_, b;
  int mejor = f.horizontalAdvance(tx_);
  for (int i = 0; i < tx_.size(); i++)
    if (tx_[i] == ' ') {
      int w = std::max(f.horizontalAdvance(tx_.left(i)), f.horizontalAdvance(tx_.mid(i + 1)));
      if (w < mejor) mejor = w, a = tx_.left(i), b = tx_.mid(i + 1);
    }
  return b.isEmpty() ? QStringList{a} : QStringList{a, b};
}
QSize Orden::sizeHint() const {
  QFontMetrics f(font());
  const int fl = menu() ? 12 : 0;
  if (g_) {
    int w = 0;
    for (auto& t : renglones()) w = std::max(w, f.horizontalAdvance(t));
    return {std::max(56, w + 14), 74};
  }
  return {corto_ ? 28 + fl : 33 + f.horizontalAdvance(tx_) + fl, 24};
}
void Orden::paintEvent(QPaintEvent*) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);
  const auto& c = colores();
  const QRectF r = QRectF(rect()).adjusted(.5, .5, -.5, -.5);
  const bool on = isChecked(), so = underMouse() && isEnabled(), ab = isDown();
  if (on || so || ab) {
    p.setPen(on ? QPen(c.acento, 1) : Qt::NoPen);
    QColor f = c.acentoF;
    if (!on && !ab) f.setAlpha(150);
    p.setBrush(f);
    p.drawRoundedRect(r, 5, 5);
  }
  if (hasFocus()) {
    p.setPen(QPen(c.acento, 1.5));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(r, 5, 5);
  }
  p.setPen(isEnabled() ? c.tinta : c.linea.darker(tema_oscuro() ? 70 : 125));
  QFontMetrics f(font());
  const auto m = isEnabled() ? QIcon::Normal : QIcon::Disabled;
  if (g_) {
    icon().paint(&p, QRect((width() - 32) / 2, 5, 32, 32), Qt::AlignCenter, m);
    auto L = renglones();
    int y = 40 + f.ascent() + (L.size() == 1 ? 1 : 0);
    for (int i = 0; i < L.size(); i++) {
      const bool u = i + 1 == L.size();
      const int w = f.horizontalAdvance(L[i]) + (menu() && u ? 11 : 0);
      p.drawText((width() - w) / 2, y, L[i]);
      if (menu() && u) icono("abajo", c.tinta2).paint(&p, QRect((width() + w) / 2 - 9, y - f.ascent() + 5, 9, 9));
      y += 15;
    }
  } else {
    icon().paint(&p, QRect(5, (height() - 18) / 2, 18, 18), Qt::AlignCenter, m);
    if (!corto_) p.drawText(28, (height() + f.ascent() - f.descent()) / 2, tx_);
    if (menu()) icono("abajo", c.tinta2).paint(&p, QRect(width() - 13, height() / 2 - 4, 9, 9));
  }
}

Cinta::Cinta(QWidget* p) : QWidget(p) {
  setObjectName("cintaO");
  setAttribute(Qt::WA_StyledBackground);
  auto* v = new QVBoxLayout(this);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(0);
  auto* t = new QWidget;
  t->setObjectName("pestanas");
  t->setAttribute(Qt::WA_StyledBackground);
  fila_ = new QHBoxLayout(t);
  fila_->setContentsMargins(8, 0, 8, 0);
  fila_->setSpacing(1);
  arch_ = new QPushButton("Archivo");
  arch_->setObjectName("archivo");
  fila_->addWidget(arch_);
  fila_->addSpacing(6);
  pest_ = new QButtonGroup(this);
  fila_->addStretch();
  plegar_ = new QToolButton;
  plegar_->setObjectName("plegar");
  plegar_->setToolTip("Esconder o mostrar los botones (Ctrl+F1)");
  plegar_->setAccessibleName("Esconder o mostrar los botones");
  connect(plegar_, &QToolButton::clicked, this, [this] { pliega(!plegada_); });
  fila_->addWidget(plegar_);
  v->addWidget(t);
  pila_ = new QStackedWidget;
  pila_->setObjectName("botones");
  pila_->setFixedHeight(100);
  v->addWidget(pila_);
  connect(pest_, &QButtonGroup::idClicked, this, [this](int i) {
    pila_->setCurrentIndex(i);
    if (plegada_) pliega(false);
    ajusta();
    emit cambia(i);
  });
}
void Cinta::pon_archivo(QMenu* m) { arch_->setMenu(m); }
int Cinta::hoja(const QString& n) {
  auto* b = new QToolButton;
  b->setText(n);
  b->setCheckable(true);
  b->setObjectName("pestana");
  b->installEventFilter(this);
  const int i = h_.size();
  pest_->addButton(b, i);
  fila_->insertWidget(2 + i, b);
  auto* w = new QWidget;
  auto* h = new QHBoxLayout(w);
  h->setContentsMargins(8, 5, 8, 2);
  h->setSpacing(0);
  h->addStretch(1);
  pila_->addWidget(w);
  h_.push_back({w, h, {}});
  if (!i) b->setChecked(true);
  return i;
}
void Cinta::grupo(const QString& n) {
  Hoja& q = h_.back();
  auto* w = new QWidget;
  auto* v = new QVBoxLayout(w);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(1);
  auto* c = new QWidget;
  auto* h = new QHBoxLayout(c);
  h->setContentsMargins(0, 0, 0, 0);
  h->setSpacing(2);
  v->addWidget(c, 1, Qt::AlignLeft | Qt::AlignTop);
  auto* l = new QLabel(n);
  l->setObjectName("grupo");
  l->setAlignment(Qt::AlignCenter);
  v->addWidget(l);
  if (!q.g.isEmpty()) {
    auto* r = new QFrame;
    r->setObjectName("raya");
    r->setFixedWidth(1);
    q.h->insertSpacing(q.h->count() - 1, 7);
    q.h->insertWidget(q.h->count() - 1, r);
    q.h->insertSpacing(q.h->count() - 1, 7);
  }
  q.h->insertWidget(q.h->count() - 1, w);
  q.g.push_back({w, h, nullptr, 0, {}});
}
Orden* Cinta::grande(const QString& ic, const QString& t, const QString& ay, std::function<void()> f, bool m) {
  auto* o = new Orden(ic, t, ay, true);
  o->setCheckable(m);
  if (f) connect(o, &QToolButton::clicked, this, [f] { f(); });
  Grupo& g = h_.back().g.back();
  g.h->addWidget(o, 0, Qt::AlignTop);
  g.col = nullptr;
  todas_.push_back(o);
  return o;
}
Orden* Cinta::chico(const QString& ic, const QString& t, const QString& ay, std::function<void()> f, bool m) {
  auto* o = new Orden(ic, t, ay, false);
  o->setCheckable(m);
  if (f) connect(o, &QToolButton::clicked, this, [f] { f(); });
  Grupo& g = h_.back().g.back();
  if (!g.col || g.n == 3) {
    g.col = new QVBoxLayout;
    g.col->setSpacing(1);
    g.col->addStretch();
    g.h->addLayout(g.col);
    g.n = 0;
  }
  g.col->insertWidget(g.n++, o);
  g.chicos.push_back(o);
  todas_.push_back(o);
  return o;
}
void Cinta::menu(Orden* o, QMenu* m) {
  o->setMenu(m);
  o->setPopupMode(QToolButton::InstantPopup);
  o->updateGeometry();
}
void Cinta::elige(int i) {
  if (auto* b = pest_->button(i)) b->setChecked(true);
  pila_->setCurrentIndex(i);
  ajusta();
  QTimer::singleShot(0, this, &Cinta::ajusta);  // la primera vez la hoja aún no tiene su letra definitiva
}
int Cinta::actual() const { return pest_->checkedId(); }
void Cinta::retema() {
  for (auto* o : todas_) o->retema();
  plegar_->setIcon(icono(plegada_ ? "abajo" : "arriba", colores().tinta2));
}
void Cinta::pliega(bool s) {
  plegada_ = s;
  pila_->setVisible(!s);
  plegar_->setIcon(icono(s ? "abajo" : "arriba", colores().tinta2));
}
void Cinta::ajusta() {
  const int i = pila_->currentIndex();
  if (i < 0 || i >= h_.size()) return;
  Hoja& q = h_[i];
  for (auto& g : q.g)
    for (auto* o : g.chicos) o->corto(false);
  // El ancho se suma aquí y no se pide a las cajas de Qt: hasta que la hoja se ve, ellas responden con el de antes
  auto ancho = [&] {
    int t = q.h->contentsMargins().left() + q.h->contentsMargins().right() + 15 * std::max(0, (int)q.g.size() - 1);
    for (auto& g : q.g) {
      int w = 0;
      for (int k = 0; k < g.h->count(); k++) {
        int c = 0;
        if (auto* l = g.h->itemAt(k)->layout())
          for (int r = 0; r < l->count(); r++) c = std::max(c, l->itemAt(r)->widget() ? l->itemAt(r)->widget()->sizeHint().width() : 0);
        else if (auto* x = g.h->itemAt(k)->widget())
          c = x->sizeHint().width();
        w += c + (k ? g.h->spacing() : 0);
      }
      t += w;
    }
    return t;
  };
  // Se acortan los grupos de la derecha hasta que todo quepa
  for (int k = q.g.size() - 1; k >= 0 && ancho() > width(); k--)
    for (auto* o : q.g[k].chicos) o->corto(true);
}
void Cinta::resizeEvent(QResizeEvent* e) {
  QWidget::resizeEvent(e);
  ajusta();
}
bool Cinta::eventFilter(QObject* o, QEvent* e) {
  if (e->type() == QEvent::MouseButtonDblClick) {
    pliega(!plegada_);
    return true;
  }
  return QWidget::eventFilter(o, e);
}

Canto::Canto(const QString& ic, const QString& t, QWidget* p) : QToolButton(p), ic_(ic), tx_(t) {
  setCheckable(true);
  setAccessibleName(t);
  setToolTip(t);
  setAttribute(Qt::WA_Hover);
  setFocusPolicy(Qt::TabFocus);
  setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Maximum);
}
void Canto::pon(const QString& ic, const QString& t) {
  if (ic == ic_ && t == tx_) return;
  ic_ = ic, tx_ = t;
  setAccessibleName(t);
  setToolTip(t);
  updateGeometry();
  update();
}
void Canto::cuenta(int n) {
  if (n == n_) return;
  n_ = n;
  updateGeometry();
  update();
}
void Canto::retema() { update(); }
QSize Canto::sizeHint() const {
  QFont f = font();
  f.setWeight(QFont::DemiBold);
  return {34, 42 + QFontMetrics(f).horizontalAdvance(tx_) + (n_ ? 22 : 0)};
}
QSize Canto::minimumSizeHint() const { return {34, 36}; }
void Canto::paintEvent(QPaintEvent*) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);
  const auto& c = colores();
  if (isChecked() || underMouse()) {
    QColor f = c.acentoF;
    if (!isChecked()) f.setAlpha(120);
    p.setPen(Qt::NoPen);
    p.setBrush(f);
    p.drawRoundedRect(QRectF(rect()).adjusted(3, 1, -3, -1), 5, 5);
  }
  if (hasFocus()) {
    p.setPen(QPen(c.acento, 1.5));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(rect()).adjusted(3.5, 1.5, -3.5, -1.5), 5, 5);
  }
  icono_color(ic_).paint(&p, QRect((width() - 18) / 2, 8, 18, 18));
  QFont f = font();
  if (isChecked()) f.setWeight(QFont::DemiBold);
  p.setFont(f);
  p.setPen(isChecked() ? c.acento : c.tinta2);
  p.save();
  p.translate(width() / 2.0, 32);
  p.rotate(90);
  QFontMetrics m(f);
  const int cabe = height() - 38 - (n_ ? 22 : 0);  // en una ventana baja el nombre se corta con puntos o se quita
  const QString t = cabe >= m.horizontalAdvance(tx_) ? tx_ : cabe > 42 ? m.elidedText(tx_, Qt::ElideRight, cabe) : QString();
  p.drawText(QPointF(0, (m.ascent() - m.descent()) / 2.0), t);
  p.restore();
  if (n_) {
    p.setPen(Qt::NoPen);
    p.setBrush(c.error);
    QRectF b(width() / 2.0 - 8, height() - 22, 16, 16);
    p.drawEllipse(b);
    f.setPixelSize(10);
    f.setWeight(QFont::Bold);
    p.setFont(f);
    p.setPen(tema_oscuro() ? QColor("#1b1210") : QColor(Qt::white));
    p.drawText(b, Qt::AlignCenter, n_ > 9 ? "9+" : QString::number(n_));
  }
}

Segmentos::Segmentos(const QStringList& t, QWidget* p) : QWidget(p) {
  setObjectName("segmentos");
  setAttribute(Qt::WA_StyledBackground);
  auto* h = new QHBoxLayout(this);
  h->setContentsMargins(3, 3, 3, 3);
  h->setSpacing(2);
  g_ = new QButtonGroup(this);
  for (int i = 0; i < t.size(); i++) {
    auto* b = new QToolButton;
    b->setText(t[i]);
    b->setCheckable(true);
    b->setObjectName("tramo");
    g_->addButton(b, i);
    h->addWidget(b);
  }
  g_->button(0)->setChecked(true);
  connect(g_, &QButtonGroup::idClicked, this, &Segmentos::cambia);
}
void Segmentos::elige(int i) {
  if (auto* b = g_->button(i)) b->setChecked(true);
}
int Segmentos::actual() const { return g_->checkedId(); }
}  // namespace ys
