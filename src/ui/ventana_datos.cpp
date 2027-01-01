// YakuSheds · Series del proyecto y estudios que se calculan de una vez.
#include <QApplication>
#include <QBoxLayout>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStringConverter>
#include <QTableView>
#include <QTableWidget>
#include <QToolButton>
#include <QTreeWidget>
#include <cmath>
#include "../data/csv.h"
#include "../data/fechas.h"
#include "../data/reconoce.h"
#include "../geospatial/libro.h"
#include "../hydrology/usos_nc.h"
#include "../projects/estudio.h"
#include "../projects/series.h"
#include "../visualization/grafica.h"
#include "../visualization/tema.h"
#include "ajustes.h"
#include "formulario.h"
#include "hojas.h"
#include "tablero.h"
#include "tareas.h"
#include "ventana.h"
#include "vista_resultado.h"
namespace ys {
struct TipoSerie {
  const char *id, *nombre, *unidad;
};
static const TipoSerie TS[] = {{"lluvia", "Lluvia", "mm"},          {"caudal", "Caudal", "m³/s"},          {"tmax", "Temperatura máxima", "°C"},
                               {"tmin", "Temperatura mínima", "°C"}, {"tmed", "Temperatura media", "°C"}, {"etp", "Evapotranspiración", "mm"},
                               {"otra", "Otra", ""}};
static QString tipo(const json& s) { return QString::fromStdString(clase_serie(s)); }
static QString nombre_tipo(const QString& id) {
  for (auto& q : TS)
    if (id == q.id) return q.nombre;
  return "Otra";
}
// «Lluvia (mm)» se separa en nombre y unidad
static std::pair<QString, QString> nombre_unidad(const QString& c) {
  static const QRegularExpression e("^(.*?)\\s*[\\(\\[]([^\\)\\]]{1,12})[\\)\\]]\\s*$");
  auto m = e.match(c);
  return m.hasMatch() && !m.captured(1).isEmpty() ? std::pair{m.captured(1), m.captured(2)} : std::pair{c, QString()};
}
static bool lee_texto(const QString& f, TablaTexto& t) {
  if (const QString x = QFileInfo(f).suffix().toLower(); x == "xlsx" || x == "xlsm") {
    t = lee_libro(ss(QDir::toNativeSeparators(f)));
    return true;
  }
  QFile a(f);
  if (!a.open(QIODevice::ReadOnly)) throw Error("archivo", "No se pudo abrir el archivo. ¿Está abierto en Excel?");
  QByteArray b = a.readAll();
  if (b.startsWith("PK") || b.startsWith("\xD0\xCF")) throw Error("formato", "Es un libro de Excel antiguo. Guárdelo como .xlsx o CSV, o copie las celdas y péguelas con Ctrl+V.");
  QStringDecoder d(QStringDecoder::Utf8);
  QString s = d(b);
  if (d.hasError()) s = QString::fromLatin1(b);
  t = lee_tabla(ss(s));
  return true;
}
// Año, mes y día en columnas separadas, como en los archivos del SENAMHI: se juntan en una sola
static void junta_fecha(TablaTexto& t) {
  if (t.cabecera.size() < 4 || t.filas.size() < 3) return;
  int bien = 0, n = 0;
  for (auto& f : t.filas) {
    if (++n > 60) break;
    double a = a_numero(f[0], t.decimal), m = a_numero(f[1], t.decimal), d = a_numero(f[2], t.decimal);
    bien += a >= 1800 && a <= 2200 && m >= 1 && m <= 12 && d >= 1 && d <= 31 && a == std::floor(a) && m == std::floor(m);
  }
  n = std::min(n, (int)t.filas.size());
  if (bien < .9 * std::min(60, n)) return;
  const bool sin = t.cabecera[0] == "Columna 1";
  for (auto& f : t.filas) {
    char b[24];
    std::snprintf(b, sizeof b, "%04d-%02d-%02d", (int)a_numero(f[0], t.decimal), (int)a_numero(f[1], t.decimal), (int)a_numero(f[2], t.decimal));
    f.erase(f.begin(), f.begin() + 2);
    f[0] = b;
  }
  t.cabecera.erase(t.cabecera.begin(), t.cabecera.begin() + 2);
  t.cabecera[0] = "Fecha";
  if (sin && t.cabecera.size() == 4) t.cabecera = {"Fecha", "Lluvia", "Temperatura máxima", "Temperatura mínima"};
}
static int columna_fecha(const TablaTexto& t) {
  for (size_t c = 0; c < t.cabecera.size(); c++) {
    int n = 0, k = 0;
    for (auto& f : t.filas) {
      if (++k > 80) break;
      n += a_fecha(f[c]) > 0;
    }
    if (n > .8 * std::min<size_t>(80, t.filas.size())) return c;
  }
  return -1;
}

static const char* AVISO_MALLA = "Esta lluvia parece el promedio de un área, como la de PISCO, y no la de una estación: llueve casi todos los días y poco. Sirve para balances y caudales. Para crecidas de diseño da lluvias muy bajas: use los máximos de una estación.";

// ---------- Armado
static QWidget* con_pie(QWidget* cuerpo, QWidget* pie) {
  auto* w = new QWidget;
  auto* v = new QVBoxLayout(w);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(0);
  auto* s = new QScrollArea;
  s->setWidgetResizable(true);
  s->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  s->setWidget(cuerpo);
  v->addWidget(s, 1);
  if (pie) v->addWidget(pie);
  if (auto* l = qobject_cast<QVBoxLayout*>(cuerpo->layout())) l->addStretch(1);
  return w;
}
void Ventana::arma_datos() {
  tSerie_ = new Hojas;
  tCre_ = new Hojas;
  tCau_ = new Hojas;
  for (auto* t : {tSerie_, tCre_, tCau_}) {
    principal_->addWidget(t);
    connect(t, &Hojas::cambia, this, [this, t] {
      if (hojas() == t) contexto();
    });
  }
  sin_series();
  // --- Series
  panelSeries_ = new QWidget;
  auto* v = new QVBoxLayout(panelSeries_);
  v->setContentsMargins(12, 10, 12, 12);
  v->setSpacing(8);
  lSeries_ = new QTreeWidget;
  lSeries_->setHeaderHidden(true);
  lSeries_->setRootIsDecorated(false);
  lSeries_->setIndentation(0);
  lSeries_->setColumnCount(3);
  lSeries_->setObjectName("lista");
  lSeries_->setAccessibleName("Series del proyecto");
  lSeries_->header()->setStretchLastSection(false);
  lSeries_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
  lSeries_->header()->setSectionResizeMode(1, QHeaderView::Fixed);
  lSeries_->header()->resizeSection(1, 30);
  lSeries_->header()->setSectionResizeMode(2, QHeaderView::Fixed);
  lSeries_->header()->resizeSection(2, 30);
  v->addWidget(lSeries_, 1);
  connect(lSeries_, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* i, int c) {
    int k = lSeries_->indexOfTopLevelItem(i);
    if (c == 2) {
      serie_ = k;
      quita_serie();
    } else if (c == 1)
      edita_serie(k);
    else
      ver_serie(k);
  });
  connect(lSeries_, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* i, int c) {
    if (c == 0) edita_serie(lSeries_->indexOfTopLevelItem(i));
  });
  v->addWidget(boton(this, "importar", "Importar series…", [this] { importa_dialogo(); }, true));
  auto* vj = boton(this, "ejemplo", "Ver un ejemplo", {});
  connect(vj, &QPushButton::clicked, this, [vj] { ventana_ejemplo(vj, muestras_series()); });
  auto* hj = new QHBoxLayout;
  hj->addWidget(vj);
  hj->addWidget(boton(this, "pegar", "Pegar máximos", [this] { pega_maximos(); }));
  v->addLayout(hj);
  // --- Formularios de los dos estudios
  auto campo = [this](QFormLayout* f, QMap<QString, QLineEdit*>& m, const char* id, const QString& t, const QString& ay, const QString& si = {}) {
    auto* e = new QLineEdit(si);
    e->setPlaceholderText(ay);
    m[id] = e;
    f->addRow(t, e);
    return e;
  };
  auto lista = [this](QFormLayout* f, QMap<QString, QComboBox*>& m, const char* id, const QString& t, std::initializer_list<std::pair<const char*, const char*>> o) {
    auto* c = new QComboBox;
    c->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    c->setMinimumContentsLength(8);
    c->setMinimumWidth(110);
    for (auto& [a, b] : o) c->addItem(b, a);
    m[id] = c;
    f->addRow(t, c);
    return c;
  };
  auto pie = [this](QLabel*& falla, QPushButton*& b, const QString& t, std::function<void()> f) {
    auto* w = new QWidget;
    w->setObjectName("panel");
    auto* q = new QVBoxLayout(w);
    q->setContentsMargins(14, 8, 14, 12);
    falla = new QLabel;
    falla->setObjectName("error");
    falla->setWordWrap(true);
    falla->hide();
    q->addWidget(falla);
    b = boton(this, "calc", t, f, true);
    b->setToolTip("F5");
    q->addWidget(b);
    return w;
  };
  auto hoja = [](QFormLayout*& f, std::function<QFormLayout*(const QString&)>& nueva, QMap<QString, QVector<QWidget*>>* guarda = nullptr) {
    auto* w = new QWidget;
    auto* q = new QVBoxLayout(w);
    q->setContentsMargins(14, 10, 14, 10);
    q->setSpacing(8);
    nueva = [q, guarda](const QString& t) {
      if (!t.isEmpty()) {
        static const QHash<QString, QString> I{{"Lluvia", "lluvia"}, {"Cuenca", "cuenca"}, {"Tormenta", "tormenta"}, {"Series", "serie"}, {"Modelos", "modelo"}, {"Ajuste", "calibrar"}, {"Nieve", "nieve"}, {"Qué se sabe del caudal", "caudal"}, {"Cómo se genera", "modelo"}};
        auto* f = new QWidget;
        auto* h = new QHBoxLayout(f);
        h->setContentsMargins(0, 4, 0, 0);
        h->setSpacing(7);
        auto* i = new QLabel;
        i->setPixmap(icono_de(I.value(t, "datos")).pixmap(18));
        h->addWidget(i);
        h->addWidget(seccion(t), 1);
        q->addWidget(f);
        if (guarda) (*guarda)[t] << f;
      }
      auto* c = new QWidget;
      auto* x = new QFormLayout(c);
      x->setContentsMargins(0, 0, 0, 6);
      x->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
      x->setRowWrapPolicy(QFormLayout::WrapLongRows);  // con una letra ancha, el campo baja de línea y no se corta
      q->addWidget(c);
      if (guarda) (*guarda)[t] << c;
      return x;
    };
    f = nullptr;
    return w;
  };
  QFormLayout* f;
  std::function<QFormLayout*(const QString&)> nueva;
  auto* w = hoja(f, nueva);
  f = nueva("Lluvia");
  lista(f, cC_, "lluvia", "Serie", {});
  auto fila_series = [this](QFormLayout* f) {
    auto* h = new QHBoxLayout;
    h->setSpacing(4);
    h->addWidget(herramienta(this, "importar", "Importar…", "Traer series de un CSV", [this] { importa_dialogo(); }));
    auto* e = herramienta(this, "ejemplo", "Ejemplo", "Cómo deben venir los datos", {});
    connect(e, &QToolButton::clicked, this, [e] { ventana_ejemplo(e, muestras_series()); });
    h->addWidget(e);
    h->addStretch(1);
    f->addRow(h);
    return h;
  };
  fila_series(f)->insertWidget(1, herramienta(this, "pegar", "Pegar", "Pegar los máximos anuales desde Excel", [this] { pega_maximos(); }));
  lista(f, cC_, "distribucion", "Distribución", {{"mejor", "La que mejor se ajuste"}});
  for (auto& e : Registro::uno().busca("est.ajuste").ficha.entradas)
    if (e.id == "distribucion")
      for (auto& o : e.opciones) cC_["distribucion"]->addItem(QString::fromStdString(o.nombre), QString::fromStdString(o.id));
  lista(f, cC_, "lectura", "Cómo se leyó", {{"", "Elija…"}, {"fija", "A hora fija (× 1.13)"}, {"corrida", "24 horas corridas"}, {"no_se", "No lo sé, sin corregir"}});
  connect(cC_["lluvia"], &QComboBox::activated, this, [this] { pon_lectura(); });
  connect(cC_["lectura"], &QComboBox::activated, this, [this] {
    if (const QString q = cC_["lluvia"]->currentData().toString(); !q.isEmpty() && q.toInt() < (int)p_.j["series"].size()) {
      p_.j["series"][q.toInt()]["lectura"] = ss(cC_["lectura"]->currentData().toString());
      p_.cambiado = true;
      refresca();
    }
  });
  cC_["lectura"]->setToolTip("Las lluvias diarias leídas a la misma hora subestiman el máximo de 24 horas corridas. Sin esta respuesta no se calcula el caudal.");
  f = nueva("Cuenca");
  campo(f, eC_, "area", "Área, km²", "De la cuenca delimitada");
  campo(f, eC_, "tc", "Tiempo de concentración, h", "De la cuenca delimitada");
  campo(f, eC_, "nc", "Número de curva", "30 a 100");
  f->addRow(boton(this, "suelo", "Estimarlo por uso del suelo…", [this] {
    QDialog d(this);
    d.setWindowTitle("Número de curva por uso del suelo");
    d.resize(760, 560);
    auto* q = new QVBoxLayout(&d);
    q->addWidget(menor("Escriba qué parte de la cuenca ocupa cada uso y elija su grupo de suelo: A infiltra mucho, D casi nada. Valores de TR-55 (USDA, 1986) para humedad media."));
    const int n = std::size(USOS_NC);
    auto* t = new QTableWidget(n, 4);
    t->setHorizontalHeaderLabels({"Uso del suelo", "Suelo", "Número de curva", "Parte, %"});
    t->verticalHeader()->hide();
    t->setShowGrid(false);
    t->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    t->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    auto* r = new QLabel;
    r->setObjectName("subtitulo");
    double nc = NaN;
    auto cuenta = [&] {
      double s = 0, a = 0;
      for (int i = 0; i < n; i++) {
        auto* c = static_cast<QComboBox*>(t->cellWidget(i, 1));
        int v = c->currentData().toInt();
        t->item(i, 2)->setText(QString::number(v));
        bool ok;
        double p = lee_numero(t->item(i, 3)->text(), &ok);
        if (ok && p > 0) s += p * v, a += p;
      }
      nc = a > 0 ? s / a : NaN;
      r->setText(a > 0 ? "Número de curva: " + numero_es(nc, 3) + (std::fabs(a - 100) > .5 ? ", con el " + numero_es(a, 3) + " % repartido" : "") : "Escriba al menos una parte");
    };
    for (int i = 0; i < n; i++) {
      auto* a = new QTableWidgetItem(USOS_NC[i].uso);
      a->setToolTip(USOS_NC[i].grupo);
      a->setFlags(Qt::ItemIsEnabled);
      t->setItem(i, 0, a);
      auto* c = new QComboBox;
      for (int k = 0; k < 4; k++)
        if (USOS_NC[i].nc[k]) c->addItem(QString(QChar('A' + k)), USOS_NC[i].nc[k]);
      c->setCurrentIndex(std::max(0, c->findText("C")));
      t->setCellWidget(i, 1, c);
      auto* b = new QTableWidgetItem;
      b->setFlags(Qt::ItemIsEnabled);
      b->setTextAlignment(Qt::AlignCenter);
      t->setItem(i, 2, b);
      t->setItem(i, 3, new QTableWidgetItem);
      connect(c, &QComboBox::currentIndexChanged, &d, [&] { cuenta(); });
    }
    cuenta();
    connect(t, &QTableWidget::itemChanged, &d, [&](QTableWidgetItem* i) {
      if (i->column() == 3) cuenta();
    });
    q->addWidget(t, 1);
    q->addWidget(r);
    auto* b = new QDialogButtonBox(QDialogButtonBox::Cancel);
    b->addButton("Usar este número", QDialogButtonBox::AcceptRole);
    connect(b, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    q->addWidget(b);
    if (d.exec() != QDialog::Accepted || std::isnan(nc)) return;
    p_.recuerda();
    comun("nc", nc, "tabla", "TR-55, por uso del suelo");
    llena_formularios();
  }));
  f = nueva("Tormenta");
  lista(f, cC_, "forma", "Forma", {{"bloques", "Bloques alternos"}, {"scs_ii", "SCS tipo II"}, {"scs_ia", "SCS tipo IA"}, {"scs_i", "SCS tipo I"}, {"scs_iii", "SCS tipo III"}});
  campo(f, eC_, "duracion", "Duración, h", "24", "24");
  campo(f, eC_, "dt", "Intervalo, min", "Lo elige el programa");
  lista(f, cC_, "caudales", "Caudales medidos", {{"", "No tengo"}});
  panelCre_ = con_pie(w, pie(fCre_, bCre_, "Calcular todo", [this] { calcula_crecidas(); }));
  // --- Caudales diarios
  w = hoja(f, nueva, &secQ_);
  f = nueva("Series");
  lista(f, cQ_, "lluvia", "Lluvia", {});
  lista(f, cQ_, "clima", "Evapotranspiración", {});
  lista(f, cQ_, "caudal", "Caudal medido", {});
  connect(cQ_["caudal"], &QComboBox::currentIndexChanged, this, [this] { campos_caudal(); });
  fila_series(f);
  f = nueva("Cuenca");
  campo(f, eQ_, "area", "Área, km²", "De la cuenca delimitada");
  campo(f, eQ_, "lat", "Latitud, °", "Negativa en el sur");
  f = nueva("Qué se sabe del caudal");
  lista(f, cQ_, "saber", "Conozco", {{"nada", "Nada"}, {"medio", "La media del año"}, {"meses", "La media de cada mes"}});
  connect(cQ_["saber"], &QComboBox::currentIndexChanged, this, [this] { campos_caudal(); });
  campo(f, eQ_, "q_medio", "Caudal medio, m³/s", "De un estudio o de aforos");
  {
    auto* h = new QHBoxLayout;
    h->addWidget(boton(this, "tabla", "Escribir los 12 meses…", [this] { pide_meses(); }));
    lMeses_ = menor("");
    h->addWidget(lMeses_, 1);
    f->addRow(h);
  }
  campo(f, eQ_, "tolerancia", "Puede apartarse hasta, %", "20", "20");
  f->addRow(menor("Un solo dato, aunque sea aproximado, mejora mucho el resultado: de la ANA, de un estudio anterior o de una estación del mismo río."));
  f = nueva("Cómo se genera");
  campo(f, eQ_, "ganancia", "Agua de otra cuenca, hasta % de la lluvia", "10", "10");
  campo(f, eQ_, "muestras", "Juegos de parámetros", "2000", "2000");
  f = nueva("Modelos");
  bool uno = true;
  for (auto& m : Registro::uno().todos()) {
    auto& e = m.ficha;
    if (e.id.rfind("mod.", 0) || e.id.find("_calibrar") == std::string::npos) continue;  // los mensuales terminan en _ajustar
    auto* k = new QCheckBox(QString::fromStdString(e.nombre).section(':', 0, 0));
    k->setToolTip(QString::fromStdString(e.proposito));
    k->setChecked(uno || e.id == "mod.gr6j_calibrar" || e.id == "mod.hbv_calibrar");
    uno = false;
    kQ_[QString::fromStdString(e.id)] = k;
    f->addRow(k);
  }
  f = nueva("Ajuste");
  lista(f, cQ_, "objetivo", "Que se parezca en", {{"kge", "Todo el caudal (KGE)"}, {"nse", "Las crecidas (NSE)"}, {"nse_log", "El estiaje (NSE de logaritmos)"}, {"kge_raiz", "Un punto medio (KGE de raíces)"}});
  lista(f, cQ_, "algoritmo", "Búsqueda", {{"de", "Evolución diferencial"}, {"sce", "SCE-UA"}, {"ga", "Algoritmo genético"}, {"pso", "Enjambre de partículas"}});
  campo(f, eQ_, "evaluaciones", "Simulaciones", "4000", "4000");
  campo(f, eQ_, "desde", "Calibrar desde", "día/mes/año");
  campo(f, eQ_, "hasta", "Calibrar hasta", "día/mes/año");
  for (auto* k : {"desde", "hasta"}) eQ_[k]->setToolTip("Con dos fechas, el caudal medido fuera de ellas sirve para comprobar. Vacías, se usa el porcentaje de abajo.");
  campo(f, eQ_, "parte", "O los primeros, %", "70", "70");
  campo(f, eQ_, "calentamiento", "Calentamiento, días", "365", "365");
  f = nueva("Nieve");
  lista(f, cQ_, "nieve", "Contarla", {{"no", "No"}, {"cemaneige", "Con CemaNeige"}, {"grados", "Por grados-día"}});
  campo(f, eQ_, "z", "Altitud de la temperatura, m", "De la estación");
  f->addRow(menor("Usa las franjas de altitud de la cuenca delimitada."));
  panelCau_ = con_pie(w, pie(fCau_, bCau_, "Calcular todo", [this] { calcula_caudales(); }));
  muestra_crecidas();
  muestra_caudales();
}

void Ventana::sin_series() {
  tSerie_->vacio("serie", "Todavía no hay series", "Arrastre aquí uno o varios archivos CSV o de Excel, con la fecha y sus columnas de lluvia, temperatura, evapotranspiración o caudal. El programa reconoce cuál es cuál.",
                 "Importar series…", [this] { importa_dialogo(); }, ejemplo_fijo(muestras_series()));
}
// Abre a la derecha el cálculo que lleva ese título
void Ventana::pasos_de(const QString& t) {
  lado(Pasos);
  pasos_->pon(apuntes(), t);
}

// ---------- Importar
// Una columna del archivo y lo que el programa entiende de ella
struct ColumnaLeida {
  int i;
  QString nombre, unidad;
  Reconocida r;
  int n = 0;
  QStringList primeros;
};
static QVector<ColumnaLeida> columnas_de(const TablaTexto& t, int cf, const QString& archivo) {
  QVector<ColumnaLeida> C;
  int con = 0;
  for (size_t i = 0; i < t.cabecera.size(); i++) {
    if ((int)i == cf) continue;
    ColumnaLeida c;
    c.i = i;
    Vec v;
    for (auto& r : t.filas) {
      const double x = a_numero(r[i], t.decimal);
      if (std::isnan(x)) continue;
      c.n++, v.push_back(x);
      if (c.primeros.size() < 4) c.primeros << numero_es(x, 4);
    }
    const auto [nom, uni] = nombre_unidad(QString::fromStdString(t.cabecera[i]));
    c.r = reconoce(t.cabecera[i], "", v);
    c.nombre = nom, c.unidad = uni;
    con += c.n > 0;
    C.push_back(c);
  }
  // El nombre del archivo solo dice algo si trae una serie
  if (con == 1)
    for (auto& c : C)
      if (c.n && !c.r.seguro) {
        Vec v;
        for (auto& r : t.filas) v.push_back(a_numero(r[c.i], t.decimal));
        c.r = reconoce(t.cabecera[c.i], ss(QFileInfo(archivo).completeBaseName()), v);
        if (c.r.tipo != "otra") c.nombre = nombre_tipo(QString::fromStdString(c.r.tipo));
      }
  for (auto& c : C)
    for (auto& q : TS)
      if (c.r.tipo == q.id && *q.unidad) c.unidad = q.unidad;
  for (auto& c : C) {
    if (!c.r.nombre.empty()) c.nombre = qs(c.r.nombre), c.unidad = qs(c.r.unidad);
    if (c.r.salta) c.n = 0;
  }
  return C;
}
struct DialogoImporta : QDialog {
  QTableWidget* c;
  DialogoImporta(QWidget* p, const QVector<ColumnaLeida>& C, size_t filas, const QString& nombre) : QDialog(p) {
    setWindowTitle("Importar series: " + nombre);
    resize(820, 420);
    auto* v = new QVBoxLayout(this);
    v->addWidget(menor("Diga qué es cada columna. " + QString::number(filas) + " filas."));
    c = new QTableWidget(C.size(), 6);
    c->setHorizontalHeaderLabels({"Nombre", "Qué es", "Unidad", "Con dato", "Primeros valores", "Por qué"});
    c->verticalHeader()->hide();
    c->setShowGrid(false);
    c->verticalHeader()->setDefaultSectionSize(46);
    c->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    for (int i = 0; i < C.size(); i++) {
      auto* a = new QTableWidgetItem(C[i].nombre);
      a->setCheckState(C[i].n > 0 ? Qt::Checked : Qt::Unchecked);
      c->setItem(i, 0, a);
      auto* k = new QComboBox;
      for (auto& q : TS) k->addItem(q.nombre, q.id);
      k->setCurrentIndex(k->findData(QString::fromStdString(C[i].r.tipo)));
      auto* u = new QTableWidgetItem(C[i].unidad);
      connect(k, &QComboBox::currentIndexChanged, this, [u, uni = C[i].unidad](int j) { u->setText(*TS[j].unidad ? QString(TS[j].unidad) : uni); });
      c->setCellWidget(i, 1, k);
      c->setItem(i, 2, u);
      c->setItem(i, 3, new QTableWidgetItem(QString::number(C[i].n)));
      c->setItem(i, 4, new QTableWidgetItem(C[i].primeros.join("   ")));
      c->setItem(i, 5, new QTableWidgetItem(C[i].n || C[i].r.salta ? QString::fromStdString(C[i].r.porque) : "Está vacía"));
      c->item(i, 5)->setToolTip(c->item(i, 5)->text());
    }
    c->setColumnWidth(0, 150);
    c->setColumnWidth(1, 180);
    c->setColumnWidth(2, 60);
    c->setColumnWidth(3, 70);
    c->setColumnWidth(4, 170);
    v->addWidget(c, 1);
    auto* b = new QDialogButtonBox(QDialogButtonBox::Cancel);
    b->addButton("Importar", QDialogButtonBox::AcceptRole);
    connect(b, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(b, &QDialogButtonBox::rejected, this, &QDialog::reject);
    v->addWidget(b);
  }
};
void Ventana::importa_dialogo() {
  abre_archivos(abre_archivos_de(this, "Importar series. Puede elegir varios archivos", F_SERIES));
}
QString Ventana::importa(const QString& f, bool pregunta) {
  try {
    TablaTexto t;
    lee_texto(f, t);
    junta_fecha(t);
    int cf = columna_fecha(t);
    if (cf < 0) {  // ¿año y valor?
      int bien = 0;
      for (auto& r : t.filas) {
        double a = a_numero(r[0], t.decimal);
        bien += a >= 1800 && a <= 2200 && a == std::floor(a);
      }
      if (t.cabecera.size() < 2 || bien < .8 * t.filas.size())
        throw Error("dato", "No se encuentra una columna de fechas. Sirven 31/12/2020, 2020-12-31, 20201231, o año, mes y día en tres columnas.");
      json v = json::array();
      for (auto& r : t.filas) {
        double a = a_numero(r[0], t.decimal), x = a_numero(r[1], t.decimal);
        if (!std::isnan(a) && !std::isnan(x)) v.push_back({a, x});
      }
      p_.recuerda();
      // Un valor por año: lluvia, o caudal si el título o el nombre del archivo lo dicen
      const QString ti = qs(t.cabecera[1]), nf = QFileInfo(f).completeBaseName();
      const bool q = reconoce(t.cabecera[1], ss(nf), {}).tipo == "caudal";
      const QString l = sin_tildes(ti + " " + nf).toLower();
      json s{{"nombre", ss(nf)}, {"unidad", q ? "m³/s" : "mm"}, {"tipo", q ? "qmax" : "maximos"}, {"inicio", 0}, {"v", json::array()}, {"filas", v}};
      if (q) s["medio_dia"] = l.contains("diari") || l.contains("del dia") || l.contains("de un dia");  // si no, es el pico
      p_.j["series"].push_back(s);
      p_.cambiado = true;
      refresca();
      espacio(HSeries);
      ver_serie(p_.j["series"].size() - 1);
      return q ? "Importado: caudales máximos anuales." : "Importado: máximos anuales.";
    }
    QVector<ColumnaLeida> C = columnas_de(t, cf, f);
    QStringList vacias, puestas, ya;
    bool duda = false;
    QStringList saltadas;
    for (auto& c : C)
      if (c.r.salta) saltadas << c.nombre;
      else if (!c.n) vacias << c.nombre;
      else duda |= !c.r.seguro;
    if (vacias.size() + saltadas.size() == C.size()) throw Error("dato", "El archivo tiene fechas, pero ninguna columna con números.");
    // Si todas se reconocen no se pregunta nada: se importan y después se pueden cambiar en la lista
    struct Trae {
      int i;
      QString nombre, tipo, unidad;
    };
    QVector<Trae> T;
    if (pregunta && duda) {
      DialogoImporta d(this, C, t.filas.size(), QFileInfo(f).fileName());
      if (d.exec() != QDialog::Accepted) return {};
      for (int k = 0; k < C.size(); k++)
        if (d.c->item(k, 0)->checkState() == Qt::Checked)
          T.push_back({C[k].i, d.c->item(k, 0)->text(), static_cast<QComboBox*>(d.c->cellWidget(k, 1))->currentData().toString(), d.c->item(k, 2)->text()});
    } else
      for (auto& c : C)
        if (c.n) T.push_back({c.i, c.nombre, QString::fromStdString(c.r.tipo), c.unidad});
    // Un caudal en mm por día pasa a m³/s con el área de la cuenca de su estación
    double area = NaN;
    for (auto& q : T)
      for (auto& c : C)
        if (c.i == q.i && c.r.lamina && q.tipo == "caudal" && std::isnan(area)) {
          const double a = p_.j["comunes"].contains("area") ? p_.j["comunes"]["area"]["v"].get<double>() : NaN;
          if (pregunta) {
            bool ok = false;
            area = QInputDialog::getDouble(this, "Caudal en milímetros", "«" + QFileInfo(f).fileName() + "» trae el caudal en mm por día, como CAMELS-PE.\nPara pasarlo a m³/s escriba el área de la cuenca de esa estación, en km²:", std::isnan(a) ? 100 : a, .01, 1e6, 2, &ok);
            if (!ok) return {};
          } else if (std::isnan(area = a))
            throw Error("falta", "El caudal viene en mm por día. Delimite primero la cuenca: hace falta el área para pasarlo a m³/s.");
        }
    p_.recuerda();
    int n = 0;
    for (auto& q : T) {
      Serie s = arma_serie(t, cf, q.i);
      const bool lamina = !std::isnan(area) && q.tipo == "caudal" && std::any_of(C.begin(), C.end(), [&](auto& c) { return c.i == q.i && c.r.lamina; });
      if (lamina)
        for (double& x : s.v) x *= area / 86.4;
      json v = json::array();
      for (double x : s.v) v.push_back(std::isnan(x) ? json(nullptr) : json(x));
      bool esta = false;
      for (auto& w : p_.j["series"]) esta |= w["inicio"] == s.inicio && w["v"] == v;
      if (esta) {
        ya << q.nombre;
        continue;
      }
      // Dos estaciones traen los mismos títulos: la segunda lleva además el nombre de su archivo
      for (auto& w : p_.j["series"])
        if (qs(w["nombre"]) == q.nombre) {
          q.nombre += ", " + QFileInfo(f).completeBaseName();
          break;
        }
      p_.agrega_serie(ss(q.nombre), ss(q.unidad), s.inicio, s.v);
      p_.j["series"].back()["tipo"] = ss(q.tipo);
      if (lamina) p_.j["series"].back()["nota"] = "Venía en mm por día. Se pasó a m³/s con " + cifra(area, 6) + " km²";
      anota(QString("Serie importada: %1 (%2), %3 días, %4 huecos").arg(q.nombre, nombre_tipo(q.tipo).toLower()).arg(s.v.size()).arg(s.huecos));
      puestas << q.nombre + (q.nombre.contains(nombre_tipo(q.tipo), Qt::CaseInsensitive) ? "" : " (" + nombre_tipo(q.tipo).toLower() + ")");
      n++;
    }
    if (n) {
      refresca();
      llena_formularios();
      const int p = principal_->currentIndex();
      if (p != Crecidas && p != Caudales && p != Inicio) espacio(HSeries);
      if (principal_->currentIndex() == Series) ver_serie(p_.j["series"].size() - n);
    }
    QString m = n ? "Importado: " + puestas.join(", ") + "." : "";
    if (!ya.isEmpty()) m += (n ? " " : "") + ya.join(", ") + ": ya estaba en el proyecto.";
    if (!vacias.isEmpty()) m += " Sin datos, no se trajo: " + vacias.join(", ") + ".";
    if (!saltadas.isEmpty()) m += " No se trajo lo simulado ni las columnas de control: " + saltadas.join(", ") + ".";
    if (!std::isnan(area)) m += " El caudal venía en mm por día: se pasó a m³/s con " + numero_es(area, 5) + " km².";
    dice(m, 12000);
    return m;
  } catch (const Error& e) {
    falla("No se pudo importar " + QFileInfo(f).fileName(), e);
    return {};
  }
}
// El terreno primero, porque tarda; un proyecto reemplaza todo lo demás
void Ventana::abre_archivos(const QStringList& L) {
  QStringList te, se, ca, no;
  for (auto& f : L) {
    const QString x = QFileInfo(f).suffix().toLower();
    if (x == "yks") {
      if (deja_cerrar()) abre(f);
      return;
    }
    if (QStringList{"tif", "tiff", "asc", "img", "vrt", "hgt"}.contains(x)) te << f;
    else if (QStringList{"csv", "txt", "tsv", "dat", "xlsx", "xlsm", "xls"}.contains(x)) se << f;
    else if (QStringList{"shp", "gpkg", "geojson", "json", "kml", "kmz"}.contains(x)) ca << f;
    else if (!QStringList{"dbf", "shx", "prj", "cpg", "xml", "qmd"}.contains(x)) no << QFileInfo(f).fileName();
  }
  if (!te.isEmpty()) abre_terreno(te[0]);
  QStringList m;
  for (auto& f : se)
    if (const QString x = importa(f); !x.isEmpty()) m << x;
  if (m.size() > 1) dice(m.join(" "), 15000);
  for (auto& f : ca) agrega_capa(f);
  if (!no.isEmpty()) dice("No se reconoce: " + no.join(", ") + ". Sirven un terreno (.tif), series (.csv, .xlsx), una capa (.shp, .gpkg, .kml) o un proyecto (.yks).", 12000);
}
void Ventana::edita_serie(int i) {
  if (i < 0 || i >= (int)p_.j["series"].size() || es_anual(p_.j["series"][i])) return;
  auto& s = p_.j["series"][i];
  QDialog d(this);
  d.setWindowTitle("Serie");
  auto* f = new QFormLayout(&d);
  auto* n = new QLineEdit(qs(s["nombre"]));
  auto* k = new QComboBox;
  for (auto& q : TS) k->addItem(q.nombre, q.id);
  k->setCurrentIndex(std::max(0, k->findData(tipo(s))));
  auto* u = new QLineEdit(qs(s["unidad"]));
  connect(k, &QComboBox::currentIndexChanged, &d, [u](int j) {
    if (*TS[j].unidad) u->setText(TS[j].unidad);
  });
  f->addRow("Nombre", n);
  f->addRow("Qué es", k);
  f->addRow("Unidad", u);
  auto* b = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  connect(b, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  connect(b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  f->addRow(b);
  if (d.exec() != QDialog::Accepted) return;
  p_.recuerda();
  auto& w = p_.j["series"][i];
  w["nombre"] = ss(n->text()), w["tipo"] = ss(k->currentData().toString()), w["unidad"] = ss(u->text());
  p_.cambiado = true;
  refresca();
  llena_formularios();
  ver_serie(i);
}
void Ventana::pega_maximos() {
  QDialog d(this);
  d.setWindowTitle("Máximos anuales");
  d.resize(420, 520);
  auto* v = new QVBoxLayout(&d);
  v->addWidget(menor("Año y lluvia máxima en 24 horas. Cópielos de Excel y péguelos aquí con Ctrl+V."));
  json f{{"id", "x"}, {"nombre", ""}, {"proposito", ""}, {"entradas", {{{"id", "serie"}, {"nombre", "Máximos"}, {"tipo", "tabla"}, {"unidad", ""}, {"columnas", {{{"id", "a"}, {"nombre", "Año"}, {"unidad", ""}}, {{"id", "p"}, {"nombre", "Lluvia"}, {"unidad", "mm"}}}}}}}};
  auto* t = new QTableView;
  auto* m = new ModeloTabla(f["entradas"][0]["columnas"], t);
  t->setModel(m);
  t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  v->addWidget(t, 1);
  auto* n = new QLineEdit("Máximos anuales");
  auto* q = new QFormLayout;
  q->addRow("Nombre", n);
  v->addLayout(q);
  auto* pe = boton(&d, "tabla", "Pegar", [&] { m->pega(QApplication::clipboard()->text(), {}); });
  v->addWidget(pe);
  auto* b = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  connect(b, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  connect(b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  v->addWidget(b);
  if (d.exec() != QDialog::Accepted) return;
  json o = json::array();
  for (auto& r : m->filas())
    if (r[0].is_number() && r[1].is_number()) o.push_back(r);
  if (o.empty()) return;
  p_.recuerda();
  p_.j["series"].push_back({{"nombre", ss(n->text())}, {"unidad", "mm"}, {"tipo", "maximos"}, {"inicio", 0}, {"v", json::array()}, {"filas", o}});
  p_.cambiado = true;
  refresca();
  llena_formularios();
  if (principal_->currentIndex() == Crecidas)
    cC_["lluvia"]->setCurrentIndex(cC_["lluvia"]->count() - 1);
  else
    ver_serie(p_.j["series"].size() - 1);
}

// ---------- Series
static QString fecha_txt(int f) { return QString("%1/%2/%3").arg(f % 100, 2, 10, QChar('0')).arg(f / 100 % 100, 2, 10, QChar('0')).arg(f / 10000); }
void Ventana::refresca_series() {
  lSeries_->clear();
  int k = 0;
  for (auto& s : p_.j["series"]) {
    QString u = qs(s["unidad"]);
    auto* i = new QTreeWidgetItem(lSeries_, {qs(s["nombre"]) + (u.isEmpty() ? "" : ", " + u)});
    const QString t = tipo(s);
    i->setIcon(0, icono_color(t == "lluvia" || t == "maximos" ? "lluvia" : t == "caudal" || t == "qmax" ? "caudal" : t == "etp" ? "etp" : t.startsWith("t") || t == "temperatura" ? "temperatura" : "serie"));
    if (!es_anual(s)) i->setIcon(1, icono("editar", colores().tinta2));
    i->setToolTip(1, "Cambiar el nombre o decir qué es");
    i->setIcon(2, icono("cruz", colores().tinta2));
    i->setToolTip(2, "Quitar esta serie");
    i->setSizeHint(0, QSize(0, 32));
    if (es_anual(s))
      i->setToolTip(0, QString("%1 años").arg(s["filas"].size()));
    else
      i->setToolTip(0, nombre_tipo(t) + ". Desde " + fecha_txt(s["inicio"]) + QString(", %1 días").arg(s["v"].size()) + (es_generada(s) ? ". Generada por un modelo, no medida" : ""));
    if (k++ == serie_) lSeries_->setCurrentItem(i);
  }
  // Las páginas vacías ofrecen importar o calcular según haya series
  if (!p_.j["estudios"].contains("crecidas")) muestra_crecidas();
  if (!p_.j["estudios"].contains("caudales")) muestra_caudales();
}
void Ventana::quita_serie() {
  if (serie_ < 0 || serie_ >= (int)p_.j["series"].size()) return;
  p_.recuerda();
  QString n = qs(p_.j["series"][serie_]["nombre"]);
  p_.quita_serie(serie_);
  serie_ = p_.j["series"].empty() ? -1 : std::max(0, serie_ - 1);
  refresca();
  if (serie_ >= 0)
    ver_serie(serie_);
  else
    sin_series();
  dice(n + " quitada. Con Ctrl+Z vuelve.");
}
json Ventana::serie_json(int i) const { return i >= 0 && i < (int)p_.j["series"].size() ? p_.j["series"][i] : json(nullptr); }
static double val(const json& r, const char* id) {
  for (auto& v : r["valores"])
    if (v["id"] == id && v["v"].is_number()) return v["v"];
  return NaN;
}
void Ventana::ver_serie(int i) {
  json s = serie_json(i);
  if (s.is_null()) return;
  serie_ = i;
  refresca_series();
  auto r = std::make_shared<json>();
  const QString t = tipo(s), nombre = qs(s["nombre"]), un = qs(s["unidad"]);
  auto detalle = [this](Hojas* q, const json& p) {
    json x = p["resultado"];
    const QString t = qs(p["titulo"]);
    q->apunta(t, x);
    q->seccion(t, {}, "Paso a paso", [this, t] { pasos_de(t); });
    json av = json::array();
    for (auto& a : x["avisos"])
      if (a["nivel"] != "nota") av.push_back(a);
    q->avisos(av);
    return x;
  };
  if (es_anual(s)) {
    json d{{"serie", s["filas"]}};
    tareas_->lanza(
        "Analizar la serie",
        [r, d](Contexto&) {
          auto& R = Registro::uno();
          (*r)["pasos"] = json::array();
          for (auto [id, n] : {std::pair{"est.tendencia", "¿Cambia con los años?"}, {"est.frecuencia", "Comparación de distribuciones"}}) {
            json q = R.ejemplo(id);
            q["serie"] = d["serie"];
            (*r)["pasos"].push_back({{"titulo", n}, {"resultado", R.ejecuta(id, q)}});
          }
        },
        [=, this] {
          if (serie_ != i) return;
          auto* q = tSerie_;
          q->limpia();
          q->cabecera(nombre, QString("%1 años").arg(d["serie"].size()));
          for (auto& p : (*r)["pasos"]) {
            json x = detalle(q, p);
            for (auto& g : x["graficos"]) q->grafica(g, x["tablas"], true);
            if (x["metodo"] == "est.frecuencia") q->tabla(x["tablas"][0], true);
          }
          if (const json s = serie_json(i); s.contains("correcciones") && !s["correcciones"].empty()) {
            q->seccion("Datos corregidos", "Qué había, qué se puso y por qué");
            q->tabla(tabla_correcciones(s), true, 12);
          }
          q->seccion("Seguir", {}, "Corregir un dato", [this, i] { corrige(i); });
          q->agrega(boton(this, "lluvia", "Usarla para las crecidas de diseño", [this] { espacio(HCrecidas); }));
          q->fin();
        },
        [this, i](const Error& e) {
          if (serie_ == i) serie_ = -1;  // por si se detuvo al abrir un terreno: se analiza al volver a la página
          falla("No se pudo analizar la serie", e);
        });
    return;
  }
  json d{{"inicio", s["inicio"]}, {"serie", s["v"]}, {"tipo", ss(t == "lluvia" || t == "etp" ? t : t == "caudal" ? "caudal" : "temperatura")}, {"nombre", s["nombre"]}, {"unidad", s["unidad"]}};
  tareas_->lanza(
      "Analizar la serie", [r, d](Contexto& c) { *r = estudio_serie(d, c); },
      [=, this] {
        if (serie_ != i) return;
        auto* q = tSerie_;
        q->limpia();
        const int dias = (*r)["dias"], hu = (*r)["huecos"];
        Fecha f = fecha(dia_corrido(d["inicio"].get<int>() / 10000, d["inicio"].get<int>() / 100 % 100, d["inicio"].get<int>() % 100) + dias - 1);
        q->cabecera(nombre, "Del " + fecha_txt(d["inicio"]) + " al " + fecha_txt(f.a * 10000 + f.m * 100 + f.d));
        q->avisos((*r)["avisos"]);
        std::map<std::string, json> P;
        for (auto& p : (*r)["pasos"]) P[p["clave"]] = p;
        json de = P["descriptiva"]["resultado"], me = P["mensual"]["resultado"];
        QVector<Cifra> c{{"Días", numero_es(dias, 6), "", {}}, {"Sin dato", numero_es(100.0 * hu / dias, 3), "%", QString::number(hu) + " días"}};
        const bool suma = d["tipo"] == "lluvia" || d["tipo"] == "etp";
        if (double a = val(me, "anual"); !std::isnan(a)) c.push_back({suma ? "Media de cada año" : "Media", numero_es(suma ? a : val(de, "media"), 4), un, {}});
        for (auto& v : de["valores"])
          for (auto* id : {"maximo", "minimo", "desviacion", "cv"})
            if (v["id"] == id) c.push_back({qs(v["nombre"]), v["v"].is_number() ? numero_es(v["v"], 4) : "–", qs(v["unidad"]).isEmpty() && std::string(id) != "cv" ? un : qs(v["unidad"]), {}});
        q->cifras(c);
        if (t == "lluvia") {
          Vec v;
          for (auto& x : d["serie"]) v.push_back(x.is_number() ? x.get<double>() : NaN);
          if (parece_malla(v)) q->avisos(json::array({{{"nivel", "aviso"}, {"texto", AVISO_MALLA}}}));
        }
        q->grafica((*r)["resumen"]["graficos"][0], (*r)["resumen"]["tablas"], true, 320);
        for (auto& g : me["graficos"]) q->grafica(g, me["tablas"]);
        q->grafica((*r)["resumen"]["graficos"][1], (*r)["resumen"]["tablas"]);
        for (auto* k : {"tendencia", "cambio", "duracion", "spi3", "spi12"})
          if (P.count(k)) {
            json x = detalle(q, P[k]);
            const double p = val(x, k == std::string("cambio") ? "pettitt_p" : "p");
            if (k == std::string("tendencia"))
              q->texto(p < .05 ? "<b>Sí cambia.</b> Mann-Kendall da p = " + numero_es(p, 2) + " y la pendiente de Sen es de " + numero_es(val(x, "sen"), 3) + " " + un + " por año."
                               : "No se ve una tendencia: Mann-Kendall da p = " + numero_es(p, 2) + ".");
            if (k == std::string("cambio"))
              q->texto(p < .05 ? "<b>Hay un salto</b> alrededor de " + QString::number((int)val(x, "anio")) + " (Pettitt, p = " + numero_es(p, 2) + ")."
                               : "No se ve un salto (Pettitt, p = " + numero_es(p, 2) + ").");
            for (auto& g : x["graficos"]) q->grafica(g, x["tablas"], k[0] == 's');
          }
        if (const json s = serie_json(i); s.contains("correcciones") && !s["correcciones"].empty()) {
          q->seccion("Datos corregidos", "Qué había, qué se puso y por qué");
          q->tabla(tabla_correcciones(s), true, 12);
        }
        q->seccion("Datos", {}, "Corregir un dato", [this, i] { corrige(i); });
        q->tabla((*r)["resumen"]["tablas"][2], true, 12);
        q->fin();
      },
      [this, i](const Error& e) {
          if (serie_ == i) serie_ = -1;  // por si se detuvo al abrir un terreno: se analiza al volver a la página
          falla("No se pudo analizar la serie", e);
        });
}

// ---------- Crecidas
// Cómo se leyó la lluvia se guarda con la serie: la respuesta vuelve al abrir el proyecto o al cambiar de serie
void Ventana::pon_lectura() {
  const QString q = cC_["lluvia"]->currentData().toString();
  const int i = q.isEmpty() ? -1 : q.toInt();
  const QString v = i >= 0 && i < (int)p_.j["series"].size() ? qs(p_.j["series"][i].value("lectura", json(""))) : QString();
  cC_["lectura"]->setCurrentIndex(std::max(0, cC_["lectura"]->findData(v)));
}
void Ventana::llena_formularios() {
  auto num = [&](const char* d) { return p_.j["comunes"].contains(d) && p_.j["comunes"][d]["v"].is_number() ? numero_es(p_.j["comunes"][d]["v"], 5).remove(QChar(0x202F)).remove(QChar(0x2009)) : QString(); };
  auto pon = [&](QLineEdit* e, const char* d) {
    if (QString t = num(d); !t.isEmpty()) e->setText(t);
  };
  pon(eC_["area"], "area");
  pon(eC_["tc"], "tc");
  pon(eC_["nc"], "nc");
  pon(eQ_["area"], "area");
  pon(eQ_["lat"], "lat");
  auto llena = [&](QComboBox* c, const QStringList& tipos, const QString& nada) {
    const QVariant antes = c->currentData();
    c->clear();
    if (!nada.isEmpty()) c->addItem(nada, "");
    int k = 0;
    for (auto& s : p_.j["series"]) {
      if (tipos.contains(tipo(s)) && !es_generada(s)) c->addItem(qs(s["nombre"]), QString::number(k));
      k++;
    }
    if (int i = c->findData(antes); i >= 0) c->setCurrentIndex(i);
  };
  llena(cC_["lluvia"], {"lluvia", "maximos"}, p_.j["series"].empty() ? "Importe una serie" : "");
  // Para una crecida mandan los máximos de un punto: recién traídos, se eligen solos
  int nm = 0, ultimo = -1, k0 = 0;
  for (auto& s : p_.j["series"]) {
    if (tipo(s) == "maximos") nm++, ultimo = k0;
    k0++;
  }
  if (nm > cC_["lluvia"]->property("habia").toInt()) cC_["lluvia"]->setCurrentIndex(cC_["lluvia"]->findData(QString::number(ultimo)));
  cC_["lluvia"]->setProperty("habia", nm);
  llena(cC_["caudales"], {"caudal", "qmax"}, "No tengo");
  if (const int n = cC_["caudales"]->count(); n > 1 && cC_["caudales"]->property("habia").toInt() < n) cC_["caudales"]->setCurrentIndex(n - 1);
  cC_["caudales"]->setProperty("habia", cC_["caudales"]->count());
  llena(cQ_["lluvia"], {"lluvia"}, "");
  llena(cQ_["caudal"], {"caudal"}, "No hay: generarlo");
  pon_lectura();
  // Recién traída una serie medida, se usa; si se quitó, se vuelve a generar
  if (const int nq = cQ_["caudal"]->count(); nq > 1 && cQ_["caudal"]->property("habia").toInt() < nq) cQ_["caudal"]->setCurrentIndex(nq - 1);
  cQ_["caudal"]->setProperty("habia", cQ_["caudal"]->count());
  const bool con_periodo = p_.j.contains("conocido") && p_.j["conocido"].contains("periodo");
  for (auto [k, i] : {std::pair{"desde", 0}, {"hasta", 1}}) {
    const int f = con_periodo ? p_.j["conocido"]["periodo"][i].get<int>() : 0;
    eQ_[k]->setText(f ? QString("%1/%2/%3").arg(f % 100, 2, 10, QChar('0')).arg(f / 100 % 100, 2, 10, QChar('0')).arg(f / 10000) : QString());
  }
  if (p_.j.contains("conocido")) {
    const json& q = p_.j["conocido"];
    QSignalBlocker z(cQ_["saber"]);
    cQ_["saber"]->setCurrentIndex(std::max(0, cQ_["saber"]->findData(qs(q.value("saber", json("nada"))))));
    if (q.contains("q_medio") && q["q_medio"].is_number()) eQ_["q_medio"]->setText(numero_es(q["q_medio"], 6).remove(QChar(0x202F)).remove(QChar(0x2009)));
  }
  // ETP medida, o las temperaturas que haya
  auto* c = cQ_["clima"];
  const QVariant antes = c->currentData();
  c->clear();
  int k = 0, mn = -1, mx = -1;
  for (auto& s : p_.j["series"]) {
    QString t = tipo(s);
    if (t == "etp") c->addItem(qs(s["nombre"]), "etp:" + QString::number(k));  // donde le falten días se completa con la temperatura
    if (t == "tmed") c->addItem("Con " + qs(s["nombre"]), "tmed:" + QString::number(k));
    if (t == "tmin") mn = k;
    if (t == "tmax") mx = k;
    k++;
  }
  if (mn >= 0 && mx >= 0) c->addItem("Con las temperaturas máxima y mínima", QString("tt:%1:%2").arg(mn).arg(mx));
  // Una serie de ETP recién traída manda sobre la que se calcula de la temperatura
  const bool etp = c->count() && c->itemData(0).toString().startsWith("etp");
  if (int i = c->findData(antes); i >= 0 && (!etp || c->property("etp").toBool())) c->setCurrentIndex(i);
  c->setProperty("etp", etp);
  campos_caudal();
}
// Con caudal medido se calibra; sin él, se genera. Cada caso enseña solo lo suyo
void Ventana::campos_caudal() {
  const bool mide = !cQ_["caudal"]->currentData().toString().isEmpty();
  for (auto* k : {"Modelos", "Ajuste", "Nieve"})
    for (auto* w : secQ_[k]) w->setVisible(mide);
  for (auto* k : {"Qué se sabe del caudal", "Cómo se genera"})
    for (auto* w : secQ_[k]) w->setVisible(!mide);
  const QString s = cQ_["saber"]->currentData().toString();
  auto* f = static_cast<QFormLayout*>(eQ_["q_medio"]->parentWidget()->layout());
  f->setRowVisible(eQ_["q_medio"], s == "medio");
  f->setRowVisible(eQ_["tolerancia"], s != "nada");
  f->setRowVisible(2, s == "meses");
  const bool hay = p_.j.contains("conocido") && p_.j["conocido"].contains("q_meses");
  lMeses_->setText(hay ? "12 meses puestos" : "");
  bCau_->setText(mide ? " Calibrar y calcular" : " Generar el caudal");
}
void Ventana::pide_meses() {
  QDialog d(this);
  d.setWindowTitle("Caudal medio de cada mes");
  d.resize(380, 520);
  auto* v = new QVBoxLayout(&d);
  v->addWidget(menor("De enero a diciembre, en m³/s. Puede copiar los 12 de Excel y pegarlos."));
  static const char* M[12] = {"Enero", "Febrero", "Marzo", "Abril", "Mayo", "Junio", "Julio", "Agosto", "Setiembre", "Octubre", "Noviembre", "Diciembre"};
  auto* t = new QTableWidget(12, 1);
  t->setHorizontalHeaderLabels({"Caudal, m³/s"});
  QStringList n;
  for (auto* m : M) n << m;
  t->setVerticalHeaderLabels(n);
  t->horizontalHeader()->setStretchLastSection(true);
  const json c = p_.j.value("conocido", json::object());
  for (int i = 0; i < 12; i++) t->setItem(i, 0, new QTableWidgetItem(c.contains("q_meses") ? numero_es(c["q_meses"][i], 6) : ""));
  v->addWidget(t, 1);
  v->addWidget(boton(&d, "pegar", "Pegar", [t] {
    const QStringList l = QApplication::clipboard()->text().split(QRegularExpression("[\\n\\t;]"), Qt::SkipEmptyParts);
    for (int i = 0; i < std::min<int>(12, l.size()); i++) t->item(i, 0)->setText(l[i].trimmed());
  }));
  auto* b = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  connect(b, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  connect(b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  v->addWidget(b);
  while (d.exec() == QDialog::Accepted) {
    json q = json::array();
    for (int i = 0; i < 12; i++) {
      bool ok;
      const double x = lee_numero(t->item(i, 0)->text(), &ok);
      if (ok && x >= 0) q.push_back(x);
    }
    if (q.size() == 12) {
      p_.j["conocido"]["q_meses"] = q;
      p_.cambiado = true;
      break;
    }
    QMessageBox::information(&d, "Caudal medio de cada mes", "Hacen falta los 12 meses, con números de cero en adelante.");
  }
  campos_caudal();
}
static double lee(QLineEdit* e, const char* nombre, bool obliga) {
  QString t = e->text().trimmed();
  if (t.isEmpty()) {
    if (obliga) throw Error("falta", std::string("Falta ") + nombre + ".");
    return NaN;
  }
  bool ok;
  double v = lee_numero(t, &ok);
  if (!ok) throw Error("dato", std::string("No se entiende ") + nombre + ".");
  return v;
}
void Ventana::calcula_crecidas() {
  json d = json::object();
  fCre_->hide();
  try {
    json s = serie_json(cC_["lluvia"]->currentData().toString().isEmpty() ? -1 : cC_["lluvia"]->currentData().toInt());
    if (s.is_null()) throw Error("falta", "Falta la lluvia. Importe una serie diaria o pegue los máximos de cada año.");
    if (tipo(s) == "maximos")
      d["maximos"] = s["filas"];
    else
      d["inicio"] = s["inicio"], d["serie"] = s["v"];
    d["fuente"] = s["nombre"];
    d["distribucion"] = ss(cC_["distribucion"]->currentData().toString());
    d["lectura"] = ss(cC_["lectura"]->currentData().toString());
    const double A = lee(eC_["area"], "el área", false), tc = lee(eC_["tc"], "el tiempo de concentración", false), nc = lee(eC_["nc"], "el número de curva", false);
    auto con = [&](const char* id, double v) {
      json c = p_.comun(id);
      if (c.is_object() && c["v"].is_number() && std::fabs(c["v"].get<double>() - v) <= 1e-4 * std::fabs(v)) return c;
      return json{{"v", v}, {"origen", "supuesto"}, {"nota", "Escrito en el formulario"}};
    };
    if (!std::isnan(A)) d["area"] = A;
    if (!std::isnan(tc)) d["tc"] = con("tc", tc);
    if (!std::isnan(nc)) d["nc"] = con("nc", nc);
    for (auto [a, b] : {std::pair{"longitud", "longitud"}, {"pendiente", "pendiente_cauce"}})
      if (p_.j["comunes"].contains(b)) d[a] = p_.j["comunes"][b]["v"];
    d["forma"] = ss(cC_["forma"]->currentData().toString());
    if (double x = lee(eC_["duracion"], "la duración", false); !std::isnan(x)) d["duracion"] = x;
    if (double x = lee(eC_["dt"], "el intervalo", false); !std::isnan(x)) d["dt"] = x;
    if (QString q = cC_["caudales"]->currentData().toString(); !q.isEmpty() && es_anual(serie_json(q.toInt()))) {
      const json w = serie_json(q.toInt());
      d["caudales"] = w["filas"], d["caudales_de"] = w.value("medio_dia", false) ? "dia" : "pico";
    } else if (!q.isEmpty()) {
      json w = serie_json(q.toInt()), e = Registro::uno().ejemplo("met.maximos");
      e["inicio"] = w["inicio"];
      e["serie"] = w["v"];
      // En un río manda la época de crecidas: un año con huecos en estiaje sirve igual
      e["epoca"] = "humeda", e["minimo"] = 60;
      json r = Registro::uno().ejecuta("met.maximos", e);
      d["caudales"] = json::array();
      for (auto& f : r["tablas"][0]["filas"]) d["caudales"].push_back({f[0], f[1]});
      d["caudales_de"] = "dia";  // las series del proyecto son medias diarias
    }
  } catch (const Error& e) {
    fCre_->setText(e.what());
    fCre_->show();
    return;
  }
  bCre_->setEnabled(false);
  auto r = std::make_shared<json>();
  const int turno = turno_;
  tareas_->lanza(
      "Crecidas de diseño", [r, d](Contexto& c) { *r = estudio_crecidas(d, c); },
      [this, r, d, turno] {
        bCre_->setEnabled(true);
        if (turno != turno_) return;
        p_.recuerda();
        json e = d;
        e.erase("serie");
        p_.j["estudios"]["crecidas"] = {{"fecha", ahora()}, {"datos", e}, {"resultado", *r}};
        p_.cambiado = true;
        p_.anota("Crecidas de diseño calculadas");
        comun("lluvias", (*r)["lluvias"], "calculado", "Estudio de crecidas", false);
        muestra_crecidas();
        refresca();
      },
      [this](const Error& e) {
        bCre_->setEnabled(true);
        if (e.codigo == "cancelado") return;
        fCre_->setText(e.what());
        fCre_->show();
      });
}
static json paso(const json& e, const char* k) {
  for (auto& p : e["pasos"])
    if (p["clave"] == k) return p["resultado"];
  return nullptr;
}
// El número de curva que reproduce lo medido pasa al proyecto, y se calcula de nuevo
void Ventana::usa_nc(const json& n) {
  comun("nc", n["v"], "calculado", "Hallado con los caudales máximos medidos en " + std::to_string(n["anios"].get<int>()) + " años, para un periodo de " + cifra(n["T"], 3) + " años", true);
  llena_formularios();
  calcula_crecidas();
}
void Ventana::muestra_crecidas() {
  auto* q = tCre_;
  if (!p_.j["estudios"].contains("crecidas")) {
    q->vacio("crecida", "Crecidas de diseño, de una vez",
             "Elija la serie de lluvia y pulse Calcular todo. Salen los máximos anuales, la mejor distribución, la lluvia de cada periodo de retorno, las curvas IDF, la tormenta y los hidrogramas de 2 a 500 años.",
             p_.j["series"].empty() ? "Importar series…" : "Calcular todo", [this] { p_.j["series"].empty() ? importa_dialogo() : calcula_crecidas(); });
    return;
  }
  const json &E = p_.j["estudios"]["crecidas"], &r = E["resultado"], &d = E["datos"];
  q->limpia();
  json fr = paso(r, "frecuencia"), aj = paso(r, "ajuste"), cr = paso(r, "crecida"), idf = paso(r, "idf"), mx = paso(r, "maximos"), te = paso(r, "tendencia");
  for (auto& p : r["pasos"]) q->apunta(qs(p["titulo"]), p["resultado"]);
  auto titulo = [&](const char* k) {
    for (auto& p : r["pasos"])
      if (p["clave"] == k) return qs(p["titulo"]);
    return QString();
  };
  auto ver = [this, titulo](const char* k) { return [this, t = titulo(k)] { pasos_de(t); }; };
  const QString dis = aj.is_object() && !aj["graficos"].empty() ? qs(aj["graficos"][0]["titulo"]).section(',', 0, 0) : QString();
  q->cabecera("Crecidas de diseño", "Con " + qs(d["fuente"]) + QString(", %1 años").arg(r["anios"].get<int>()) + (d.contains("area") ? ". Cuenca de " + numero_es(d["area"], 4) + " km²" : "") + ".");
  if (cr.is_object()) {
    for (auto& f : cr["tablas"][0]["filas"])
      if (f[0] == 100)
        q->frase("Con 100 años de periodo de retorno llueven <b>" + numero_es(f[1], 4) + " mm</b> en la tormenta, escurren <b>" + numero_es(f[2], 4) + " mm</b> y el caudal llega a <b>" + numero_es(f[3], 4) + " m³/s</b>." + (dis.isEmpty() ? "" : " La distribución que mejor se ajusta es " + dis + "."));
    QVector<Cifra> c;
    for (auto& f : cr["tablas"][0]["filas"]) c.push_back({numero_es(f[0], 4) + " años", numero_es(f[3], 4), "m³/s", "Lluvia: " + numero_es(f[1], 4) + " mm. Escurre: " + numero_es(f[2], 4) + " mm"});
    q->cifras(c, 112);
  }
  q->avisos(r["avisos"]);
  if (r.contains("nc_calibrado")) {
    const json n = r["nc_calibrado"];
    const double usado = p_.j["comunes"].contains("nc") ? p_.j["comunes"]["nc"]["v"].get<double>() : NaN;
    if (!(std::fabs(usado - n["v"].get<double>()) < .051))
      q->seccion("Calibrar con los caudales medidos", "Con un número de curva de " + numero_es(n["v"], 3) + " la tormenta da el caudal medido para " + numero_es(n["T"], 3) + " años.", "Usar " + numero_es(n["v"], 3), [this, n] { usa_nc(n); });
  }
  if (cr.is_object()) {
    for (auto& g : cr["graficos"])
      if (g["tabla"] != "resumen") q->grafica(g, cr["tablas"], false, 300);
    if (r["resumen"].contains("graficos")) q->grafica(r["resumen"]["graficos"][0], r["resumen"]["tablas"], false, 300);
  }
  for (auto* x : {&aj, &idf, &mx, &te})
    if (x->is_object())
      for (auto& g : (*x)["graficos"]) q->grafica(g, (*x)["tablas"], false, 300);
  if (cr.is_object()) {
    q->seccion("Caudales de diseño", {}, "Paso a paso", ver("crecida"));
    q->tabla(cr["tablas"][0], true, 9);
    if (r["resumen"].contains("tablas")) q->tabla(r["resumen"]["tablas"][0], false, 9);
  }
  q->seccion("Lluvia de diseño", {}, "Paso a paso", ver("ajuste"));
  q->tabla(aj["tablas"][0], false, 9);
  q->seccion("Distribuciones probadas", "Ordenadas de la que mejor se ajusta a la peor", "Paso a paso", ver("frecuencia"));
  q->tabla(fr["tablas"][0], true, 12);
  for (auto& p : r["pasos"])
    for (auto& t : p["resultado"]["tablas"])
      if (t["filas"].size() > 1) q->guarda_tabla(t);
  q->fin();
}

// ---------- Caudales diarios
void Ventana::calcula_caudales() {
  json d = json::object();
  fCau_->hide();
  const bool mide = !cQ_["caudal"]->currentData().toString().isEmpty();
  try {
    auto elige = [&](const char* k, const char* n) {
      QString t = cQ_[k]->currentData().toString();
      if (t.isEmpty()) throw Error("falta", std::string("Falta ") + n + ". Importe la serie.");
      return t;
    };
    const int kl = elige("lluvia", "la lluvia").toInt();
    const QStringList cl = elige("clima", "la evapotranspiración o la temperatura").split(':');
    d = datos_de_modelo(p_, kl);
    const json base = serie_json(kl);
    d.erase("caudal");
    if (cl[0] == "etp")
      d["etp"] = alinea(base, serie_json(cl[1].toInt()));
    else {
      d.erase("etp");
      if (cl[0] == "tmed") d["tmed"] = alinea(base, serie_json(cl[1].toInt()));
      else d.erase("tmed"), d["tmin"] = alinea(base, serie_json(cl[1].toInt())), d["tmax"] = alinea(base, serie_json(cl[2].toInt()));
    }
    d["area"] = lee(eQ_["area"], "el área", true);
    d.erase("lat");
    if (double x = lee(eQ_["lat"], "la latitud", cl[0] != "etp"); !std::isnan(x)) d["lat"] = x;
    d["calentamiento"] = lee(eQ_["calentamiento"], "el calentamiento", true);
    if (mide) {
      d["caudal"] = alinea(base, serie_json(cQ_["caudal"]->currentData().toInt()));
      d["objetivo"] = ss(cQ_["objetivo"]->currentData().toString());
      const QString fa = eQ_["desde"]->text().trimmed(), fb = eQ_["hasta"]->text().trimmed();
      if (fa.isEmpty() != fb.isEmpty()) throw Error("falta", "Para calibrar con un periodo ponga las dos fechas.");
      if (!fa.isEmpty()) {
        const int a = a_fecha(ss(fa)), b = a_fecha(ss(fb));
        if (!a || !b || a >= b) throw Error("dato", "No se entiende el periodo para calibrar. Escriba las fechas como 01/09/2018.");
        d["periodo"] = p_.j["conocido"]["periodo"] = {a, b};
      } else if (p_.j.contains("conocido"))
        p_.j["conocido"].erase("periodo");
      d["parte"] = lee(eQ_["parte"], "la parte para calibrar", true);
      json m = json::array();
      for (auto i = kQ_.begin(); i != kQ_.end(); ++i)
        if (i.value()->isChecked()) m.push_back(ss(i.key()));
      if (m.empty()) throw Error("falta", "Marque al menos un modelo.");
      d["modelos"] = m;
      d["algoritmo"] = ss(cQ_["algoritmo"]->currentData().toString());
      if (double x = lee(eQ_["evaluaciones"], "el número de simulaciones", false); !std::isnan(x)) d["evaluaciones"] = (int)std::clamp(x, 200.0, 200000.0);
      if (p_.j["comunes"].contains("topografia")) d["topografia"] = p_.j["comunes"]["topografia"]["v"];
      if (const std::string ni = ss(cQ_["nieve"]->currentData().toString()); ni != "no") {
        if (!d.contains("tmed") && !d.contains("tmin")) throw Error("falta", "Para contar la nieve hace falta la temperatura.");
        if (!p_.j["comunes"].contains("franjas_z")) throw Error("falta", "Para contar la nieve delimite primero la cuenca: hacen falta sus franjas de altitud.");
        d["nieve"] = ni;
        d["franjas"] = p_.j["comunes"]["franjas_z"]["v"];
        d["z"] = lee(eQ_["z"], "la altitud de la temperatura", true);
      }
    } else {
      const std::string sa = ss(cQ_["saber"]->currentData().toString());
      d["saber"] = sa;
      p_.j["conocido"]["saber"] = sa;
      if (sa == "medio") {
        const double q = lee(eQ_["q_medio"], "el caudal medio", true);
        if (p_.j["conocido"].value("q_medio", json()) != q) p_.j["conocido"].erase("nota");  // la nota era del dato de antes
        d["q_medio"] = p_.j["conocido"]["q_medio"] = q;
        if (p_.j["conocido"].contains("nota")) d["q_nota"] = p_.j["conocido"]["nota"];
      }
      if (sa == "meses") {
        if (!p_.j["conocido"].contains("q_meses")) throw Error("falta", "Faltan los 12 caudales medios.");
        d["q_meses"] = p_.j["conocido"]["q_meses"];
      }
      if (sa != "nada") d["tolerancia"] = std::clamp(lee(eQ_["tolerancia"], "cuánto puede apartarse", true), 1.0, 100.0);
      d["ganancia"] = std::clamp(lee(eQ_["ganancia"], "el agua de otra cuenca", true), 0.0, 100.0);
      d["muestras"] = (int)std::clamp(lee(eQ_["muestras"], "el número de juegos", true), 200.0, 100000.0);
    }
  } catch (const Error& e) {
    fCau_->setText(e.what());
    fCau_->show();
    return;
  }
  bCau_->setEnabled(false);
  auto r = std::make_shared<json>();
  const int turno = turno_;
  tareas_->lanza(
      mide ? "Calibrar los modelos" : "Generar el caudal", [r, d, mide](Contexto& c) { *r = mide ? estudio_caudales(d, c) : estudio_sin_aforo(d, c); },
      [this, r, d, turno, mide] {
        bCau_->setEnabled(true);
        if (turno != turno_) return;
        p_.recuerda();
        json e{{"fuente", d["fuente"]}, {"inicio", mide ? (*r)["desde"] : d["inicio"]}, {"area", d["area"]}, {"modelos", d.value("modelos", json::array())}, {"dias", mide ? (*r)["dias"] : json(d["lluvia"].size())}, {"calentamiento", mide ? d["calentamiento"] : json(0)}};
        p_.j["estudios"]["caudales"] = {{"fecha", ahora()}, {"datos", e}, {"resultado", *r}};
        p_.cambiado = true;
        p_.anota(mide ? "Caudales diarios calculados" : "Caudal generado desde la lluvia");
        muestra_caudales();
        refresca();
      },
      [this](const Error& e) {
        bCau_->setEnabled(true);
        if (e.codigo == "cancelado") return;
        fCau_->setText(e.what());
        fCau_->show();
      });
}
// El caudal simulado pasa a ser una serie, marcada como generada. Así lo usan la curva de duración, los reservorios y los demás
void Ventana::usa_caudal() {
  if (!p_.j["estudios"].contains("caudales")) return;
  const json &E = p_.j["estudios"]["caudales"], &r = E["resultado"];
  const bool ge = r.value("modo", "") == "generado";
  const json* t = nullptr;
  for (auto& x : r["resumen"]["tablas"])
    if (x["id"] == "extendida" || (!t && x["id"] == "diaria")) t = &x;
  if (!t) return;
  size_t c = 3;
  if (!ge && (*t)["id"] == "diaria") c = 3 + r.value("mejor", 0);
  const size_t w = E["datos"].value("calentamiento", 365.0);
  json v = json::array();
  for (size_t i = w; i < (*t)["filas"].size(); i++) v.push_back((*t)["filas"][i][c]);
  if (v.empty()) return;
  const json ini = (*t)["filas"][w][0];
  p_.recuerda();
  for (int i = (int)p_.j["series"].size() - 1; i >= 0; i--)
    if (es_generada(p_.j["series"][i])) p_.quita_serie(i);
  const std::string n = ge ? "Caudal generado" : "Caudal simulado";
  p_.j["series"].push_back({{"nombre", n}, {"unidad", "m³/s"}, {"tipo", "caudal"}, {"generada", true}, {"inicio", (int)ini.get<double>()}, {"v", v}});
  p_.cambiado = true;
  p_.anota("Serie: " + n);
  refresca();
  llena_formularios();
  muestra_caudales();
  dice(qs(json(n)) + " ya está en Series. La curva de duración, el caudal ecológico y los reservorios lo toman de ahí.", 12000);
}
void Ventana::muestra_caudales() {
  auto* q = tCau_;
  if (!p_.j["estudios"].contains("caudales")) {
    const bool mide = busca_serie(p_.j, "caudal") >= 0;
    q->vacio("calibrar", mide ? "Caudales diarios, de una vez" : "Caudales, aunque no haya estación de aforo",
             mide ? "Con las series de lluvia, temperatura y caudal, el programa calibra los modelos que marque, los comprueba con años que no usó y los compara."
                  : "Con la lluvia y la temperatura, el programa genera el caudal de cada día y dice cuánto puede fallar. Si conoce el caudal medio del río, escríbalo a la derecha: mejora mucho el resultado. Y si tiene un caudal medido, impórtelo y el programa calibrará los modelos.",
             p_.j["series"].empty() ? "Importar series…" : mide ? "Calibrar y calcular" : "Generar el caudal", [this] { p_.j["series"].empty() ? importa_dialogo() : calcula_caudales(); });
    return;
  }
  const json &E = p_.j["estudios"]["caudales"], &r = E["resultado"], &d = E["datos"], &z = r["resumen"];
  q->limpia();
  for (auto& p : r["pasos"]) q->apunta(qs(p["titulo"]), p["resultado"]);
  const bool ge = r.value("modo", "") == "generado";
  bool puesto = false;
  for (auto& s : p_.j["series"]) puesto |= es_generada(s);
  auto seguir = [&] {
    auto* w = new QWidget;
    auto* h = new QHBoxLayout(w);
    h->setContentsMargins(0, 2, 0, 2);
    h->addWidget(boton(this, "serie", puesto ? "Volver a ponerlo como serie" : "Usar este caudal en el proyecto", [this] { usa_caudal(); }, !puesto));
    h->addWidget(menor(puesto ? "Ya está entre las series del proyecto." : "Pasa a las series, marcado como simulado, para la curva de duración, el caudal ecológico o un reservorio."), 1);
    q->agrega(w);
  };
  if (ge) {
    json g;
    for (auto& p : r["pasos"])
      if (p["clave"] == "generado") g = p["resultado"];
    const double m = val(g, "medio"), lo = val(g, "medio_lo"), hi = val(g, "medio_hi"), ar = val(g, "aridez");
    const bool nada = r["saber"] == "nada";
    q->cabecera("Caudal generado desde la lluvia", "Desde " + fecha_txt(d["inicio"]) + ", " + numero_es(d["dias"], 6) + " días. Cuenca de " + numero_es(d["area"], 4) + " km². Nadie lo ha medido: lo da un modelo.");
    q->frase("El caudal medio sale en <b>" + numero_es(m, 3) + " m³/s</b>, y puede estar entre <b>" + numero_es(lo, 2) + "</b> y <b>" + numero_es(hi, 2) + "</b>. " +
             (nada ? ar > 2 ? "La cuenca es seca y el volumen es muy incierto: <b>dé un caudal conocido a la derecha</b> antes de usarlo." : "Tómelo como un orden de magnitud."
                   : "El volumen sigue el caudal que usted dio; el reparto en los días lo pone el modelo."));
    QVector<Cifra> c;
    for (auto [id, n, u] : {std::tuple{"lamina", "Escurre en el año", "mm"}, {"coef", "De la lluvia, escurre", "%"}, {"q75", "Al 75 % del tiempo", "m³/s"}, {"q95", "Al 95 % del tiempo", "m³/s"}, {"q_turc", "Medio, según Turc y Pike", "m³/s"}, {"factor_lluvia", "Lluvia multiplicada por", ""}})
      if (const double x = val(g, id) * (std::string(id) == "coef" ? 100 : 1); std::string(id) != "factor_lluvia" || x != 1) c.push_back({n, numero_es(x, 3), u, {}});
    q->cifras(c, 140);
    q->avisos(r["avisos"]);
    seguir();
    for (size_t i = 0; i < z["graficos"].size(); i++) q->grafica(z["graficos"][i], z["tablas"], !i, i ? 290 : 330);
    for (auto& t : z["tablas"])
      if (t["id"] == "comparacion") q->seccion("Caudal medio según cada método"), q->tabla(t, true, 6);
      else if (t["id"] == "mensual") q->seccion("Caudal generado de cada mes"), q->tabla(t, true, 14);
      else q->guarda_tabla(t);
    for (auto& p : r["pasos"])
      for (auto& w : p["resultado"]["tablas"])
        if (p["clave"] != "generado") q->guarda_tabla(w);
    q->fin();
    return;
  }
  q->cabecera("Caudales diarios", "Desde " + fecha_txt(d["inicio"]) + ", " + numero_es(d["dias"], 6) + " días. Cuenca de " + numero_es(d["area"], 4) + " km².");
  auto& cm = z["tablas"][0];
  QVector<Cifra> c;
  int mj = -1;
  double kg = -1e9;
  for (size_t i = 0; i < cm["filas"].size(); i++) {
    const bool co = cm["filas"][i][4].is_number();
    const json& k = co ? cm["filas"][i][4] : cm["filas"][i][1];
    if (k.is_number() && k.get<double>() > kg) kg = k, mj = (int)i;
    c.push_back({qs(cm["rotulos"][i]), k.is_number() ? numero_es(k, 3) : "–", co ? "KGE en la comprobación" : "KGE", "1 es perfecto. Menos de -0.41 es peor que usar el caudal medio."});
  }
  if (mj >= 0)
    q->frase("<b>" + qs(cm["rotulos"][mj]) + "</b> es el que mejor reproduce el caudal, con KGE de <b>" + numero_es(kg, 2) + "</b>" + (cm["filas"][mj][4].is_number() ? " en años que no usó para calibrarse." : ".") + (kg < .5 ? " Es un ajuste pobre: revise las series, el área y el calentamiento antes de usarlo." : ""));
  q->cifras(c, 190);
  q->avisos(r["avisos"]);
  seguir();
  for (size_t i = 0; i < z["graficos"].size(); i++) q->grafica(z["graficos"][i], z["tablas"], !i, i ? 290 : 330);
  q->seccion("Comparación");
  q->tabla(cm, true);
  for (auto& p : r["pasos"]) {
    json x = p["resultado"];
    const QString t = qs(p["titulo"]);
    q->seccion(t, {}, "Paso a paso", [this, t] { pasos_de(t); });
    json av = json::array();
    for (auto& a : x["avisos"])
      if (a["nivel"] != "nota") av.push_back(a);
    q->avisos(av);
    QVector<Cifra> v;
    for (auto& w : x["valores"]) v.push_back({qs(w["nombre"]), w["v"].is_number() ? numero_es(w["v"], 4) : "–", qs(w["unidad"]), {}});
    if (!v.isEmpty()) q->cifras(v, 132);
    for (auto& g : x["graficos"])
      if (g["tabla"] == "avance") q->grafica(g, x["tablas"]);
    for (auto& w : x["tablas"]) q->guarda_tabla(w);
  }
  q->fin();
}
void Ventana::calcula_todo() {
  llena_formularios();
  const bool ll = busca_serie(p_.j, "lluvia") >= 0 || busca_serie(p_.j, "maximos") >= 0;
  if (!ll) return importa_dialogo();
  calcula_crecidas();
  if (busca_serie(p_.j, "lluvia") >= 0 && !eQ_["area"]->text().isEmpty() && cQ_["clima"]->count()) calcula_caudales();
  dice("Calculando crecidas y caudales…", 4000);
}

// ---------- Datos para un método suelto
struct EligeColumnas : QDialog {
  TablaTexto t;
  std::vector<QComboBox*> c;
  EligeColumnas(QWidget* p, const TablaTexto& x, const QString& titulo, const QStringList& campos) : QDialog(p), t(x) {
    setWindowTitle(titulo);
    resize(640, 460);
    auto* v = new QVBoxLayout(this);
    v->addWidget(menor(QString("%1 filas.").arg(t.filas.size())));
    auto* f = new QFormLayout;
    int k = 0;
    for (auto& n : campos) {
      auto* b = new QComboBox;
      for (auto& h : t.cabecera) b->addItem(QString::fromStdString(h));
      b->setCurrentIndex(std::min(k++, b->count() - 1));
      f->addRow(n, b);
      c.push_back(b);
    }
    v->addLayout(f);
    auto* w = new QTableWidget(std::min<int>(12, t.filas.size()), t.cabecera.size());
    QStringList h;
    for (auto& s : t.cabecera) h << QString::fromStdString(s);
    w->setHorizontalHeaderLabels(h);
    w->setEditTriggers(QAbstractItemView::NoEditTriggers);
    for (int i = 0; i < w->rowCount(); i++)
      for (int j = 0; j < w->columnCount(); j++) w->setItem(i, j, new QTableWidgetItem(QString::fromStdString(t.filas[i][j])));
    v->addWidget(w, 1);
    auto* b = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(b, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(b, &QDialogButtonBox::rejected, this, &QDialog::reject);
    v->addWidget(b);
  }
};
void Ventana::trae_archivo(const QString& campo) {
  auto* d = doc();
  if (!d) return;
  try {
    TablaTexto t;
    QString a = abre_archivo(this, "Traer datos", "Texto o CSV (*.csv *.txt *.tsv *.dat);;Todos los archivos (*)");
    if (a.isEmpty() || !lee_texto(a, t)) return;
    junta_fecha(t);
    json f = Registro::uno().ficha(ss(d->metodo));
    for (auto& e : f["entradas"])
      if (qs(e["id"]) == campo) {
        QStringList c;
        bool lista = e["tipo"] == "lista";
        if (lista)
          c << qs(e["nombre"]);
        else
          for (auto& x : e["columnas"]) c << qs(x["nombre"]) + (qs(x["unidad"]).isEmpty() ? "" : ", " + qs(x["unidad"]));
        EligeColumnas q(this, t, "Traer datos: " + qs(e["nombre"]), c);
        if (lista && t.cabecera.size() > 1) q.c[0]->setCurrentIndex(1);
        if (q.exec() != QDialog::Accepted) return;
        json o = json::array();
        for (auto& r : t.filas) {
          json z = json::array();
          for (auto* b : q.c) {
            const std::string& s = r[b->currentIndex()];
            int fe = a_fecha(s);
            double v = fe ? (campo == "serie" && !lista ? fe / 10000 : (double)fe) : a_numero(s, t.decimal);
            z.push_back(std::isnan(v) ? json(nullptr) : json(v));
          }
          o.push_back(lista ? z[0] : z);
        }
        json w{{ss(campo), o}};
        if (lista) {
          bool hay = false;
          for (auto& x : f["entradas"]) hay |= x["id"] == "inicio";
          if (hay && a_fecha(t.filas[0][0])) {
            Serie s = arma_serie(t, 0, q.c[0]->currentIndex());
            json u = json::array();
            for (double x : s.v) u.push_back(std::isnan(x) ? json(nullptr) : json(x));
            w = {{"inicio", s.inicio}, {ss(campo), u}};
          }
        }
        if (e.value("exige_origen", false)) w[ss(campo)] = {{"v", w[ss(campo)]}, {"origen", "medido"}};
        d->form->pon(w);
      }
  } catch (const Error& e) {
    falla("No se pudieron traer los datos", e);
  }
}
void Ventana::trae_serie(const QString& campo) {
  auto* d = doc();
  if (!d) return;
  // Si el programa sabe armar el campo desde las series (lluvia, ETP y caudal juntos, meses, años), lo hace
  if (json r = llena_de_series(p_, ss(d->metodo), serie_); r.contains(ss(campo))) {
    json w{{ss(campo), r[ss(campo)]}};
    for (auto* k : {"inicio", "mes_inicial"})
      if (r.contains(k)) w[k] = r[k];
    d->form->pon(w);
    dice("Puesto desde las series del proyecto: " + qs(r[ss(campo)]["nota"]));
    return;
  }
  const Entrada* en = nullptr;
  bool con_inicio = false;
  for (auto& x : Registro::uno().busca(ss(d->metodo)).ficha.entradas) {
    if (x.id == ss(campo)) en = &x;
    con_inicio |= x.id == "inicio";
  }
  const bool tabla = en && en->tipo == Tipo::Tabla;
  QStringList n;
  QList<int> k;
  for (size_t i = 0; i < p_.j["series"].size(); i++) {
    auto& s = p_.j["series"][i];
    if (es_anual(s) != tabla) continue;
    n << qs(s["nombre"]) + ", " + qs(s["unidad"]);
    k << i;
  }
  if (n.isEmpty()) {
    dice("El proyecto no tiene una serie que sirva aquí. Impórtela en Datos, Importar series.");
    return;
  }
  bool ok;
  QString e = QInputDialog::getItem(this, "Series del proyecto", "Serie", n, 0, false, &ok);
  if (!ok) return;
  auto& s = p_.j["series"][k[n.indexOf(e)]];
  json w{{ss(campo), tabla ? s["filas"] : s["v"]}};
  if (con_inicio) w["inicio"] = s["inicio"];
  d->form->pon(w);
}
}  // namespace ys
