#include "vista_resultado.h"
#include <QAbstractTableModel>
#include <QApplication>
#include <QClipboard>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QPushButton>
#include <QVBoxLayout>
#include <cmath>
#include "../projects/proyecto.h"
#include "../visualization/formula.h"
#include "../visualization/grafica.h"
#include "../visualization/tema.h"
#include "ajustes.h"
#include "hojas.h"
namespace ys {
class ModeloSalida : public QAbstractTableModel {
 public:
  json t;
  bool rot;
  ModeloSalida(const json& x, QObject* p) : QAbstractTableModel(p), t(x), rot(x.contains("rotulos") && !x["rotulos"].empty()) {}
  int rowCount(const QModelIndex& = {}) const override { return t["filas"].size(); }
  int columnCount(const QModelIndex& = {}) const override { return t["columnas"].size() + rot; }
  QVariant data(const QModelIndex& i, int r) const override {
    if (rot && i.column() == 0) return r == Qt::DisplayRole ? QVariant(qs(t["rotulos"][i.row()])) : QVariant();
    if (r == Qt::TextAlignmentRole) return int(Qt::AlignRight | Qt::AlignVCenter);
    if (r != Qt::DisplayRole) return {};
    auto& v = t["filas"][i.row()][i.column() - rot];
    if (v.is_null()) return "–";
    std::string id = t["columnas"][i.column() - rot]["id"];
    double x = v;
    if (id == "anio" || id == "dia" || id == "a") return QString::number((long long)x);
    if (id == "f" && x > 1e7) {  // fecha AAAAMMDD
      long long f = x;
      return QString("%1/%2/%3").arg(f % 100, 2, 10, QChar('0')).arg(f / 100 % 100, 2, 10, QChar('0')).arg(f / 10000);
    }
    return numero_es(x, 5);
  }
  QVariant headerData(int s, Qt::Orientation o, int r) const override {
    if (r != Qt::DisplayRole) return {};
    if (o == Qt::Vertical) return s + 1;
    if (rot && s == 0) return "";
    auto& c = t["columnas"][s - rot];
    QString u = qs(c["unidad"]);
    return qs(c["nombre"]) + (u.isEmpty() ? "" : "\n" + u);
  }
};

QAbstractTableModel* modelo_salida(const json& t, QObject* p) { return new ModeloSalida(t, p); }


VistaResultado::VistaResultado(QWidget* p) : QWidget(p) {
  auto* v = new QVBoxLayout(this);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(0);
  estado_ = new QLabel;
  estado_->setContentsMargins(18, 7, 18, 7);
  estado_->setWordWrap(true);
  estado_->hide();
  v->addWidget(estado_);
  h_ = new Hojas;
  v->addWidget(h_, 1);
}
void VistaResultado::pon_estado(const QString& e, const QString& x) {
  e_ = e;
  estado_->setVisible(e == "desactualizado");
  if (e != "desactualizado") return;
  Insignia i = insignia_estado(e);
  estado_->setText(x.isEmpty() ? "Los datos cambiaron. Pulse F5 para calcular otra vez." : x);
  estado_->setStyleSheet(QString("background:%1;color:%2;font-weight:600").arg(i.fondo.name(), i.tinta.name()));
}
void VistaResultado::vacia(const json& f) {
  r_ = nullptr;
  pon_estado("");
  h_->limpia();
  h_->cabecera(qs(f["nombre"]), qs(f["proposito"]));
  auto* q = new QFrame;
  q->setObjectName("tarjeta");
  auto* v = new QVBoxLayout(q);
  v->setContentsMargins(20, 14, 20, 16);
  v->addWidget(menor("Ecuación"));
  v->addWidget(new Formula(qs(f["ecuacion"]), 21));
  h_->agrega(q);
  QVector<Cifra> d;
  for (auto& e : f["entradas"]) {
    if (e["tipo"] == "opcion" || (e.contains("opcional") && e["opcional"].is_boolean() && e["opcional"].get<bool>())) continue;
    d.push_back({qs(e["nombre"]), qs(e["unidad"]).isEmpty() ? (e["tipo"] == "tabla" ? "tabla" : e["tipo"] == "lista" ? "serie" : e["tipo"] == "texto" ? "texto" : "número") : qs(e["unidad"]), "", {}});
  }
  if (!d.isEmpty()) h_->lista("Qué necesita", d);
  auto junta = [&](const char* k) {
    QVector<Cifra> o;
    for (auto& x : f[k]) o.push_back({qs(x), "", "", {}});
    return o;
  };
  if (!f["supuestos"].empty()) h_->lista("Qué supone", junta("supuestos"));
  if (!f["limites"].empty()) h_->lista("Límites", junta("limites"));
  auto* b = new QWidget;
  auto* h = new QHBoxLayout(b);
  h->setContentsMargins(0, 6, 0, 0);
  h->addWidget(boton(b, "calc", "Verlo con datos de ejemplo", [this] { emit ejemplo(); }));
  h->addWidget(menor("Complete los datos de la derecha y pulse Calcular (F5)."), 1);
  h_->agrega(b);
  h_->fin();
}
void VistaResultado::pon(const json& r, const json& f, const QString& s) {
  r_ = r;
  pon_estado(qs(r["estado"]));
  h_->limpia();
  h_->apunta(qs(r["nombre"]), r);
  h_->cabecera(qs(r["nombre"]), s.isEmpty() && f.is_object() ? qs(f["proposito"]) : s, qs(r["estado"]));
  h_->avisos(r["avisos"]);
  // El valor principal primero; si son muchos, los demás van en una lista
  std::vector<json> V;
  const std::string pr = r.value("principal", "");
  for (auto& x : r["valores"])
    if (x["id"] == pr) V.insert(V.begin(), x);
    else V.push_back(x);
  auto cifra = [](const json& x, int n) { return Cifra{qs(x["nombre"]), x["v"].is_number() ? numero_es(x["v"], n) : "–", qs(x["unidad"]), {}}; };
  QVector<Cifra> c, l;
  for (size_t i = 0; i < V.size(); i++) (i < (V.size() > 10 ? 6 : 10) ? c : l).push_back(cifra(V[i], i ? 4 : 5));
  if (!c.isEmpty()) h_->cifras(c, 150);
  const size_t ng = r["graficos"].size();
  for (size_t i = 0; i < ng; i++) h_->grafica(r["graficos"][i], r["tablas"], ng == 1, ng == 1 ? 360 : 280);
  if (!l.isEmpty()) {
    h_->seccion("Más valores");
    const int n = l.size() > 16 ? 3 : l.size() > 8 ? 2 : 1, k = (l.size() + n - 1) / n;
    for (int i = 0; i < n; i++) h_->lista("", l.mid(i * k, k));
  }
  for (auto& t : r["tablas"])
    if (!ng || (t["filas"].size() <= 12 && t["columnas"].size() <= 7 && r["tablas"].size() <= 2))
      h_->tabla(t, true, ng ? 12 : 18);
    else
      h_->guarda_tabla(t);
  if (auto A = aportes(r); !A.empty()) {
    h_->seccion("Seguir");
    auto* w = new QWidget;
    auto* h = new QHBoxLayout(w);
    h->setContentsMargins(0, 0, 0, 0);
    auto* b = boton(w, "mas", "Usar este resultado en el proyecto", {});
    connect(b, &QPushButton::clicked, this, [this, b] { menu_aportes(b->mapToGlobal(QPoint(0, b->height()))); });
    h->addWidget(b);
    h->addWidget(menor("Los métodos que lo piden lo reciben solos."), 1);
    h_->agrega(w);
  }
  h_->fin();
}
bool VistaResultado::copia() {
  if (!r_.is_object()) return false;
  QString o;
  QChar dec = QLocale::system().decimalPoint().at(0);
  for (auto& x : r_["valores"])
    o += qs(x["nombre"]) + '\t' +
         (x["v"].is_null() ? QString() : QString::number(x["v"].get<double>(), 'g', 10).replace('.', dec)) + '\t' +
         qs(x["unidad"]) + '\n';
  QApplication::clipboard()->setText(o);
  return true;
}
void VistaResultado::menu_aportes(QPoint g) {
  QMenu m;
  for (auto& a : aportes(r_)) {
    QString e = QString::fromStdString(a.etiqueta), d = QString::fromStdString(a.dato);
    json v = a.valor;
    m.addAction(e + (v.is_number() ? ": " + numero_es(v, 4) : ""), [this, d, e, v] { emit usar(d, e, v); });
  }
  m.exec(g);
}
}  // namespace ys
