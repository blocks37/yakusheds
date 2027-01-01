// YakuSheds · Estaciones, límites políticos encima del mapa y sistema de coordenadas de trabajo.
#include <QApplication>
#include <QBoxLayout>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFormLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QToolButton>
#include <QTreeWidget>
#include <cmath>
#include "../geospatial/limites.h"
#include "../geospatial/productos.h"
#include "../visualization/grafica.h"
#include "../visualization/mapa.h"
#include "../visualization/tema.h"
#include "ajustes.h"
#include "formulario.h"
#include "hojas.h"
#include "tablero.h"
#include "tareas.h"
#include "ventana.h"
namespace ys {
// ---------- Tabla de estaciones: nombre, lugar y valor; las dos últimas columnas las llena el programa
enum { Nombre, Este, Norte, Alt, Valor, Dentro, Terreno, NCol };
struct TablaEstaciones : QTableWidget {
  std::shared_ptr<const Malla> m;
  std::shared_ptr<const Cuenca> c;
  bool llenando = false;
  TablaEstaciones(std::shared_ptr<const Malla> m_, std::shared_ptr<const Cuenca> c_) : QTableWidget(8, NCol), m(m_), c(c_) {
    setHorizontalHeaderLabels({"Estación", "Este o longitud", "Norte o latitud", "Altitud, m", "Valor", "En la cuenca", "Terreno, m"});
    horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    setAccessibleName("Estaciones");
    connect(this, &QTableWidget::cellChanged, this, [this](int f, int) {
      if (llenando) return;
      completa(f);
      if (f == rowCount() - 1) setRowCount(rowCount() + 1);
    });
  }
  double num(int f, int k) const {
    bool b = false;
    const double v = item(f, k) ? lee_numero(item(f, k)->text(), &b) : 0;
    return b ? v : NaN;
  }
  void pon(int f, int k, const QString& t, bool fija = false) {
    auto* i = new QTableWidgetItem(t);
    if (k != Nombre) i->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    if (fija) i->setFlags(Qt::ItemIsEnabled), i->setForeground(colores().tinta2);
    setItem(f, k, i);
  }
  bool lugar(int f, double& x, double& y) const {
    x = num(f, Este), y = num(f, Norte);
    if (std::isnan(x) || std::isnan(y)) return false;
    if (std::fabs(x) <= 180 && std::fabs(y) <= 90) a_terreno(*m, x, y);
    return true;
  }
  void completa(int f) {
    llenando = true;
    double x, y;
    QString d, z;
    try {
      if (lugar(f, x, y)) {
        const int k = m->celda_en(x, y);
        const int q = c ? c->m->celda_en(x, y) : -1;  // la cuenca lleva su propio recorte del terreno
        d = k < 0 ? "Fuera del terreno" : q >= 0 && c->dentro[q] ? "Sí" : "No";
        if (k >= 0 && !std::isnan(m->z[k])) z = numero_es(m->z[k], 5);
      }
    } catch (const Error&) {
      d = "No se entiende";
    }
    pon(f, Dentro, d, true);
    pon(f, Terreno, z, true);
    llenando = false;
  }
  // De Excel o de un CSV. Si la primera fila trae títulos, mandan; si no, se adivina por si empieza con un nombre
  void pega(QString t, int f0) {
    QStringList l = t.remove('\r').remove(QChar(0xFEFF)).split('\n');
    const QChar sep = t.contains('\t') ? '\t' : t.contains(';') ? ';' : ',';
    QList<int> orden;
    int f = std::max(0, f0);
    for (auto& s : l) {
      if (s.trimmed().isEmpty()) continue;
      QStringList p = s.split(sep);
      for (auto& q : p) q = q.trimmed().remove('"');
      if (orden.isEmpty()) {
        int nn = 0;
        for (auto& q : p) {
          bool b;
          lee_numero(q, &b);
          nn += b;
        }
        if (nn < 2 && p.size() > 2) {  // títulos
          for (auto& q : p) {
            const QString e = sin_tildes(q).toLower();
            orden << (e.startsWith("est") && !e.startsWith("este") ? Nombre : e.contains("nombre") ? Nombre : e == "x" || e.startsWith("este") || e.startsWith("lon") || e.contains("utm e") ? Este : e == "y" || e.startsWith("nor") || e.startsWith("lat") ? Norte : e == "z" || e.startsWith("alt") || e.startsWith("cota") || e.startsWith("elev") ? Alt : Valor);
          }
          continue;
        }
        bool b;
        lee_numero(p[0], &b);
        orden = b ? QList<int>{Este, Norte, Alt, Valor} : QList<int>{Nombre, Este, Norte, Alt, Valor};
      }
      if (f >= rowCount() - 1) setRowCount(f + 2);
      llenando = true;
      for (int k = 0; k < std::min(p.size(), orden.size()); k++) pon(f, orden[k], p[k]);
      llenando = false;
      completa(f++);
    }
  }
  void keyPressEvent(QKeyEvent* e) override {
    if (e->matches(QKeySequence::Paste)) return pega(QApplication::clipboard()->text(), currentRow());
    if (e->key() == Qt::Key_Delete) {
      for (auto* i : selectedItems())
        if (i->column() < Dentro) i->setText("");
      return;
    }
    QTableWidget::keyPressEvent(e);
  }
};
void Ventana::interpola() {
  auto c = la_cuenca();
  if (!malla_) {
    dice("Abra primero un terreno.");
    return;
  }
  QDialog d(this);
  d.setWindowTitle("Estaciones");
  d.resize(880, 600);
  auto* v = new QVBoxLayout(&d);
  v->addWidget(menor("Una fila por estación, con el lugar en " + QString::fromStdString(malla_->crs) + " o en grados. Puede pegar desde Excel. Si no pone la altitud, se toma del terreno."));
  auto* t = new TablaEstaciones(malla_, c);
  const json E0 = p_.j.value("estaciones", json());
  if (E0.is_object()) {
    int f = 0;
    for (auto& r : E0["filas"]) {
      if (f >= t->rowCount() - 1) t->setRowCount(f + 2);
      auto n = [&](int k) { return k < (int)r.size() && r[k].is_number() ? QLocale().toString(r[k].get<double>(), 'g', 10).remove(QLocale().groupSeparator()) : QString(); };
      t->llenando = true;
      if (E0.contains("nombres") && f < (int)E0["nombres"].size()) t->pon(f, Nombre, qs(E0["nombres"][f]));
      t->pon(f, Este, n(0)), t->pon(f, Norte, n(1)), t->pon(f, Valor, n(2)), t->pon(f, Alt, n(3));
      t->llenando = false;
      t->completa(f++);
    }
  }
  v->addWidget(t, 1);
  auto* h = new QHBoxLayout;
  h->addWidget(boton(&d, "pegar", "Pegar", [t] { t->pega(QApplication::clipboard()->text(), 0); }));
  h->addWidget(boton(&d, "importar", "Importar CSV…", [this, t] {
    const QString f = abre_archivo(this, "Estaciones", "Texto o CSV (*.csv *.txt);;Todos los archivos (*)");
    QFile a(f);
    if (f.isEmpty() || !a.open(QIODevice::ReadOnly)) return;
    t->pega(QString::fromUtf8(a.readAll()), 0);
  }));
  auto* ej = boton(&d, "ejemplo", "Ejemplo", {});
  connect(ej, &QPushButton::clicked, &d, [ej] { ventana_ejemplo(ej, {muestras_series().back()}); });
  h->addWidget(ej);
  h->addStretch(1);
  v->addLayout(h);
  auto* f = new QFormLayout;
  auto* n = new QLineEdit(E0.is_object() ? qs(E0["nombre"]) : "Lluvia media anual");
  auto* u = new QLineEdit(E0.is_object() ? qs(E0["unidad"]) : "mm");
  auto* q = new QComboBox;
  for (auto [id, x] : {std::pair{"idw", "Distancia inversa"}, {"kriging", "Kriging ordinario"}, {"spline", "Spline de lámina delgada"}, {"altitud", "Gradiente con la altitud y residuos"}}) q->addItem(x, id);
  f->addRow("Qué es el valor", n);
  f->addRow("Unidad", u);
  f->addRow("Para interpolar", q);
  v->addLayout(f);
  auto* b = new QDialogButtonBox(QDialogButtonBox::Cancel);
  b->addButton("Solo ver en el mapa", QDialogButtonBox::AcceptRole);
  auto* bi = b->addButton("Interpolar", QDialogButtonBox::AcceptRole);
  bi->setEnabled(!!c);
  if (!c) bi->setToolTip("Delimite primero una cuenca");
  bool inter = false;
  connect(bi, &QPushButton::clicked, &d, [&] { inter = true; });
  connect(b, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  connect(b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  v->addWidget(b);
  if (d.exec() != QDialog::Accepted) return;
  json filas = json::array(), nombres = json::array();
  for (int k = 0; k < t->rowCount(); k++) {
    double x, y;
    try {
      if (!t->lugar(k, x, y)) continue;
    } catch (const Error& e) {
      falla("Fila " + QString::number(k + 1), e);
      return;
    }
    const double w = t->num(k, Valor), z = t->num(k, Alt);
    auto jn = [](double a) { return std::isnan(a) ? json(nullptr) : json(a); };
    filas.push_back({t->num(k, Este), t->num(k, Norte), jn(w), jn(z)});
    const QString no = t->item(k, Nombre) ? t->item(k, Nombre)->text().trimmed() : QString();
    nombres.push_back(ss(no.isEmpty() ? "E" + QString::number(filas.size()) : no));
  }
  p_.recuerda();
  if (filas.empty())
    p_.j.erase("estaciones");
  else
    p_.j["estaciones"] = {{"nombre", ss(n->text())}, {"unidad", ss(u->text())}, {"filas", filas}, {"nombres", nombres}};
  p_.cambiado = true;
  refresca_capas();
  refresca_arbol();
  if (!inter) {
    if (!filas.empty()) espacio(HCuenca), vista_mapa(0), dice(QString("%1 estaciones en el mapa").arg(filas.size()));
    return;
  }
  interpola_con(q->currentData().toString(), q->currentText());
}
void Ventana::interpola_con(const QString& id, const QString& mn) {
  auto c = la_cuenca();
  if (!c || !p_.j.contains("estaciones")) return;
  const json& J = p_.j["estaciones"];
  std::vector<Vec> E;
  for (auto& f : J["filas"]) {
    if (!f[2].is_number()) continue;
    double x = f[0], y = f[1];
    if (std::fabs(x) <= 180 && std::fabs(y) <= 90) a_terreno(*malla_, x, y);
    E.push_back({x, y, f[2], f[3].is_number() ? f[3].get<double>() : NaN});
  }
  auto o = std::make_shared<Interpolado>();
  const std::string met = ss(id);
  const QString nom = qs(J["nombre"]), un = qs(J["unidad"]);
  tareas_->lanza(
      "Interpolar", [o, c, E, met, un](Contexto& x) { *o = interpola_estaciones(*c, E, met, {{"admite_negativos", un.contains(QChar(0xB0))}}, x); },
      [this, o, c, nom, un, mn] {
        if (la_cuenca() != c) return;
        quita_tema();
        tema_ = "interpolado";
        lTemas_->hide();
        o->mapa.nombre = ss(nom);
        o->mapa.unidad = ss(un);
        mapa_->pon_tema(tematico(o->mapa, c->m));
        espacio(HCuenca);
        izq_->setCurrentIndex(2);
        auto num = [&](const char* k) { return o->detalle.contains(k) && o->detalle[k].is_number() ? numero_es(o->detalle[k], 4) : QString("–"); };
        resumenT_->addWidget(seccion(mn));
        resumenT_->addWidget(menor("Media en la cuenca: <b>" + num("media") + " " + un + "</b>"));
        if (o->detalle.contains("gradiente")) {
          auto& e = o->detalle["gradiente"];
          resumenT_->addWidget(menor("Cambia " + numero_es(e["por_100_m"], 3) + " " + un + " cada 100 m de altitud (R² = " + numero_es(e["r2"], 2) + ")."));
        }
        if (o->detalle.contains("variograma")) {
          auto& e = o->detalle["variograma"];
          resumenT_->addWidget(menor("Variograma esférico: pepita " + numero_es(e["pepita"], 3) + ", meseta " + numero_es(e["meseta"], 3) + ", alcance " + numero_es(e["alcance_km"], 3) + " km."));
        }
        if (o->detalle.contains("error_cuadratico"))
          resumenT_->addWidget(menor("Quitando una estación cada vez, el error cuadrático es de " + num("error_cuadratico") + " " + un + "."));
        resumenT_->addWidget(boton(this, "cruz", "Quitar el mapa", [this] { quita_tema(); }));
        cTex_->setCurrentIndex(1);
      },
      [this](const Error& e) { falla("No se pudo interpolar", e); });
}
CapaPropia Ventana::capa_estaciones() const {
  CapaPropia o;
  o.id = "estaciones";
  o.nombre = "Estaciones";
  o.color = QColor("#8a4fbf");
  if (!malla_ || !p_.j.contains("estaciones") || !p_.j["estaciones"].is_object()) return o;
  auto& E = p_.j["estaciones"];
  for (size_t k = 0; k < E["filas"].size(); k++) {
    auto& f = E["filas"][k];
    if (!f[0].is_number() || !f[1].is_number()) continue;
    double x = f[0], y = f[1];
    try {
      if (std::fabs(x) <= 180 && std::fabs(y) <= 90) a_terreno(*malla_, x, y);
    } catch (const Error&) {
      continue;
    }
    o.puntos << QPointF(x, y);
    o.rotulos << (E.contains("nombres") && k < E["nombres"].size() ? qs(E["nombres"][k]) : "E" + QString::number(k + 1));
  }
  return o;
}

// ---------- Límites políticos
void Ventana::ver_limites(bool si) { kLim_->setChecked(si); }
void Ventana::pon_limites(bool si) {
  capasL_->clear();
  if (!si || !malla_) return refresca_capas();
  auto m = malla_;
  auto o = std::make_shared<QVector<CapaPropia>>();
  const std::string g = ss(carpeta_datos() + "/limites/peru.gpkg");
  tareas_->lanza(
      "Límites políticos",
      [m, o, g](Contexto&) {
        std::vector<std::pair<double, double>> e;
        for (int i = 0; i <= 8; i++)
          for (int j = 0; j <= 8; j++) e.push_back({m->x0 + i / 8. * m->nx * m->celda, m->y0 - j / 8. * m->ny * m->celda});
        cambia_sistema(m->wkt, "EPSG:4326", e);
        std::array<double, 4> b{1e9, 1e9, -1e9, -1e9};
        for (auto& [x, y] : e) b = {std::min(b[0], x), std::min(b[1], y), std::max(b[2], x), std::max(b[3], y)};
        for (const char* capa : {"distritos", "provincias"}) {
          const bool pro = std::string(capa) == "provincias";
          CapaPropia c;
          c.id = capa;
          c.nombre = pro ? "Provincias" : "Distritos";
          c.color = QColor(pro ? "#7a2d6b" : "#8a5a86");
          c.grosor = pro ? 2.2 : 1;
          c.letrero = true;
          for (auto& P : limites(g, capa, &b))
            for (size_t a = 0; a < P.anillos.size(); a++) {
              auto r = P.anillos[a];
              cambia_sistema("EPSG:4326", m->wkt, r);
              QPolygonF q;
              for (auto& [x, y] : r) q << QPointF(x, y);
              c.poligonos << q;
              // El nombre va una vez por distrito, en el centro de su contorno principal
              c.puntos << (a || pro ? QPointF(NaN, NaN) : q.boundingRect().center());
              c.rotulos << (a || pro ? QString() : QString::fromStdString(P.nombre));
            }
          *o << c;
        }
      },
      [this, m, o] {
        if (m != malla_ || !kLim_->isChecked()) return;
        *capasL_ = *o;
        refresca_capas();
        if (o->at(0).poligonos.isEmpty()) dice("El terreno está fuera del Perú: no hay límites que mostrar.");
      },
      [this](const Error& e) { falla("No se pudieron leer los límites", e); });
}

// ---------- Sistema de coordenadas de trabajo
void Ventana::sistema_dialogo() {
  if (!malla_ || p_.j["terreno"].is_null()) {
    dice("Abra primero un terreno.");
    return;
  }
  QDialog d(this);
  d.setWindowTitle("Sistema de coordenadas");
  auto* f = new QFormLayout(&d);
  f->addRow(menor("Ahora se trabaja en <b>" + QString::fromStdString(malla_->crs) + "</b>. Al cambiarlo, el terreno se vuelve a leer y las cuencas se trazan otra vez en el mismo lugar."));
  auto* k = new QComboBox;
  k->addItem("El del archivo, o UTM WGS 84 si está en grados", 0);
  for (auto [e, n] : {std::pair{32717, "WGS 84 / UTM 17 sur"}, {32718, "WGS 84 / UTM 18 sur"}, {32719, "WGS 84 / UTM 19 sur"}, {5388, "Peru96 / UTM 17 sur"}, {5387, "Peru96 / UTM 18 sur"}, {5389, "Peru96 / UTM 19 sur"}, {24877, "PSAD56 / UTM 17 sur"}, {24878, "PSAD56 / UTM 18 sur"}, {24879, "PSAD56 / UTM 19 sur"}})
    k->addItem(QString("%1 (EPSG:%2)").arg(n).arg(e), e);
  k->addItem("Otro código EPSG…", -1);
  const int ahora = p_.j["terreno"].value("epsg_pedido", 0);
  auto* o = new QLineEdit;
  o->setPlaceholderText("Por ejemplo, 32718");
  if (const int i = k->findData(ahora); i >= 0)
    k->setCurrentIndex(i);
  else
    k->setCurrentIndex(k->count() - 1), o->setText(QString::number(ahora));
  f->addRow("Trabajar en", k);
  f->addRow("Código", o);
  auto ve = [f, o, k] { f->setRowVisible(o, k->currentData().toInt() < 0); };
  connect(k, &QComboBox::currentIndexChanged, &d, ve);
  ve();
  auto* b = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  connect(b, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  connect(b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  f->addRow(b);
  if (d.exec() != QDialog::Accepted) return;
  const int e = k->currentData().toInt() < 0 ? o->text().trimmed().remove("EPSG:", Qt::CaseInsensitive).toInt() : k->currentData().toInt();
  if (e == ahora) return;
  if (e < 0 || (!e && k->currentData().toInt() < 0)) return falla("Sistema de coordenadas", Error("dato", "El código EPSG es un número, como 32718."));
  pon_sistema(e);
}
void Ventana::pon_sistema(int e, std::function<void()> luego) {
  const std::string viejo = malla_->wkt, ruta = p_.terreno();
  p_.olvida();
  p_.j["terreno"]["epsg_pedido"] = e;
  // Las salidas, al sistema nuevo. Cada cuenca vuelve a la celda de río más cercana con un área parecida
  abre_terreno(QString::fromStdString(ruta), [this, viejo, luego] {
    try {
      for (auto* c : {"crs", "epsg", "celda_m", "columnas", "filas"}) p_.j["terreno"].erase(c);
      p_.j["terreno"].update({{"crs", malla_->crs}, {"epsg", malla_->epsg}, {"celda_m", malla_->celda}, {"columnas", malla_->nx}, {"filas", malla_->ny}, {"reproyectado", malla_->reproyectada}});
      QStringList lejos;
      for (auto& c : p_.j["cuencas"]) {
        std::vector<std::pair<double, double>> q{{c["salida"]["x"], c["salida"]["y"]}};
        cambia_sistema(viejo, malla_->wkt, q);
        // La celda de alrededor que recibe un área más parecida; entre iguales, la más cercana
        const double a = c["salida"].value("area", c["valores"][0]["v"].get<double>()), k = malla_->celda * malla_->celda / 1e6;
        const int s0 = malla_->celda_en(q[0].first, q[0].second);
        // En lo llano el río puede correrse cientos de metros al volver a medir las alturas: se busca cada vez más lejos
        double mejor = INF;
        for (double m = 150; m < 3000 && mejor > .02; m *= 2) {
          const int R = std::max(6, (int)std::ceil(m / malla_->celda));
          for (int dy = -R; dy <= R && s0 >= 0; dy++)
            for (int dx = -R; dx <= R; dx++) {
              const int x = s0 % malla_->nx + dx, y = s0 / malla_->nx + dy;
              if (x < 0 || y < 0 || x >= malla_->nx || y >= malla_->ny) continue;
              const int i = malla_->i(x, y);
              const double e = std::fabs(flujo_->acum[i] * k / a - 1) + 1e-5 * std::hypot(dx, dy);
              if (e < mejor) mejor = e, c["salida"]["x"] = malla_->x(i), c["salida"]["y"] = malla_->y(i);
            }
        }
        c["salida"]["area"] = a;  // la del primer punto, para volver a ella si se regresa al sistema de antes
        if (mejor > .2) lejos << qs(c["nombre_propio"]);
      }
      if (p_.j.contains("estaciones"))
        for (auto& f : p_.j["estaciones"]["filas"])
          if (f[0].is_number() && f[1].is_number() && (std::fabs(f[0].get<double>()) > 180 || std::fabs(f[1].get<double>()) > 90)) {
            std::vector<std::pair<double, double>> q{{f[0], f[1]}};
            cambia_sistema(viejo, malla_->wkt, q);
            f[0] = q[0].first, f[1] = q[0].second;
          }
      if (p_.j.contains("puntos"))
        for (auto& f : p_.j["puntos"]) {
          std::vector<std::pair<double, double>> q{{f["x"], f["y"]}};
          for (auto& w : f["contorno"]) q.push_back({w[0], w[1]});
          cambia_sistema(viejo, malla_->wkt, q);
          f["x"] = q[0].first, f["y"] = q[0].second;
          for (size_t w = 1; w < q.size(); w++) f["contorno"][w - 1] = {std::round(q[w].first), std::round(q[w].second)};
        }
      p_.cambiado = true;
      refresca_capas();
      rehace_cuencas();
      if (!lejos.isEmpty()) dice("Revise la salida de " + lejos.join(", ") + ": en este sistema su río quedó lejos del punto.", 0);
      anota("Sistema de coordenadas: " + QString::fromStdString(malla_->crs));
      if (luego) luego();
    } catch (const Error& e) {
      falla("Sistema de coordenadas", e);
    }
  });
}
}  // namespace ys
