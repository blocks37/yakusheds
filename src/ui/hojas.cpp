#include "hojas.h"
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDialog>
#include <QFile>
#include <QFrame>
#include <QGridLayout>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTabBar>
#include <QTableWidget>
#include <QTextBrowser>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <cmath>
#include "../core/registro.h"
#include "../visualization/formula.h"
#include "../visualization/grafica.h"
#include "../visualization/tema.h"
#include "ajustes.h"
#include "cinta.h"
#include "vista_resultado.h"
namespace ys {
static QScrollArea* rueda(QWidget* w) {
  auto* s = new QScrollArea;
  s->setWidgetResizable(true);
  s->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  s->setWidget(w);
  return s;
}
static QVBoxLayout* caja(QWidget* p, int m = 0, int e = 0) {
  auto* v = new QVBoxLayout(p);
  v->setContentsMargins(m, m, m, m);
  v->setSpacing(e);
  return v;
}

// ---------- Hojas de un estudio
Hojas::Hojas(QWidget* p) : QWidget(p) {
  auto* v = caja(this);
  fichas_ = new QTabBar;
  fichas_->setObjectName("fichas");
  fichas_->setExpanding(false);
  fichas_->setDrawBase(false);
  fichas_->setUsesScrollButtons(true);
  fichas_->setElideMode(Qt::ElideNone);
  fichas_->setAccessibleName("Figuras de esta página");
  v->addWidget(fichas_);
  pila_ = new QStackedWidget;
  v->addWidget(pila_, 1);
  r_ = new Tablero;
  r_->amplia = [this](int i) { figura(i); };
  pila_->addWidget(r_);
  una_ = new QWidget;
  una_->setObjectName("hoja");
  una_->setAttribute(Qt::WA_StyledBackground);
  unaL_ = new QHBoxLayout(una_);
  unaL_->setContentsMargins(14, 12, 14, 14);
  unaL_->setSpacing(12);
  pila_->addWidget(una_);
  tablas_ = new QWidget;
  tablas_->setObjectName("hoja");
  tablas_->setAttribute(Qt::WA_StyledBackground);
  tablaL_ = caja(tablas_, 14, 8);
  cual_ = new QComboBox;
  cual_->setAccessibleName("Tabla");
  cual_->setMaximumWidth(520);
  tablaL_->addWidget(cual_);
  pila_->addWidget(tablas_);
  connect(cual_, &QComboBox::currentIndexChanged, this, &Hojas::pon_tabla);
  connect(fichas_, &QTabBar::currentChanged, this, [this](int i) {
    if (!armando_) ve(i);
  });
  fichas_->hide();
}
void Hojas::limpia() {
  r_->limpia();
  f_.clear();
  t_.clear();
  ap_.clear();
}
void Hojas::cabecera(const QString& t, const QString& s, const QString& e) { r_->cabecera(t, s, e); }
void Hojas::frase(const QString& h) { r_->frase(h); }
QWidget* Hojas::seccion(const QString& t, const QString& s, const QString& o, std::function<void()> f) { return r_->seccion(t, s, o, f); }
Grafica* Hojas::grafica(const json& g, const json& t, bool a, int al) {
  // Solo se guardan las tablas que usa la figura
  json q = json::array();
  for (auto& x : t)
    if (x["id"] == g["tabla"]) q.push_back(x);
  f_.push_back({g, q});
  return r_->grafica(g, q, a, al);
}
void Hojas::tabla(const json& t, bool a, int n) {
  t_.push_back(t);
  r_->tabla(t, a, n);
}
void Hojas::guarda_tabla(const json& t) {
  for (auto& x : t_)
    if (x["nombre"] == t["nombre"] && x["filas"].size() == t["filas"].size()) return;
  t_.push_back(t);
}
void Hojas::vacio(const QString& i, const QString& t, const QString& x, const QString& o, std::function<void()> f, QWidget* extra) {
  limpia();
  r_->vacio(i, t, x, o, f, extra);
  fin();
}
void Hojas::fin() {
  r_->fin();
  armando_ = true;
  while (fichas_->count()) fichas_->removeTab(0);
  fichas_->addTab("Resumen");
  QHash<QString, int> ya;
  for (auto& f : f_) ya[qs(f.g["titulo"]).section(',', 0, 0)]++;
  for (auto& f : f_) {
    QString n = qs(f.g["titulo"]).section(',', 0, 0);
    if (ya[n] > 1) n = qs(f.g["titulo"]);
    fichas_->addTab(n.size() > 30 ? n.left(28) + "…" : n);
    fichas_->setTabToolTip(fichas_->count() - 1, qs(f.g["titulo"]));
  }
  if (!t_.empty()) fichas_->addTab("Tablas");
  fichas_->setVisible(!f_.empty() || !t_.empty());
  fichas_->setCurrentIndex(0);
  cual_->clear();
  for (auto& t : t_) cual_->addItem(qs(t["nombre"]));
  cual_->setVisible(t_.size() > 1);
  armando_ = false;
  ve(0);
  emit listo();
}
void Hojas::ve(int i) {
  const int n = (int)f_.size();
  if (i <= 0)
    pila_->setCurrentWidget(r_);
  else if (i > n)
    pila_->setCurrentWidget(tablas_);
  else {
    vacia_caja(unaL_);
    const int a = dos_ && i == n && n > 1 ? i - 2 : i - 1;
    for (int k = a; k < std::min(n, a + (dos_ ? 2 : 1)); k++) {
      auto* w = new QWidget;
      auto* v = caja(w, 0, 10);
      auto [c, g] = carta(f_[k].g, f_[k].t, 0, {});
      v->addWidget(c, 3);
      if (!f_[k].t.empty() && f_[k].t[0]["filas"].size() < 4000) {
        auto* q = new QFrame;
        q->setObjectName("tarjeta");
        caja(q, 4)->addWidget(tabla_resultado(f_[k].t[0], 6));
        v->addWidget(q);
      }
      unaL_->addWidget(w, 1);
    }
    pila_->setCurrentWidget(una_);
  }
  emit cambia();
}
void Hojas::pon_tabla(int i) {
  while (tablaL_->count() > 1) {
    auto* q = tablaL_->takeAt(1);
    if (q->widget()) q->widget()->deleteLater();
    delete q;
  }
  if (i < 0 || i >= (int)t_.size()) return;
  auto* f = new QFrame;
  f->setObjectName("tarjeta");
  caja(f, 4)->addWidget(tabla_resultado(t_[i], 0));
  tablaL_->addWidget(f, 1);
}
void Hojas::figura(int i) { fichas_->setCurrentIndex(std::min(i + 1, fichas_->count() - 1)); }
void Hojas::modo(int m) {
  if (m == Todas || f_.empty()) {
    fichas_->setCurrentIndex(0);
    ve(0);
    return;
  }
  dos_ = m == Dos && f_.size() > 1;
  const int i = fichas_->currentIndex(), k = i < 1 || i > (int)f_.size() ? 1 : i;
  if (i == k)
    ve(k);
  else
    fichas_->setCurrentIndex(k);
}
int Hojas::modo() const { return pila_->currentWidget() != una_ ? Todas : dos_ ? Dos : Una; }
void Hojas::hoja_tablas() {
  if (!t_.empty()) fichas_->setCurrentIndex(fichas_->count() - 1);
}
json Hojas::tabla_actual() const {
  if (t_.empty()) return nullptr;
  const int i = fichas_->currentIndex();
  if (i > 0 && i <= (int)f_.size() && !f_[i - 1].t.empty()) return f_[i - 1].t[0];
  return t_[std::max(0, cual_->currentIndex())];
}
void Hojas::copia_tabla() {
  if (json t = tabla_actual(); t.is_object()) QApplication::clipboard()->setText(texto_tabla(t));
}

// ---------- Paso a paso
PanelPasos::PanelPasos(QWidget* p) : QWidget(p) {
  auto* v = caja(this);
  c_ = new QComboBox;
  c_->setAccessibleName("Cálculo");
  c_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  auto* a = new QWidget;
  auto* h = caja(a);
  h->setContentsMargins(12, 10, 12, 4);
  h->addWidget(c_);
  v->addWidget(a);
  auto* w = new QWidget;
  v_ = caja(w);
  v_->setContentsMargins(12, 6, 12, 14);
  v_->setSpacing(6);
  v->addWidget(rueda(w), 1);
  connect(c_, &QComboBox::currentIndexChanged, this, &PanelPasos::muestra);
}
void PanelPasos::pon(const QVector<Apunte>& a, const QString& t) {
  a_ = a;
  c_->blockSignals(true);
  const QString antes = t.isEmpty() ? c_->currentText() : t;
  c_->clear();
  for (auto& x : a_) c_->addItem(x.titulo);
  c_->setVisible(a_.size() > 1);
  const int i = std::max(0, c_->findText(antes));
  c_->setCurrentIndex(a_.isEmpty() ? -1 : i);
  c_->blockSignals(false);
  muestra(a_.isEmpty() ? -1 : i);
}
static QLabel* numero(int n) {
  auto* l = new QLabel(QString::number(n));
  l->setFixedSize(20, 20);
  l->setAlignment(Qt::AlignCenter);
  l->setStyleSheet(QString("background:%1;color:%2;border-radius:10px;font-size:11px;font-weight:600").arg(colores().acentoF.name(), colores().acento.name()));
  return l;
}
void PanelPasos::muestra(int i) {
  vacia_caja(v_);
  if (i < 0 || i >= a_.size()) {
    v_->addWidget(menor("Aquí se ve cada ecuación con sus números, cuando la página tiene un cálculo."));
    v_->addStretch(1);
    return;
  }
  const json& r = a_[i].resultado;
  const Ficha& fi = Registro::uno().busca(r["metodo"]).ficha;
  auto* t = new QLabel(qs(r["nombre"]));
  t->setObjectName("subtitulo");
  t->setWordWrap(true);
  v_->addWidget(t);
  int n = 1;
  auto paso = [&](const QString& q, const QString& f, const QString& s) {
    auto* w = new QWidget;
    auto* h = new QHBoxLayout(w);
    h->setContentsMargins(0, 6, 0, 0);
    h->addWidget(numero(n++), 0, Qt::AlignTop);
    auto* l = seccion(q);
    l->setWordWrap(true);
    h->addWidget(l, 1);
    v_->addWidget(w);
    if (!f.isEmpty()) {
      auto* c = new QFrame;
      c->setObjectName("ecuacion");
      caja(c, 8)->addWidget(new Formula(f, 16));
      v_->addWidget(c);
    }
    if (!s.isEmpty()) {
      auto* x = new Formula(s, 14.5);
      x->setContentsMargins(8, 0, 0, 0);
      v_->addWidget(x);
    }
  };
  if (r["pasos"].empty()) paso("Ecuación", QString::fromStdString(fi.ecuacion), {});
  for (auto& p : r["pasos"]) paso(qs(p["que"]), qs(p["formula"]), qs(p["sustitucion"]));
  if (r.contains("entradas")) {
    v_->addSpacing(8);
    v_->addWidget(seccion("Datos usados"));
    auto* g = new QGridLayout;
    g->setHorizontalSpacing(8);
    g->setVerticalSpacing(5);
    int f = 0;
    for (auto& e : fi.entradas) {
      if (!r["entradas"].contains(e.id)) continue;
      const json& v = r["entradas"][e.id];
      QString x = v.is_number() ? numero_es(v, 6) + (e.unidad.empty() ? "" : " " + QString::fromStdString(e.unidad)) : v.is_string() ? qs(v) : QString::number(v.size()) + (v.size() && v[0].is_array() ? " filas" : " datos");
      for (auto& o : e.opciones)
        if (v == o.id) x = QString::fromStdString(o.nombre);
      auto* a = menor(QString::fromStdString(e.nombre));
      if (e.tipo == Tipo::Texto) {  // las ecuaciones, enteras y a todo el ancho
        auto* b = new QLabel("<pre style='white-space:pre-wrap;font-size:11px'>" + x.toHtmlEscaped() + "</pre>");
        b->setWordWrap(true);
        b->setTextInteractionFlags(Qt::TextSelectableByMouse);
        g->addWidget(a, f++, 0, 1, 3);
        g->addWidget(b, f++, 0, 1, 3);
        continue;
      }
      auto* b = new QLabel(x);
      b->setAlignment(Qt::AlignRight | Qt::AlignTop);
      b->setWordWrap(true);
      b->setTextInteractionFlags(Qt::TextSelectableByMouse);
      g->addWidget(a, f, 0);
      g->addWidget(b, f, 1);
      json o = r["origenes"].contains(e.id) ? r["origenes"][e.id] : json::object();
      if (QString s = qs(o.value("origen", json(""))); !s.isEmpty()) {
        Insignia k = insignia_origen(s);
        auto* q = new QLabel(k.texto);
        q->setAlignment(Qt::AlignCenter);
        q->setFixedSize(18, 18);
        q->setToolTip(s + (qs(o.value("nota", json(""))).isEmpty() ? "" : ": " + qs(o["nota"])));
        q->setStyleSheet(QString("background:%1;color:%2;border-radius:3px;font-size:10px;font-weight:600").arg(k.fondo.name(), k.tinta.name()));
        g->addWidget(q, f, 2, Qt::AlignTop);
      }
      f++;
    }
    g->setColumnStretch(0, 3);
    g->setColumnStretch(1, 2);
    v_->addLayout(g);
  }
  v_->addSpacing(8);
  v_->addWidget(boton(this, "calc", "Abrir este cálculo y cambiar sus datos", [this, i] { emit abre(a_[i].resultado); }));
  v_->addWidget(menor(qs(r["metodo"]) + ", versión " + qs(r["version_metodo"]) + ". Motor " + qs(r["version_motor"]) + "." + (r.contains("huella") ? " Huella de los datos: " + qs(r["huella"]).left(12) + "." : "")));
  v_->addStretch(1);
}

// ---------- Valores
PanelValores::PanelValores(QWidget* p) : QWidget(p) {
  auto* v = caja(this);
  t_ = new QTreeWidget;
  t_->setObjectName("valores");
  t_->setHeaderHidden(true);
  t_->setColumnCount(2);
  t_->setIndentation(10);
  t_->setRootIsDecorated(true);
  t_->setSelectionMode(QAbstractItemView::ExtendedSelection);
  t_->setAccessibleName("Resultados");
  t_->header()->setStretchLastSection(false);
  t_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
  t_->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
  v->addWidget(t_, 1);
  auto* f = new QWidget;
  auto* h = new QHBoxLayout(f);
  h->setContentsMargins(12, 8, 12, 12);
  h->addWidget(boton(this, "tabla", "Copiar para Excel", [this] {
    QString o;
    for (QTreeWidgetItemIterator i(t_); *i; ++i)
      if ((*i)->parent()) o += (*i)->text(0) + '\t' + (*i)->data(1, Qt::UserRole).toString() + '\t' + (*i)->data(1, Qt::UserRole + 1).toString() + '\n';
    QApplication::clipboard()->setText(o);
  }));
  v->addWidget(f);
}
void PanelValores::pon(const QVector<Apunte>& a) {
  t_->clear();
  const QChar dec = QLocale::system().decimalPoint().at(0);
  for (auto& x : a) {
    if (!x.resultado.contains("valores") || x.resultado["valores"].empty()) continue;
    auto* p = new QTreeWidgetItem(t_, {x.titulo});
    p->setFirstColumnSpanned(true);
    p->setFlags(Qt::ItemIsEnabled);
    QFont f = t_->font();
    f.setWeight(QFont::DemiBold);
    p->setFont(0, f);
    for (auto& v : x.resultado["valores"]) {
      const QString u = qs(v["unidad"]);
      auto* i = new QTreeWidgetItem(p, {qs(v["nombre"]), (v["v"].is_number() ? numero_es(v["v"], 5) : QString("–")) + (u.isEmpty() ? "" : " " + u)});
      i->setData(1, Qt::UserRole, v["v"].is_number() ? QString::number(v["v"].get<double>(), 'g', 10).replace('.', dec) : QString());
      i->setData(1, Qt::UserRole + 1, u);
      i->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
      i->setToolTip(0, qs(v["nombre"]));
      i->setFont(1, f);
    }
    p->setExpanded(true);
  }
  if (!t_->topLevelItemCount()) new QTreeWidgetItem(t_, {"Todavía no hay resultados aquí"});
}

// ---------- Fuentes y límites
PanelFuentes::PanelFuentes(QWidget* p) : QWidget(p) {
  auto* v = caja(this);
  c_ = new QComboBox;
  c_->setAccessibleName("Método");
  c_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  auto* a = new QWidget;
  auto* h = caja(a);
  h->setContentsMargins(12, 10, 12, 4);
  h->addWidget(c_);
  v->addWidget(a);
  caja_ = new QWidget;
  v_ = caja(caja_);
  v_->setContentsMargins(12, 6, 12, 14);
  v_->setSpacing(6);
  v->addWidget(rueda(caja_), 1);
  connect(c_, &QComboBox::currentIndexChanged, this, [this] { muestra(c_->currentData().toString()); });
}
void PanelFuentes::pon(const QStringList& m) {
  QSignalBlocker b(c_);
  const QString antes = c_->currentData().toString();
  c_->clear();
  for (auto& id : m)
    if (c_->findData(id) < 0) c_->addItem(QString::fromStdString(Registro::uno().busca(ss(id)).ficha.nombre), id);
  if (int i = c_->findData(antes); i >= 0) c_->setCurrentIndex(i);
  c_->setVisible(c_->count() > 1);
  muestra(c_->currentData().toString());
}
void PanelFuentes::muestra(const QString& id) {
  vacia_caja(v_);
  if (id.isEmpty()) {
    v_->addWidget(menor("Abra un método o calcule un estudio para ver de dónde sale."));
    v_->addStretch(1);
    return;
  }
  const json f = Registro::uno().ficha(ss(id));
  auto* t = new QLabel(qs(f["nombre"]));
  t->setObjectName("subtitulo");
  t->setWordWrap(true);
  v_->addWidget(t);
  v_->addWidget(menor(qs(f["proposito"])));
  auto* c = new QFrame;
  c->setObjectName("ecuacion");
  caja(c, 8)->addWidget(new Formula(qs(f["ecuacion"]), 16));
  v_->addWidget(c);
  auto l = [&](const QString& n, const char* k) {
    if (f[k].empty()) return;
    v_->addSpacing(6);
    v_->addWidget(seccion(n));
    for (auto& x : f[k]) {
      auto* q = new QLabel("•  " + qs(x).toHtmlEscaped());
      q->setWordWrap(true);
      q->setTextInteractionFlags(Qt::TextSelectableByMouse);
      v_->addWidget(q);
    }
  };
  l("Supone que", "supuestos");
  l("Límites", "limites");
  v_->addSpacing(6);
  v_->addWidget(seccion("Fuentes"));
  for (auto& s : f["fuentes"]) {
    const QString d = qs(s["doi"]).toHtmlEscaped();
    auto* q = new QLabel(qs(s["texto"]).toHtmlEscaped() + (d.isEmpty() ? "" : " <a href='https://doi.org/" + d + "'>doi:" + d + "</a>"));
    q->setTextFormat(Qt::RichText);
    q->setWordWrap(true);
    q->setOpenExternalLinks(true);
    q->setTextInteractionFlags(Qt::TextBrowserInteraction);
    v_->addWidget(q);
  }
  v_->addWidget(menor(qs(f["id"]) + ", versión " + qs(f["version"])));
  v_->addStretch(1);
}

// ---------- Secciones que se pliegan
QMap<QString, bool> Acordeon::plegadas_;
Acordeon::Acordeon(QWidget* p) : QWidget(p) {
  setObjectName("panel");
  setAttribute(Qt::WA_StyledBackground);
  v_ = caja(this);
  v_->addStretch(1);
}
void Acordeon::limpia() {
  vacia_caja(v_);
  v_->addStretch(1);
  s_ = nullptr;
}
QVBoxLayout* Acordeon::seccion(const QString& ic, const QString& t, bool abierta, const QString& nota) {
  auto* b = new QToolButton;
  b->setObjectName("plegable");
  b->setCheckable(true);
  const bool ab = plegadas_.contains(t) ? !plegadas_[t] : abierta;
  b->setChecked(ab);
  b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  b->setIcon(icono_color(ic));
  b->setIconSize({18, 18});
  b->setText(" " + t);
  b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  auto* cab = new QWidget;
  cab->setObjectName("cabS");
  cab->setAttribute(Qt::WA_StyledBackground);
  auto* h = new QHBoxLayout(cab);
  h->setContentsMargins(6, 0, 12, 0);
  h->setSpacing(0);
  auto* fl = new QLabel;
  auto gira = [fl](bool s) { fl->setPixmap(icono(s ? "abajo" : "flecha", colores().tinta2).pixmap(11)); };
  gira(ab);
  h->addWidget(fl);
  h->addWidget(b, 1);
  if (!nota.isEmpty()) {
    auto* l = new QLabel(nota);
    l->setObjectName("menor");
    h->addWidget(l);
  }
  auto* w = new QWidget;
  auto* q = caja(w);
  q->setContentsMargins(14, 2, 14, 10);
  q->setSpacing(6);
  w->setVisible(ab);
  connect(b, &QToolButton::toggled, w, [w, gira, t](bool s) {
    w->setVisible(s);
    plegadas_[t] = !s;
    gira(s);
  });
  v_->insertWidget(v_->count() - 1, cab);
  v_->insertWidget(v_->count() - 1, w);
  s_ = q;
  return q;
}
void Acordeon::fila(const QString& n, const QString& x, const QString& ay) {
  if (!s_) return;
  auto* w = new QWidget;
  auto* h = new QHBoxLayout(w);
  h->setContentsMargins(0, 0, 0, 0);
  h->setSpacing(8);
  auto* a = menor(n);
  a->setToolTip(ay);
  a->setWordWrap(true);  // en un panel estrecho el nombre baja de línea y el valor nunca se corta
  a->setMinimumWidth(40);
  a->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  h->addWidget(a, 1);
  auto* l = new QLabel(x);
  QFont f = l->font();
  f.setWeight(QFont::DemiBold);
  l->setFont(f);
  l->setTextInteractionFlags(Qt::TextSelectableByMouse);
  h->addWidget(l, 0, Qt::AlignRight | Qt::AlignTop);
  s_->addWidget(w);
}
void Acordeon::agrega(QWidget* w) {
  if (s_)
    s_->addWidget(w);
  else
    v_->insertWidget(v_->count() - 1, w);
}

// ---------- Guía
Guia::Guia(QWidget* p) : QWidget(p) {
  auto* v = caja(this);
  auto* w = new QWidget;
  v_ = caja(w);
  v_->setContentsMargins(6, 8, 6, 8);
  v_->setSpacing(2);
  v->addWidget(rueda(w));
}
void Guia::pon(const QVector<PasoGuia>& P) {
  vacia_caja(v_);
  int n = 1;
  for (auto& x : P) {
    auto* b = new QPushButton;
    b->setObjectName("pasoG");
    b->setCursor(Qt::PointingHandCursor);
    b->setAccessibleName(x.titulo + ". " + (x.estado == 1 ? "Hecho. " : x.estado == 2 ? "Por revisar. " : "Pendiente. ") + x.detalle);
    auto* h = new QHBoxLayout(b);
    h->setContentsMargins(8, 7, 8, 8);
    h->setSpacing(10);
    auto& c = colores();
    QPixmap m(44, 44);
    m.setDevicePixelRatio(2);
    m.fill(Qt::transparent);
    QPainter p(&m);
    p.setRenderHint(QPainter::Antialiasing);
    if (x.estado == 1) {
      p.setPen(Qt::NoPen);
      p.setBrush(c.ok);
      p.drawEllipse(QRectF(1, 1, 20, 20));
      p.setPen(QPen(c.lienzo, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
      p.drawPolyline(QPolygonF({{6.5, 11.3}, {9.8, 14.6}, {15.5, 8}}));
    } else if (x.estado == 2) {
      p.setPen(Qt::NoPen);
      p.setBrush(QColor("#e8a317"));
      p.drawPolygon(QPolygonF({{11, 1.5}, {21, 20}, {1, 20}}));
      p.setPen(QPen(QColor("#2b1d00"), 2, Qt::SolidLine, Qt::RoundCap));
      p.drawLine(QPointF(11, 8), QPointF(11, 13.4));
      p.drawPoint(QPointF(11, 16.8));
    } else {
      p.setPen(QPen(c.tinta2, 1.3));
      p.drawEllipse(QRectF(1.5, 1.5, 19, 19));
      QFont f = font();
      f.setPixelSize(11);
      p.setFont(f);
      p.drawText(QRectF(1, 1, 20, 20), Qt::AlignCenter, QString::number(n));
    }
    p.end();
    auto* i = new QLabel;
    i->setPixmap(m);
    h->addWidget(i, 0, Qt::AlignTop);
    auto* v = new QVBoxLayout;
    v->setSpacing(1);
    v->addWidget(seccion(x.titulo));
    auto* d = menor(x.detalle);
    v->addWidget(d);
    h->addLayout(v, 1);
    for (auto* l : b->findChildren<QLabel*>()) l->setAttribute(Qt::WA_TransparentForMouseEvents);
    // Un botón no pide el alto de lo que lleva dentro: se le dice
    const QFontMetrics fm(font());
    const int an = 170, ren = std::max(1, fm.boundingRect(QRect(0, 0, an, 900), Qt::TextWordWrap, x.detalle).height() / fm.lineSpacing());
    b->setMinimumHeight(20 + fm.lineSpacing() * (1 + ren) + 6);
    if (x.f) QObject::connect(b, &QPushButton::clicked, this, [f = x.f] { f(); });
    v_->addWidget(b);
    n++;
  }
  v_->addStretch(1);
}

// ---------- Ejemplos de datos
QVector<Muestra> muestras_series() {
  QVector<Muestra> m;
  m.push_back({"Fecha y columnas",
               "Una fila por día. La primera columna es la fecha; después, tantas columnas como quiera. Sirven 31/12/2020, 2020-12-31 y 20201231. Un día sin dato se deja vacío.",
               {"Fecha", "Lluvia (mm)", "Tmax (°C)", "Tmin (°C)", "Caudal (m³/s)"},
               {{"01/09/2015", "0.0", "18.4", "3.2", "0.91"}, {"02/09/2015", "2.6", "17.9", "4.0", "0.95"}, {"03/09/2015", "", "18.8", "3.7", "0.93"}, {"04/09/2015", "7.1", "16.2", "4.9", "1.20"}, {"05/09/2015", "0.4", "17.5", "4.1", "1.08"}, {"06/09/2015", "0.0", "18.1", "3.3", "1.01"}},
               nullptr});
  m.push_back({"Año, mes y día",
               "Como los archivos del SENAMHI: año, mes, día, lluvia, temperatura máxima y temperatura mínima, separados por espacios y sin títulos. El −99.9 se entiende como sin dato.",
               {"Año", "Mes", "Día", "Lluvia", "Tmax", "Tmin"},
               {{"2015", "9", "1", "0.0", "18.4", "3.2"}, {"2015", "9", "2", "2.6", "17.9", "4.0"}, {"2015", "9", "3", "-99.9", "18.8", "3.7"}, {"2015", "9", "4", "7.1", "16.2", "4.9"}, {"2015", "9", "5", "0.4", "17.5", "4.1"}},
               nullptr});
  m.push_back({"Máximos anuales",
               "Si ya tiene el máximo de 24 horas de cada año, bastan dos columnas: año y lluvia. También puede copiarlos de Excel y pegarlos.",
               {"Año", "Lluvia máxima en 24 h (mm)"},
               {{"2008", "24.6"}, {"2009", "31.2"}, {"2010", "19.8"}, {"2011", "27.4"}, {"2012", "35.0"}, {"2013", "22.7"}},
               nullptr});
  m.push_back({"Varias estaciones",
               "Una fila por estación con su lugar y su valor. Se usa para interpolar en la cuenca, con coordenadas UTM o en grados.",
               {"Estación", "Este", "Norte", "Altitud", "Valor"},
               {{"Canta", "322120", "8731250", "2832", "372"}, {"Huamantanga", "307400", "8727600", "3392", "331"}, {"Pariacancha", "331900", "8743100", "3800", "548"}, {"Huaros", "321800", "8739300", "3585", "455"}},
               nullptr});
  return m;
}
Muestra muestra_campo(const json& e) {
  Muestra m;
  m.nombre = qs(e["nombre"]);
  const json& x = e["ejemplo"];
  const bool lista = e["tipo"] == "lista";
  if (lista)
    m.columnas << m.nombre + (qs(e["unidad"]).isEmpty() ? "" : " (" + qs(e["unidad"]) + ")");
  else
    for (auto& c : e["columnas"]) m.columnas << qs(c["nombre"]) + (qs(c["unidad"]).isEmpty() ? "" : " (" + qs(c["unidad"]) + ")");
  auto txt = [](const json& v) { return v.is_number() ? QString::number(v.get<double>(), 'g', 7) : v.is_string() ? qs(v) : QString(); };
  if (x.is_array())
    for (auto& f : x) {
      QStringList r;
      if (f.is_array())
        for (auto& v : f) r << txt(v);
      else
        r << txt(f);
      m.filas.push_back(r);
      if (m.filas.size() >= 4000) break;
    }
  m.explica = lista ? "Un valor en cada fila. Puede copiarlos de una columna de Excel y pegarlos aquí, o traerlos de un CSV." : "Las columnas van en este orden. Puede copiar las celdas de Excel y pegarlas aquí, o traerlas de un CSV.";
  if (e.contains("ayuda") && !qs(e["ayuda"]).isEmpty()) m.explica = qs(e["ayuda"]) + " " + m.explica;
  m.datos = x;
  return m;
}
// La tabla de ejemplo con sus pestañas: va en el cuadro que se abre y en la página de series vacía
static QWidget* cuadro_ejemplo(const QVector<Muestra>& M, std::shared_ptr<int> cual, std::function<void()> ajusta) {
  auto* d = new QWidget;
  auto* v = caja(d, 0, 8);
  auto* tabla = new QTableWidget;
  tabla->setObjectName("mini");
  tabla->setEditTriggers(QAbstractItemView::NoEditTriggers);
  tabla->setSelectionMode(QAbstractItemView::NoSelection);
  tabla->setFocusPolicy(Qt::NoFocus);
  tabla->verticalHeader()->setDefaultSectionSize(23);
  tabla->verticalHeader()->setDefaultAlignment(Qt::AlignCenter);
  auto* x = menor("");
  x->setFixedWidth(588);
  auto pon = [=](int i) {
    *cual = i;
    auto& m = M[i];
    const int n = std::min<int>(7, m.filas.size());
    tabla->clear();
    tabla->setColumnCount(m.columnas.size());
    tabla->setRowCount(n);
    tabla->setHorizontalHeaderLabels(m.columnas);
    for (int f = 0; f < n; f++)
      for (int c = 0; c < std::min(m.columnas.size(), m.filas[f].size()); c++) {
        auto* q = new QTableWidgetItem(m.filas[f][c]);
        q->setTextAlignment(Qt::AlignCenter);
        if (m.filas[f][c].isEmpty() || m.filas[f][c] == "-99.9") q->setBackground(colores().avisoF);
        tabla->setItem(f, c, q);
      }
    tabla->horizontalHeader()->setSectionResizeMode(m.columnas.size() < 7 ? QHeaderView::Stretch : QHeaderView::ResizeToContents);
    tabla->setFixedSize(588, 23 * n + tabla->horizontalHeader()->sizeHint().height() + 4 + (m.columnas.size() < 7 ? 0 : 14));
    x->setText(m.explica + (m.filas.size() > 7 ? QString(" El ejemplo completo tiene %1 filas.").arg(m.filas.size()) : ""));
    x->setMinimumHeight(x->heightForWidth(588));
    if (ajusta) ajusta();
  };
  if (M.size() > 1) {
    QStringList n;
    for (auto& m : M) n << m.nombre;
    auto* s = new Segmentos(n);
    v->addWidget(s, 0, Qt::AlignLeft);
    QObject::connect(s, &Segmentos::cambia, d, pon);
  }
  v->addWidget(tabla);
  v->addWidget(x);
  pon(*cual);
  return d;
}
static QString texto_ejemplo(const Muestra& m, QChar sep) {
  QStringList l;
  if (m.nombre != "Año, mes y día") l << m.columnas.join(sep);
  for (auto& f : m.filas) l << f.join(sep);
  return l.join('\n') + '\n';
}
static void guarda_plantilla(QWidget* w, const Muestra& m) {
  const QString f = guarda_como(w, "Guardar plantilla", "Plantilla " + m.nombre.toLower() + ".csv", "CSV (*.csv)");
  if (f.isEmpty()) return;
  QFile a(f);
  const QString s = texto_ejemplo(m, m.nombre == "Año, mes y día" ? ' ' : ',');
  if (!a.open(QIODevice::WriteOnly) || a.write("\xEF\xBB\xBF" + s.toUtf8()) < 0) QMessageBox::warning(w, "Guardar plantilla", "No se pudo escribir el archivo.");
}
QWidget* ejemplo_fijo(const QVector<Muestra>& M) {
  auto* d = new QFrame;
  d->setObjectName("cuadrito");
  auto* v = caja(d, 14, 8);
  auto* h = new QHBoxLayout;
  auto* t = new QLabel("Así deben venir sus datos");
  t->setObjectName("subtitulo");
  h->addWidget(t, 1);
  auto cual = std::make_shared<int>(0);
  h->addWidget(boton(d, "tabla", "Copiar", [M, cual] { QApplication::clipboard()->setText(texto_ejemplo(M[*cual], '\t')); }));
  h->addWidget(boton(d, "guardar", "Guardar plantilla…", [d, M, cual] { guarda_plantilla(d->window(), M[*cual]); }));
  v->addLayout(h);
  v->addWidget(cuadro_ejemplo(M, cual, {}));
  return d;
}
void ventana_ejemplo(QWidget* junto, const QVector<Muestra>& M, std::function<void(int)> usar) {
  if (M.isEmpty()) return;
  auto* d = new QFrame(junto->window(), Qt::Popup);
  d->setObjectName("cuadrito");
  d->setAttribute(Qt::WA_DeleteOnClose);
  d->setAccessibleName("Ejemplo de datos");
  auto* v = caja(d, 14, 8);
  auto* t = new QLabel(M.size() > 1 ? "Así deben venir sus datos" : "Ejemplo: " + M[0].nombre.toLower());
  t->setObjectName("subtitulo");
  v->addWidget(t);
  auto cual = std::make_shared<int>(0);
  v->addWidget(cuadro_ejemplo(M, cual, [d] { d->adjustSize(); }));
  auto* h = new QHBoxLayout;
  h->addWidget(boton(d, "tabla", "Copiar", [d, M, cual] {
    QApplication::clipboard()->setText(texto_ejemplo(M[*cual], '\t'));
    d->close();
  }));
  h->addWidget(boton(d, "guardar", "Guardar plantilla…", [=] {
    QWidget* w = junto->window();
    const Muestra m = M[*cual];
    d->close();
    guarda_plantilla(w, m);
  }));
  h->addStretch();
  if (usar)
    h->addWidget(boton(d, "ok", "Usar estos datos", [=] {
      const int i = *cual;
      d->close();
      usar(i);
    }, true));
  v->addLayout(h);
  d->adjustSize();
  QPoint q = junto->mapToGlobal(QPoint(0, junto->height() + 4));
  const QRect s = junto->screen()->availableGeometry();
  q.setX(std::clamp(q.x(), s.left() + 4, std::max(s.left() + 4, s.right() - d->width() - 4)));
  if (q.y() + d->height() > s.bottom()) q.setY(std::max(s.top() + 4, junto->mapToGlobal(QPoint(0, 0)).y() - d->height() - 4));
  d->move(q);
  d->show();
}
}  // namespace ys
