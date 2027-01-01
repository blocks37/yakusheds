#include "tablero.h"
#include <QAbstractTableModel>
#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QTableView>
#include <QToolButton>
#include <QVBoxLayout>
#include <cmath>
#include "../data/csv.h"
#include "../visualization/grafica.h"
#include "../visualization/tema.h"
#include "ajustes.h"
#include "vista_resultado.h"
namespace ys {
Rejilla::Rejilla(int mn, int mx, QWidget* p) : QWidget(p), min_(mn), max_(mx) {
  g_ = new QGridLayout(this);
  g_->setContentsMargins(0, 0, 0, 0);
  g_->setSpacing(12);
}
void Rejilla::agrega(QWidget* w, bool a) {
  w_.push_back({w, a});
  int n = col_;
  col_ = 0;
  acomoda(n ? n : 1);
}
void Rejilla::acomoda(int n) {
  if (n == col_) return;
  for (int c = 0; c < std::max(n, col_); c++) g_->setColumnStretch(c, c < n);
  col_ = n;
  int f = 0, c = 0;
  for (auto& [w, a] : w_) {
    g_->removeWidget(w);
    if (a && c) f++, c = 0;
    g_->addWidget(w, f, c, 1, a ? n : 1);
    c += a ? n : 1;
    if (c >= n) f++, c = 0;
  }
}
void Rejilla::resizeEvent(QResizeEvent* e) {
  const int n = (int)w_.size();
  int c = std::clamp((e->size().width() + 12) / (min_ + 12), 1, std::max(1, std::min(max_, n)));
  if (par_)
    for (int q = c; q > 2; q--)
      if (n % q == 0 || n % q >= .6 * q) {
        c = q;
        break;
      }
  acomoda(c);
}

Tablero::Tablero(QWidget* p) : QScrollArea(p) {
  setWidgetResizable(true);
  setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  setObjectName("tablero");
  limpia();
}
void Tablero::limpia() {
  cuerpo_ = new QWidget;
  cuerpo_->setObjectName("cuerpo");
  v_ = new QVBoxLayout(cuerpo_);
  v_->setContentsMargins(18, 14, 18, 22);
  v_->setSpacing(11);
  r_ = nullptr;
  gr_.clear();
  setWidget(cuerpo_);
}
void Tablero::fin() { v_->addStretch(1); }
void Tablero::agrega(QWidget* w) {
  r_ = nullptr;
  v_->addWidget(w);
}
void Tablero::cabecera(const QString& t, const QString& s, const QString& e) {
  auto* w = new QWidget;
  auto* h = new QHBoxLayout(w);
  h->setContentsMargins(0, 0, 0, 0);
  auto* q = new QVBoxLayout;
  q->setSpacing(2);
  auto* l = new QLabel(t);
  l->setObjectName("titulo");
  l->setWordWrap(true);
  q->addWidget(l);
  if (!s.isEmpty()) {
    auto* m = new QLabel(s);
    m->setObjectName("menor");
    m->setWordWrap(true);
    q->addWidget(m);
  }
  h->addLayout(q, 1);
  if (!e.isEmpty()) {
    Insignia i = insignia_estado(e);
    auto* b = new QLabel(i.texto);
    b->setStyleSheet(QString("background:%1;color:%2;border-radius:4px;padding:4px 9px;font-weight:600").arg(i.fondo.name(), i.tinta.name()));
    h->addWidget(b, 0, Qt::AlignTop);
  }
  agrega(w);
}
QWidget* Tablero::seccion(const QString& t, const QString& s, const QString& o, std::function<void()> f) {
  auto* w = new QWidget;
  auto* h = new QHBoxLayout(w);
  h->setContentsMargins(0, 10, 0, 0);
  auto* q = new QVBoxLayout;
  q->setSpacing(1);
  auto* l = new QLabel(t);
  l->setObjectName("subtitulo");
  q->addWidget(l);
  if (!s.isEmpty()) {
    auto* m = new QLabel(s);
    m->setObjectName("menor");
    m->setWordWrap(true);
    q->addWidget(m);
  }
  h->addLayout(q, 1);
  if (!o.isEmpty()) {
    auto* b = new QPushButton(o);
    b->setObjectName("enlace");
    b->setCursor(Qt::PointingHandCursor);
    connect(b, &QPushButton::clicked, this, [f] { f(); });
    h->addWidget(b, 0, Qt::AlignBottom);
  }
  agrega(w);
  return w;
}
Rejilla* Tablero::rejilla(int mn, int mx) {
  if (!r_ || r_->property("min").toInt() != mn) {
    auto* r = new Rejilla(mn, mx);
    r->setProperty("min", mn);
    v_->addWidget(r);
    r_ = r;
  }
  return r_;
}
void Tablero::frase(const QString& h) {
  auto* l = new QLabel(h);
  l->setObjectName("frase");
  l->setWordWrap(true);
  l->setTextInteractionFlags(Qt::TextSelectableByMouse);
  agrega(l);
}
void Tablero::cifras(const QVector<Cifra>& c, int mn) {
  auto* r = new Rejilla(mn, 8);
  r->parejas();
  int k = 0;
  const auto& S = colores().series;
  for (auto& x : c) {
    auto* w = new QFrame;
    w->setObjectName("dato");
    w->setStyleSheet(QString("QFrame#dato{border-left:3px solid %1}").arg(S[k++ % S.size()].name()));
    auto* q = new QVBoxLayout(w);
    q->setContentsMargins(12, 7, 10, 8);
    q->setSpacing(0);
    auto* n = new QLabel(x.nombre);
    n->setObjectName("menor");
    n->setWordWrap(true);
    q->addWidget(n);
    q->addStretch();
    auto* v = new QLabel(x.valor.toHtmlEscaped() + (x.unidad.isEmpty() ? "" : "<span style='font-size:12px;font-weight:400;color:" + colores().tinta2.name() + "'>&nbsp;" + x.unidad.toHtmlEscaped() + "</span>"));
    v->setObjectName("cifra");
    v->setTextFormat(Qt::RichText);
    v->setTextInteractionFlags(Qt::TextSelectableByMouse);
    q->addWidget(v);
    if (!x.nota.isEmpty()) w->setToolTip(x.nota);
    r->agrega(w);
  }
  agrega(r);
}
void Tablero::lista(const QString& t, const QVector<Cifra>& c) {
  auto* w = new QFrame;
  w->setObjectName("tarjeta");
  auto* g = new QGridLayout(w);
  g->setContentsMargins(16, 12, 16, 14);
  g->setVerticalSpacing(6);
  if (!t.isEmpty()) {
    auto* l = new QLabel(t);
    l->setObjectName("seccion");
    g->addWidget(l, 0, 0, 1, 2);
  }
  int f = 1;
  for (auto& x : c) {
    auto* a = new QLabel(x.nombre);
    a->setObjectName("menor");
    a->setWordWrap(true);
    if (x.valor.isEmpty()) {
      a->setText("•  " + x.nombre);
      a->setTextInteractionFlags(Qt::TextSelectableByMouse);
      g->addWidget(a, f++, 0, 1, 2);
      continue;
    }
    auto* b = new QLabel(x.valor + (x.unidad.isEmpty() ? "" : " " + x.unidad));
    b->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    b->setTextInteractionFlags(Qt::TextSelectableByMouse);
    QFont q = b->font();
    q.setWeight(QFont::DemiBold);
    b->setFont(q);
    if (!x.nota.isEmpty()) a->setToolTip(x.nota);
    g->addWidget(a, f, 0);
    g->addWidget(b, f++, 1);
  }
  g->setColumnStretch(0, 1);
  g->setRowStretch(f, 1);
  rejilla(300, 3)->agrega(w);
}
static void amplia(QWidget* p, const json& g, const json& t) {
  QDialog d(p->window());
  d.setWindowTitle(QString::fromStdString(g["titulo"]));
  d.resize(1100, 700);
  auto* v = new QVBoxLayout(&d);
  auto* w = new Grafica;
  w->pon(g, t);
  v->addWidget(w);
  d.exec();
}
std::pair<QFrame*, Grafica*> carta(const json& g, const json& tablas, int alto, std::function<void()> amplia) {
  auto* w = new QFrame;
  w->setObjectName("tarjeta");
  auto* q = new QVBoxLayout(w);
  q->setContentsMargins(10, 6, 8, 6);
  q->setSpacing(0);
  auto* h = new QHBoxLayout;
  h->setSpacing(0);
  auto* l = new QLabel(QString::fromStdString(g["titulo"]));
  l->setObjectName("seccion");
  l->setToolTip(l->text());
  l->setMinimumWidth(40);
  l->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  h->addWidget(l, 1);
  auto* x = new Grafica;
  x->sin_titulo(true);
  x->pon(g, tablas);
  if (alto)
    x->setFixedHeight(alto);
  else
    x->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  auto b = [&](const char* ic, const char* t) {
    auto* k = new QToolButton;
    k->setObjectName("mini");
    k->setIcon(icono_color(ic));
    k->setIconSize({17, 17});
    k->setToolTip(t);
    k->setAccessibleName(t);
    h->addWidget(k);
    return k;
  };
  if (x->animable()) QObject::connect(b("calcular", "Verla paso a paso"), &QToolButton::clicked, x, &Grafica::reproduce);
  auto* c = b("copiar", "Copiar o guardar esta figura");
  c->setPopupMode(QToolButton::InstantPopup);
  auto* m = new QMenu(c);
  m->addAction(icono_color("imagen"), "Copiar la imagen", x, &Grafica::copia_imagen);
  m->addAction(icono_color("tabla"), "Copiar los datos para Excel", x, &Grafica::copia_datos);
  m->addAction(icono_color("guardar"), "Guardar la figura…", x, &Grafica::guarda_dialogo);
  c->setMenu(m);
  if (amplia) QObject::connect(b("ampliar", "Verla en grande"), &QToolButton::clicked, x, [amplia] { amplia(); });
  q->addLayout(h);
  q->addWidget(x, 1);
  return {w, x};
}
Grafica* Tablero::grafica(const json& g, const json& tablas, bool ancha, int alto) {
  const int k = gr_.size();
  auto [w, x] = carta(g, tablas, alto, [this, g, tablas, k] {
    if (amplia)
      amplia(k);
    else
      ys::amplia(this, g, tablas);
  });
  rejilla(330, 3)->agrega(w, ancha);
  gr_.push_back(x);
  return x;
}
void Tablero::tabla(const json& t, bool ancha, int filas) {
  auto* w = new QFrame;
  w->setObjectName("tarjeta");
  auto* q = new QVBoxLayout(w);
  q->setContentsMargins(4, 4, 4, 4);
  q->addWidget(tabla_resultado(t, filas));
  rejilla(330, 3)->agrega(w, ancha);
}
void Tablero::avisos(const json& a) {
  auto* w = new QWidget;
  auto* v = new QVBoxLayout(w);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(5);
  int n = 0;
  auto& c = colores();
  for (auto& x : a) {
    std::string k = x["nivel"];
    auto* f = new QFrame;
    f->setObjectName("aviso");
    if (k != "nota")
      f->setStyleSheet(QString("#aviso{background:%1;border-radius:5px}").arg((k == "grave" ? c.errorF : c.avisoF).name()));
    auto* h = new QHBoxLayout(f);
    h->setContentsMargins(k == "nota" ? 0 : 10, k == "nota" ? 0 : 7, 10, k == "nota" ? 0 : 7);
    h->setSpacing(8);
    auto* i = new QLabel;
    i->setPixmap(icono(k == "nota" ? "ayuda" : "aviso", k == "grave" ? c.error : k == "aviso" ? c.aviso : c.tinta2).pixmap(17));
    h->addWidget(i, 0, Qt::AlignTop);
    auto* l = new QLabel((k == "grave" ? "<b>No adoptar.</b> " : "") + QString::fromStdString(x["texto"]).toHtmlEscaped());
    l->setWordWrap(true);
    l->setTextInteractionFlags(Qt::TextSelectableByMouse);
    h->addWidget(l, 1);
    v->addWidget(f);
    n++;
  }
  if (n)
    agrega(w);
  else
    delete w;
}
void Tablero::texto(const QString& h) {
  auto* l = new QLabel(h);
  l->setWordWrap(true);
  l->setOpenExternalLinks(true);
  l->setTextInteractionFlags(Qt::TextBrowserInteraction);
  agrega(l);
}
void Tablero::vacio(const QString& ic, const QString& t, const QString& x, const QString& o, std::function<void()> f, QWidget* extra) {
  limpia();
  v_->addStretch(2);
  auto* i = new QLabel;
  i->setPixmap(icono_color(ic).pixmap(54));
  v_->addWidget(i, 0, Qt::AlignHCenter);
  auto* l = new QLabel(t);
  l->setObjectName("titulo");
  v_->addWidget(l, 0, Qt::AlignHCenter);
  auto* m = new QLabel(x);
  m->setObjectName("menor");
  m->setWordWrap(true);
  m->setAlignment(Qt::AlignCenter);
  m->setFixedWidth(470);
  m->setMinimumHeight(m->heightForWidth(470));
  v_->addWidget(m, 0, Qt::AlignHCenter);
  if (!o.isEmpty()) {
    auto* b = new QPushButton(o);
    b->setObjectName("principal");
    connect(b, &QPushButton::clicked, this, [f] { f(); });
    v_->addWidget(b, 0, Qt::AlignHCenter);
  }
  if (extra) {
    v_->addSpacing(16);
    v_->addWidget(extra, 0, Qt::AlignHCenter);
  }
  v_->addStretch(3);
}

QString texto_tabla(const json& t) {
  const QChar dec = QLocale::system().decimalPoint().at(0);
  const bool rot = t.contains("rotulos") && !t["rotulos"].empty();
  QString o = rot ? "Nombre" : "";
  int k = rot;
  for (auto& c : t["columnas"]) {
    if (k++) o += '\t';
    std::string u = c["unidad"];
    o += QString::fromStdString(c["nombre"].get<std::string>() + (u.empty() ? "" : " (" + u + ")"));
  }
  for (size_t i = 0; i < t["filas"].size(); i++) {
    o += '\n';
    k = rot;
    if (rot) o += QString::fromStdString(t["rotulos"][i]);
    for (auto& x : t["filas"][i]) {
      if (k++) o += '\t';
      if (x.is_number()) o += QString::number(x.get<double>(), 'g', 10).replace('.', dec);
    }
  }
  return o;
}
void guarda_csv(QWidget* p, const json& t) {
  QString f = guarda_como(p, "Exportar tabla", QString::fromStdString(t["nombre"]) + ".csv", "CSV (*.csv)");
  if (f.isEmpty()) return;
  const bool coma = QLocale::system().decimalPoint() == ",";
  std::string s = a_csv(t, coma ? ';' : ',', coma ? ',' : '.');
  QFile a(f);
  if (!a.open(QIODevice::WriteOnly) || a.write(s.data(), s.size()) != (qint64)s.size())
    QMessageBox::warning(p, "Exportar tabla", "No se pudo escribir el archivo. ¿Está abierto en Excel?");
}
QWidget* tabla_resultado(const json& t, int filas) {
  auto* w = new QWidget;
  auto* v = new QVBoxLayout(w);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(0);
  auto* h = new QHBoxLayout;
  h->setContentsMargins(12, 6, 6, 4);
  auto* l = new QLabel(QString::fromStdString(t["nombre"]));
  l->setObjectName("seccion");
  h->addWidget(l, 1);
  for (int k = 0; k < 2; k++) {
    auto* b = new QToolButton;
    b->setIcon(icono(k ? "guardar" : "tabla", colores().tinta2));
    b->setToolTip(k ? "Guardar como CSV" : "Copiar para Excel");
    b->setAccessibleName(b->toolTip());
    QObject::connect(b, &QToolButton::clicked, w, [w, t, k] {
      if (k)
        guarda_csv(w, t);
      else
        QApplication::clipboard()->setText(texto_tabla(t));
    });
    h->addWidget(b);
  }
  v->addLayout(h);
  auto* q = new QTableView;
  auto* m = modelo_salida(t, q);
  q->setModel(m);
  q->setShowGrid(false);
  q->setAlternatingRowColors(true);
  q->setWordWrap(false);
  q->setSelectionBehavior(QAbstractItemView::SelectRows);
  q->verticalHeader()->hide();
  q->verticalHeader()->setDefaultSectionSize(25);
  q->setAccessibleName(QString::fromStdString(t["nombre"]));
  // Las primeras filas bastan para saber el ancho
  QFontMetrics fm(q->font());
  for (int c = 0; c < m->columnCount(); c++) {
    int a = 0;
    for (auto& s : m->headerData(c, Qt::Horizontal).toString().split('\n')) a = std::max(a, fm.horizontalAdvance(s));
    for (int i = 0; i < std::min(60, m->rowCount()); i++) a = std::max(a, fm.horizontalAdvance(m->index(i, c).data().toString()));
    q->setColumnWidth(c, std::clamp(a + 26, 60, 340));
  }
  q->horizontalHeader()->setStretchLastSection(m->columnCount() < 5);
  const int n = std::min(filas, std::max(1, m->rowCount()));
  if (filas) q->setFixedHeight(25 * n + 50 + (m->columnCount() > 5 ? 12 : 0));
  v->addWidget(q);
  return w;
}
QVector<Cifra> cifras_de(const json& r, const std::vector<std::string>& ids, int n) {
  QVector<Cifra> o;
  for (auto& id : ids)
    for (auto& v : r["valores"])
      if (v["id"] == id)
        o.push_back({QString::fromStdString(v["nombre"]), v["v"].is_number() ? numero_es(v["v"], n) : "–", QString::fromStdString(v["unidad"]), {}});
  return o;
}
}  // namespace ys
