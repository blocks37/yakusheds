// YakuSheds · Lo que sale del proyecto: el libro de Excel, y cuánto puede variar un resultado.
#include <QApplication>
#include <QBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QUrl>
#include <cmath>
#include "../modeling/incertidumbre.h"
#include "../reports/oficina.h"
#include "../visualization/grafica.h"
#include "../visualization/tema.h"
#include "ajustes.h"
#include "formulario.h"
#include "hojas.h"
#include "tareas.h"
#include "ventana.h"
#include "vista_resultado.h"
namespace ys {
bool Ventana::exporta_excel(const QString& ruta) {
  QVector<HojaXlsx> H;
  auto valores = [&](const QString& nombre, const json& r, const QStringList& antes) {
    HojaXlsx h{nombre, {"Resultado", "Valor", "Unidad"}, {}, {}};
    for (auto& a : antes) h.antes << a;
    for (auto& v : r["valores"]) h.filas.push_back({v["nombre"], v["v"], v["unidad"]});
    H << h;
  };
  auto tabla = [&](const QString& nombre, const json& t) {
    if (t["filas"].empty()) return;
    HojaXlsx h{nombre, {}, {}, {qs(t["nombre"])}};
    const bool rot = t.contains("rotulos") && !t["rotulos"].empty();
    if (rot) h.cabecera << "Nombre";
    for (auto& c : t["columnas"]) h.cabecera << qs(c["nombre"]) + (qs(c["unidad"]).isEmpty() ? "" : " (" + qs(c["unidad"]) + ")");
    size_t i = 0;
    for (auto& f : t["filas"]) {
      std::vector<json> q;
      if (rot) q.push_back(i < t["rotulos"].size() ? t["rotulos"][i] : json(""));
      for (auto& x : f) q.push_back(x);
      h.filas.push_back(q);
      i++;
    }
    H << h;
  };
  const json& c = p_.j["cuenca"];
  if (c.is_object()) {
    const json& r = c.contains("morfologia") ? c["morfologia"] : c;
    valores("Cuenca", r, {qs(c["nombre_propio"]), "Salida: E " + numero_es(c["salida"]["x"], 9) + ", N " + numero_es(c["salida"]["y"], 9)});
    for (auto& t : r["tablas"]) tabla(qs(t["nombre"]), t);
  }
  for (auto [k, n] : {std::pair{"crecidas", "Crecidas"}, {"caudales", "Caudales"}})
    if (p_.j["estudios"].contains(k)) {
      const json& e = p_.j["estudios"][k]["resultado"];
      if (e["resumen"].contains("tablas"))
        for (auto& t : e["resumen"]["tablas"]) tabla(QString(n) + " " + qs(t["nombre"]).toLower(), t);
      for (auto& q : e["pasos"])
        for (auto& t : q["resultado"]["tablas"]) tabla(QString(n) + " " + qs(t["nombre"]).toLower(), t);
    }
  for (auto& r : p_.j["resultados"]) {
    const QString id = qs(r["id"]);
    valores(id + " " + qs(r["resultado"]["nombre"]), r["resultado"], {qs(r["resultado"]["nombre"]), "Calculado el " + qs(r["fecha"]).replace('T', ' ')});
    for (auto& t : r["resultado"]["tablas"]) tabla(id + " " + qs(t["nombre"]), t);
  }
  if (H.isEmpty()) {
    dice("El proyecto todavía no tiene resultados para exportar.");
    return false;
  }
  const QString f = !ruta.isEmpty() ? ruta : guarda_como(this, "Exportar a Excel", qs(p_.j["nombre"]) + ".xlsx", "Excel (*.xlsx)");
  if (f.isEmpty()) return false;
  QApplication::setOverrideCursor(Qt::WaitCursor);
  try {
    escribe_xlsx(H, f);
    QApplication::restoreOverrideCursor();
    dice(QString("Libro guardado, con %1 hojas").arg(H.size()));
    if (ruta.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(f));
    return true;
  } catch (const Error& e) {
    QApplication::restoreOverrideCursor();
    falla("No se pudo exportar", e);
  }
  return false;
}
void Ventana::varia() {
  auto* d = doc();
  if (!d) return dice("Abra primero un método y calcúlelo. Después podrá ver cuánto puede variar su resultado.");
  if (!d->vista->resultado().is_object() || d->vista->estado() == "desactualizado") return dice("Calcule primero con F5.");
  const json r = d->vista->resultado();
  const Ficha& fi = Registro::uno().busca(ss(d->metodo)).ficha;
  QDialog q(this);
  q.setWindowTitle("¿Cuánto puede variar? " + QString::fromStdString(fi.nombre));
  q.resize(700, 520);
  auto* v = new QVBoxLayout(&q);
  v->addWidget(menor("Marque los datos que no conoce bien y diga cuánto pueden alejarse de su valor. El programa repite el cálculo muchas veces y le da el intervalo del resultado."));
  auto* t = new QTableWidget(0, 4);
  t->setHorizontalHeaderLabels({"Dato", "Valor", "Duda (±)", "Forma"});
  t->verticalHeader()->hide();
  t->setShowGrid(false);
  t->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
  t->verticalHeader()->setDefaultSectionSize(34);
  std::vector<std::pair<std::string, double>> V;
  bool hayS = false;  // los supuestos salen marcados; si no hay ninguno, los cuatro primeros
  auto supuesto = [&](const std::string& id) { return r.contains("origenes") && r["origenes"].contains(id) && r["origenes"][id].value("origen", "") == "supuesto"; };
  for (auto& e : fi.entradas) hayS |= e.tipo == Tipo::Numero && supuesto(e.id);
  for (auto& e : fi.entradas) {
    if (e.tipo != Tipo::Numero || !r["entradas"].contains(e.id) || !r["entradas"][e.id].is_number()) continue;
    const double x = r["entradas"][e.id];
    const int i = t->rowCount();
    t->insertRow(i);
    auto* a = new QTableWidgetItem(QString::fromStdString(e.nombre + (e.unidad.empty() ? "" : ", " + e.unidad)));
    a->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
    a->setCheckState((hayS ? supuesto(e.id) : V.size() < 4) && x != 0 ? Qt::Checked : Qt::Unchecked);
    t->setItem(i, 0, a);
    auto* b = new QTableWidgetItem(numero_es(x, 6));
    b->setFlags(Qt::ItemIsEnabled);
    t->setItem(i, 1, b);
    t->setItem(i, 2, new QTableWidgetItem(QString::number(std::fabs(x) * .1, 'g', 3)));
    auto* k = new QComboBox;
    k->addItem("Normal: ± es la desviación", "normal");
    k->addItem("Uniforme: cualquiera dentro", "uniforme");
    k->addItem("Triangular: más probable al centro", "triangular");
    if (x > 0) k->addItem("Lognormal: solo positivos", "lognormal");
    t->setCellWidget(i, 3, k);
    V.push_back({e.id, x});
  }
  t->setColumnWidth(1, 90);
  t->setColumnWidth(2, 90);
  t->setColumnWidth(3, 250);
  if (V.empty()) return dice("Este método no tiene datos sueltos que puedan variar: todos son series o tablas.");
  v->addWidget(t, 1);
  auto* f = new QFormLayout;
  auto* sal = new QComboBox;
  for (auto& x : r["valores"])
    if (x["v"].is_number()) sal->addItem(qs(x["nombre"]) + (qs(x["unidad"]).isEmpty() ? "" : ", " + qs(x["unidad"])), qs(x["id"]));
  if (int i = sal->findData(qs(r.value("principal", json("")))); i >= 0) sal->setCurrentIndex(i);
  auto* an = new QComboBox;
  an->addItem("Intervalo del resultado (Monte Carlo)", "monte_carlo");
  an->addItem("Qué dato pesa más (Sobol)", "sobol");
  an->addItem("Qué dato pesa más, rápido (Morris)", "morris");
  auto* n = new QSpinBox;
  n->setButtonSymbols(QAbstractSpinBox::NoButtons);
  n->setRange(20, 200000);
  n->setValue(2000);
  connect(an, &QComboBox::currentIndexChanged, n, [n, an] { n->setValue(an->currentData() == "morris" ? 40 : an->currentData() == "sobol" ? 1000 : 2000); });
  f->addRow("Resultado", sal);
  f->addRow("Análisis", an);
  f->addRow("Muestras", n);
  v->addLayout(f);
  auto* fa = new QLabel;
  fa->setObjectName("error");
  fa->setWordWrap(true);
  fa->hide();
  v->addWidget(fa);
  auto* b = new QDialogButtonBox(QDialogButtonBox::Cancel);
  b->addButton("Calcular", QDialogButtonBox::AcceptRole);
  v->addWidget(b);
  json pd;
  connect(b, &QDialogButtonBox::rejected, &q, &QDialog::reject);
  connect(b, &QDialogButtonBox::accepted, &q, [&] {
    json w = json::array();
    for (int i = 0; i < t->rowCount(); i++) {
      if (t->item(i, 0)->checkState() != Qt::Checked) continue;
      bool ok;
      const double s = lee_numero(t->item(i, 2)->text(), &ok), x = V[i].second;
      if (!ok || s <= 0) {
        fa->setText("Revise la duda de «" + t->item(i, 0)->text() + "»: debe ser un número mayor que cero.");
        return fa->show();
      }
      const std::string di = ss(static_cast<QComboBox*>(t->cellWidget(i, 3))->currentData().toString());
      if (di == "uniforme") w.push_back({{"id", V[i].first}, {"dist", di}, {"a", x - s}, {"b", x + s}});
      else if (di == "triangular") w.push_back({{"id", V[i].first}, {"dist", di}, {"a", x - s}, {"b", x}, {"c", x + s}});
      else w.push_back({{"id", V[i].first}, {"dist", di}, {"a", x}, {"b", s}});
    }
    if (w.empty()) {
      fa->setText("Marque al menos un dato.");
      return fa->show();
    }
    pd = {{"metodo", ss(d->metodo)}, {"datos", d->entradas}, {"salida", ss(sal->currentData().toString())}, {"n", n->value()}, {"analisis", ss(an->currentData().toString())}, {"variables", w}};
    q.accept();
  });
  if (q.exec() != QDialog::Accepted) return;
  auto o = std::make_shared<json>();
  const QString ti = QString::fromStdString(fi.nombre);
  tareas_->lanza(
      "Repetir el cálculo", [o, pd](Contexto& c) { *o = incertidumbre(pd, c); },
      [this, o, ti] {
        auto* w = new QDialog(this);
        w->setAttribute(Qt::WA_DeleteOnClose);
        w->setWindowTitle("¿Cuánto puede variar? " + ti);
        w->resize(1060, 700);
        auto* v = new QVBoxLayout(w);
        v->setContentsMargins(0, 0, 0, 0);
        auto* x = new VistaResultado;
        x->pon(*o, nullptr, ti);
        v->addWidget(x);
        w->show();
      },
      [this](const Error& e) { falla("No se pudo calcular", e); });
}
}  // namespace ys
