// YakuSheds · Terreno, cuencas, mapas temáticos, 3D y capas propias.
#include <QActionGroup>
#include <QApplication>
#include <QBoxLayout>
#include <QButtonGroup>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDockWidget>
#include <QFileInfo>
#include <QFormLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QProgressDialog>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSlider>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableView>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <cmath>
#include "../data/fechas.h"
#include "../geospatial/limites.h"
#include "../visualization/grafica.h"
#include "../visualization/mapa.h"
#include "../visualization/tema.h"
#include "../visualization/teselas.h"
#include "../visualization/vista3d.h"
#include "ajustes.h"
#include "cinta.h"
#include "formulario.h"
#include "hojas.h"
#include "laminas.h"
#include "tablero.h"
#include "tareas.h"
#include "ventana.h"
namespace ys {
static double valor(const json& r, const char* id) {
  if (r.is_object())
    for (auto& v : r["valores"])
      if (v["id"] == id && v["v"].is_number()) return v["v"];
  return NaN;
}
static QColor color_cuenca(int k) {
  static const char* C[] = {"#0a7486", "#c4541a", "#1c62a8", "#8a4fbf", "#a87a00", "#c23b6b", "#0b8f7a"};
  return QColor(C[k % 7]);
}
std::shared_ptr<Cuenca> Ventana::la_cuenca() const { return cu_.value(QString::fromStdString(p_.activa())); }

// ---------- Armado
static QWidget* rueda(QWidget* w) {
  auto* s = new QScrollArea;
  s->setWidgetResizable(true);
  s->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  s->setWidget(w);
  return s;
}
void Ventana::arma_mapa() {
  auto* pila = pilaMapa_;
  auto flota = [](QWidget* p) {
    auto* f = new QFrame(p);
    f->setObjectName("flota");
    f->setCursor(Qt::ArrowCursor);
    return f;
  };
  auto planta3d = [this] {
    auto* s = new Segmentos({"Planta", "En 3D"});
    connect(s, &Segmentos::cambia, this, [this](int i) { vista_mapa(i ? 2 : 0); });
    segs_ << s;
    return s;
  };
  // --- Planta
  mapa_ = new Mapa;
  {
    auto* g = new QGridLayout(mapa_);
    g->setContentsMargins(12, 12, 12, 12);
    auto* f = flota(mapa_);
    auto* q = new QVBoxLayout(f);
    q->setContentsMargins(2, 2, 2, 2);
    q->setSpacing(0);
    auto herr = [&](const char* ic, const char* t, int m) {
      auto* b = herramienta(f, ic, "", t, {});
      b->setCheckable(true);
      connect(b, &QToolButton::clicked, this, [this, m] { m == Mapa::Salida && mapa_->modo() != m ? marca_salida() : modo_mapa(mapa_->modo() == m ? Mapa::Mover : m); });
      bModo_.push_back({m, b});
      q->addWidget(b);
    };
    herr("mano", "Mover el mapa", Mapa::Mover);
    herr("salida", "Marcar la salida de una cuenca (Ctrl+D)", Mapa::Salida);
    herr("medir", "Medir distancias y áreas", Mapa::Medir);
    herr("perfil", "Perfil del terreno por donde usted trace", Mapa::Perfil);
    auto* r = new QFrame;
    r->setObjectName("raya");
    r->setFixedHeight(1);
    q->addWidget(r);
    q->addWidget(herramienta(f, "mas", "", "Acercar", [this] { mapa_->acerca(1.5); }));
    q->addWidget(herramienta(f, "menos", "", "Alejar", [this] { mapa_->acerca(1 / 1.5); }));
    q->addWidget(herramienta(f, "cuenca", "", "Ver la cuenca completa", [this] { mapa_->encuadra("activa"); }));
    g->addWidget(f, 0, 0, Qt::AlignTop | Qt::AlignLeft);
    g->addWidget(planta3d(), 0, 1, Qt::AlignTop | Qt::AlignLeft);
    g->setColumnStretch(1, 1);
    g->setRowStretch(1, 1);
  }
  spMapa_ = new QSplitter(Qt::Vertical);
  spMapa_->addWidget(mapa_);
  cajon_ = new QWidget;
  cajon_->setObjectName("hoja");
  cajon_->setAttribute(Qt::WA_StyledBackground);
  cajonL_ = new QHBoxLayout(cajon_);
  cajonL_->setContentsMargins(8, 6, 8, 6);
  cajonL_->setSpacing(8);
  spMapa_->addWidget(cajon_);
  spMapa_->setStretchFactor(0, 1);
  spMapa_->setSizes({560, 220});
  spMapa_->setChildrenCollapsible(false);
  cajon_->hide();
  pila->addWidget(spMapa_);
  // --- Morfología
  morf_ = new Hojas;
  connect(morf_, &Hojas::cambia, this, [this] {
    if (vista_ == 1) contexto();
  });
  pila->addWidget(morf_);
  // --- 3D
  v3_ = new Vista3D;
  {
    auto* g = new QVBoxLayout(v3_);
    g->setContentsMargins(12, 12, 12, 12);
    auto* fila = new QHBoxLayout;
    fila->setSpacing(8);
    fila->addWidget(planta3d(), 0, Qt::AlignTop);
    auto* f = flota(v3_);
    auto* h = new QHBoxLayout(f);
    h->setContentsMargins(8, 2, 4, 2);
    h->setSpacing(4);
    cTex_ = new QComboBox;
    cTex_->setAccessibleName("Qué se dibuja sobre el relieve");
    cTex_->addItem("Altitud", "altitud");
    cTex_->addItem("Mapa temático", "tema");
    cTex_->addItem("Mapa base", "base");
    h->addWidget(cTex_);
    connect(cTex_, &QComboBox::activated, this, [this] { refresca_3d(); });
    h->addSpacing(8);
    h->addWidget(new QLabel("Alturas"));
    sEx_ = new QSlider(Qt::Horizontal);
    sEx_->setRange(10, 50);
    sEx_->setValue(16);
    sEx_->setFixedWidth(110);
    sEx_->setToolTip("Exagerar las alturas");
    sEx_->setAccessibleName("Exageración de las alturas");
    h->addWidget(sEx_);
    connect(sEx_, &QSlider::valueChanged, this, [this](int v) { v3_->pon_exageracion(v / 10.0); });
    auto* en = new QCheckBox("Alrededores");
    connect(en, &QCheckBox::toggled, this, [this](bool s) {
      v3_->pon_entorno(s);
      refresca_3d();
    });
    h->addSpacing(6);
    h->addWidget(en);
    b3Giro_ = herramienta(this, "giro", "Girar", "Girar solo", {});
    b3Giro_->setCheckable(true);
    connect(b3Giro_, &QToolButton::toggled, v3_, &Vista3D::gira);
    h->addWidget(b3Giro_);
    auto* ba = herramienta(this, "gota", "Agua", "Ver correr el agua", {});
    ba->setCheckable(true);
    connect(ba, &QToolButton::clicked, this, &Ventana::agua);
    bAgua_ << ba;
    h->addWidget(ba);
    h->addWidget(herramienta(this, "foto", "", "Guardar lo que se ve como imagen", [this] { guarda_3d(false); }));
    h->addWidget(herramienta(this, "video", "", "Guardar una vuelta completa como animación GIF", [this] { guarda_3d(true); }));
    fila->addWidget(f, 0, Qt::AlignTop);
    fila->addStretch(1);
    g->addLayout(fila);
    g->addStretch(1);
  }
  pila->addWidget(v3_);

  connect(mapa_, &Mapa::salida, this, [this](double x, double y) { delimita_en(x, y); });
  connect(mapa_, &Mapa::sobre, this, [this](double x, double y, double z) {
    lPos_->setText(std::isnan(x) ? QString() : "E " + numero_es(std::round(x), 9) + "   N " + numero_es(std::round(y), 9) + (std::isnan(z) ? "" : "   " + numero_es(std::round(z), 5) + " m"));
  });
  connect(mapa_, &Mapa::movido, this, [this] {
    double e = mapa_->escala(), q = std::pow(10, std::floor(std::log10(std::max(e, 1.0))) - 1);
    lEsc_->setText(e > 0 ? "1:" + numero_es(std::round(e / q) * q, 9) : "");
  });
  connect(mapa_, &Mapa::elige, this, &Ventana::activa);
  connect(mapa_, &Mapa::borra, this, [this] {
    if (!p_.activa().empty()) quita_cuenca(QString::fromStdString(p_.activa()));
  });
  connect(mapa_, &Mapa::linea, this, [this](const QVector<QPointF>& l, bool fin) {
    if (l.isEmpty()) {
      statusBar()->clearMessage();
      return;
    }
    double L = 0, A = 0;
    for (int i = 1; i < l.size(); i++) L += std::hypot(l[i].x() - l[i - 1].x(), l[i].y() - l[i - 1].y());
    for (int i = 0; i < l.size(); i++) {
      auto &a = l[i], &b = l[(i + 1) % l.size()];
      A += a.x() * b.y() - b.x() * a.y();
    }
    if (mapa_->modo() == Mapa::Medir)
      dice("Distancia: " + numero_es(L / 1000, 4) + " km" + (l.size() > 2 ? "     Área encerrada: " + numero_es(std::fabs(A) / 2e6, 4) + " km²" : ""), 0);
    if (fin && mapa_->modo() == Mapa::Perfil) perfil_trazo(l);
  });
  connect(tareas_, &Tareas::avance, this, [this](const QString& n, double a) {
    const bool t = n.startsWith("Leer") || n.startsWith("Preparar") || n.startsWith("Delimitar");
    mapa_->pon_espera(t ? n + "…" : QString(), a);
  });
  onda_.setInterval(40);
  connect(&onda_, &QTimer::timeout, this, [this] {
    auto t = mapa_->tema();
    if (!t) return anima_onda(false);
    frente_ += (t->v1 - t->v0) / 110;
    if (frente_ > t->v1 * 1.12) frente_ = t->v0;
    mapa_->pon_frente(frente_);
  });
  if (QString b = QSettings().value("base").toString(); !b.isEmpty()) mapa_->pon_base(b);
  arma_panel_mapa();
}
void Ventana::modo_mapa(int m) {
  if (m != Mapa::Mover && !relieve_) {
    m = Mapa::Mover;
    dice("Abra primero un terreno.");
  }
  if (m != Mapa::Mover && (principal_->currentIndex() != PMapa || vista_)) espacio(HCuenca), vista_mapa(0);
  mapa_->modo((Mapa::Modo)m);
  for (auto& [k, b] : bModo_) b->setChecked(k == m);
  if (m == Mapa::Medir || m == Mapa::Perfil) dice("Haga clic en cada punto. Doble clic o Intro para terminar, Esc para borrar.", 0);
}
void Ventana::pon_ver(const QString& c, bool s) {
  mapa_->pon_ver(c, s);
  for (auto* b : bVer_[c]) b->setChecked(s);
}
void Ventana::agua(bool s) {
  for (auto* b : bAgua_) b->setChecked(s);
  mapa_->anima_agua(s && la_cuenca());
  v3_->agua(s && vista_ == 2);
}
void Ventana::arma_panel_mapa() {
  auto arbol = [this](const QString& n, int c) {
    auto* t = new QTreeWidget;
    t->setHeaderHidden(true);
    t->setRootIsDecorated(false);
    t->setIndentation(0);
    t->setColumnCount(c);
    t->setAccessibleName(n);
    t->setObjectName("lista");
    return t;
  };
  // --- A la derecha: las cuencas y las propiedades de la que está en uso
  auto* w = new QWidget;
  auto* q = new QVBoxLayout(w);
  q->setContentsMargins(0, 6, 0, 8);
  q->setSpacing(4);
  lCuencas_ = arbol("Cuencas del proyecto", 3);
  lCuencas_->header()->setStretchLastSection(false);
  lCuencas_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
  lCuencas_->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
  lCuencas_->header()->setSectionResizeMode(2, QHeaderView::Fixed);
  lCuencas_->header()->resizeSection(2, 30);
  lCuencas_->setEditTriggers(QAbstractItemView::EditKeyPressed);
  auto* lc = new QWidget;
  auto* lq = new QVBoxLayout(lc);
  lq->setContentsMargins(10, 0, 6, 0);
  lq->addWidget(lCuencas_);
  q->addWidget(lc);
  connect(lCuencas_, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* i, int c) {
    QString id = i->data(0, Qt::UserRole).toString();
    if (c == 2)
      quita_cuenca(id);
    else
      activa(id);
  });
  connect(lCuencas_, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* i, int c) {
    if (c == 0) lCuencas_->editItem(i, 0);
  });
  connect(lCuencas_, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem* i, int c) {
    if (llenando_ || c) return;
    auto* q = p_.cuenca(ss(i->data(0, Qt::UserRole).toString()));
    if (!q) return;
    const bool ve = i->checkState(0) == Qt::Checked;
    const std::string n = ss(i->text(0).trimmed());
    if (!n.empty()) (*q)["nombre_propio"] = n;
    (*q)["visible"] = ve;
    if ((*q)["id"] == p_.activa()) p_.j["cuenca"]["nombre_propio"] = (*q)["nombre_propio"];
    p_.cambiado = true;
    refresca_mapa();
    refresca_arbol();
    refresca_resumen();
  });
  props_ = new Acordeon;
  q->addWidget(props_, 1);
  panelMapa_ = rueda(w);
  // --- A la izquierda: qué se ve en el mapa
  capasA_ = new Acordeon;
  capasA_->seccion("ojo", "Qué se ve");
  for (auto [id, t] : {std::pair{"limites", "Límites de las cuencas"}, {"cauce", "Cauce principal"}, {"red", "Ríos de la cuenca"}, {"rios", "Ríos de todo el terreno"}, {"curvas", "Curvas de nivel"}, {"rotulos", "Nombres"}, {"altitud", "Altitud en colores"}, {"sombra", "Relieve sombreado"}, {"atenua", "Atenuar lo que está fuera"}}) {
    auto* k = new QCheckBox(t);
    k->setChecked(mapa_->ve(id));
    connect(k, &QCheckBox::clicked, this, [this, id = QString(id)](bool s) { pon_ver(id, s); });
    bVer_[id] << k;
    capasA_->agrega(k);
  }
  auto* kg = new QCheckBox("Gráficos debajo del mapa");
  kg->setChecked(QSettings().value("cajon", true).toBool());
  connect(kg, &QCheckBox::clicked, this, [this](bool s) {
    QSettings().setValue("cajon", s);
    refresca_cajon();
  });
  capasA_->agrega(kg);
  kLim_ = new QCheckBox("Límites políticos (INEI)");
  kLim_->setToolTip("Provincias y distritos del Perú. Son de referencia: no sirven para demarcar.");
  connect(kLim_, &QCheckBox::toggled, this, &Ventana::pon_limites);
  capasA_->agrega(kLim_);
  capasA_->seccion("isocronas", "Mapas temáticos");
  lTemas_ = arbol("Mapas temáticos", 1);
  lTemas_->setIndentation(10);
  QString g;
  QTreeWidgetItem* p = nullptr;
  for (auto& c : productos()) {
    if (g != QString::fromStdString(c.grupo)) {
      g = QString::fromStdString(c.grupo);
      p = new QTreeWidgetItem(lTemas_, {g});
      p->setFlags(Qt::ItemIsEnabled);
      QFont f = font();
      f.setWeight(QFont::DemiBold);
      p->setFont(0, f);
      p->setExpanded(true);
    }
    auto* i = new QTreeWidgetItem(p, {QString::fromStdString(c.nombre)});
    i->setData(0, Qt::UserRole, QString::fromStdString(c.id));
    i->setToolTip(0, QString::fromStdString(c.que));
  }
  lTemas_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  int filas = 0;
  for (QTreeWidgetItemIterator i(lTemas_); *i; ++i, filas++) (*i)->setSizeHint(0, QSize(0, 25));
  lTemas_->setFixedHeight(25 * filas + 6);
  connect(lTemas_, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* i) {
    if (QString id = i->data(0, Qt::UserRole).toString(); !id.isEmpty()) tema(id);
  });
  connect(lTemas_, &QTreeWidget::itemActivated, lTemas_, &QTreeWidget::itemClicked);
  capasA_->agrega(lTemas_);
  auto* tr = new QWidget;
  resumenT_ = new QVBoxLayout(tr);
  resumenT_->setContentsMargins(0, 0, 0, 0);
  resumenT_->setSpacing(8);
  capasA_->agrega(tr);
  capasA_->seccion("capas", "Capas propias");
  lCapas_ = arbol("Capas propias", 2);
  lCapas_->header()->setStretchLastSection(false);
  lCapas_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
  lCapas_->header()->setSectionResizeMode(1, QHeaderView::Fixed);
  lCapas_->header()->resizeSection(1, 30);
  lCapas_->setFixedHeight(10);
  capasA_->agrega(lCapas_);
  connect(lCapas_, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* i, int c) {
    if (c != 1) return;
    p_.recuerda();
    int k = lCapas_->indexOfTopLevelItem(i);
    capasP_->removeAt(k);
    p_.j["capas"].erase(k);
    p_.cambiado = true;
    refresca_capas();
    refresca_arbol();
  });
  connect(lCapas_, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem* i, int c) {
    if (llenando_ || c) return;
    (*capasP_)[lCapas_->indexOfTopLevelItem(i)].visible = i->checkState(0) == Qt::Checked;
    QTimer::singleShot(0, this, [this] { refresca_capas(); });
  });
  capasA_->agrega(menor("SHP, GeoPackage, GeoJSON, KML o KMZ."));
  capasA_->agrega(boton(this, "mas", "Agregar…", [this] { agrega_capa_dialogo(); }));
  panelCapas_ = rueda(capasA_);
}
void Ventana::vista_mapa(int i) {
  vista_ = i;
  pilaMapa_->setCurrentIndex(i);
  for (auto* s : segs_) s->elige(i == 2);
  if (i == 1) refresca_morfologia();
  if (i == 2) refresca_3d();
  if (i != 2) b3Giro_->setChecked(false);
  v3_->agua(i == 2 && !bAgua_.isEmpty() && bAgua_[0]->isChecked());
  contexto();
}

// ---------- Terreno
void Ventana::abre_terreno_dialogo() {
  QString f = abre_archivo(this, "Abrir terreno", F_TERRENO);
  if (!f.isEmpty()) abre_terreno(f);
}
void Ventana::abre_terreno(const QString& ruta, std::function<void()> luego) {
  if (ruta.isEmpty()) return;
  espacio(HCuenca);
  vista_mapa(0);
  tareas_->cancela_todo();
  const int turno = ++turno_;
  auto m = std::make_shared<Malla>();
  auto rel = std::make_shared<std::shared_ptr<Relieve>>();
  std::string r = ss(QDir::fromNativeSeparators(ruta));
  if (!p_.j["cuencas"].empty() && p_.terreno() != r &&
      QMessageBox::question(this, "Otro terreno", "Al abrir otro terreno se quitan las cuencas del proyecto. ¿Seguir?") != QMessageBox::Yes)
    return;
  const int epsg = p_.terreno() == r && p_.j["terreno"].contains("epsg_pedido") ? p_.j["terreno"]["epsg_pedido"].get<int>() : 0;
  tareas_->lanza(
      "Leer el terreno",
      [m, rel, r, epsg](Contexto& c) {
        *m = lee_terreno(r, 0, c, epsg);
        *rel = std::make_shared<Relieve>(m);
      },
      [this, m, rel, r, luego, turno] {
        if (turno != turno_) return;
        malla_ = m;
        relieve_ = *rel;
        flujo_.reset();
        cu_.clear();
        quita_tema();
        mapa_->pon_flujo(nullptr, nullptr);
        mapa_->pon_terreno(relieve_);
        lCrs_->setText(QString::fromStdString(m->crs));
        if (p_.terreno() != r) {
          p_.pon_terreno(r, {{"crs", m->crs}, {"epsg", m->epsg}, {"celda_m", m->celda}, {"columnas", m->nx}, {"filas", m->ny}, {"reproyectado", m->reproyectada}});
          if (m->reproyectada) anota("El terreno estaba en otro sistema: se pasó a " + QString::fromStdString(m->crs) + " con celda de " + numero_es(m->celda) + " m");
        }
        refresca();
        refresca_mapa();
        if (kLim_->isChecked()) pon_limites(true);
        for (auto& c : json(p_.j["capas"])) agrega_capa(qs(c["ruta"]));
        auto f = std::make_shared<Flujo>();
        auto red = std::make_shared<std::shared_ptr<RedGeneral>>();
        tareas_->lanza(
            "Preparar el agua",
            [m, f, red](Contexto& c) {
              *f = calcula_flujo(*m, c);
              *red = std::make_shared<RedGeneral>(*m, *f, std::max(1.0, m->nx * (double)m->ny * m->celda * m->celda / 1e6 / 4000));
            },
            [this, f, red, luego, turno] {
              if (turno != turno_) return;
              flujo_ = f;
              mapa_->pon_flujo(flujo_, *red);
              if (luego)
                luego();
              else if (!p_.j["cuencas"].empty())
                rehace_cuencas();
              else if (espera_punto_) {
                QPointF q = *espera_punto_;
                espera_punto_.reset();
                delimita_en(q.x(), q.y());
              } else
                marca_salida();
            },
            [this](const Error& e) { falla("No se pudo preparar el terreno", e); });
      },
      [this](const Error& e) { falla("No se pudo abrir el terreno", e); });
}
void Ventana::marca_salida() {
  if (principal_->currentIndex() != PMapa || doc()) espacio(HCuenca);
  vista_mapa(0);
  if (!relieve_) {
    abre_terreno_dialogo();
    return;
  }
  modo_mapa(Mapa::Salida);
  mapa_->setFocus();
  dice(flujo_ ? "Haga clic en el río, donde termina la cuenca. Al pasar el ratón se ve cuánta área llega a cada punto."
              : "El agua aún se está preparando. Puede marcar ya: la cuenca saldrá en cuanto termine.", 0);
}
void Ventana::escribe_salida() {
  if (!relieve_) return marca_salida();
  QDialog d(this);
  d.setWindowTitle("Salida de la cuenca");
  auto* f = new QFormLayout(&d);
  auto *x = new QLineEdit, *y = new QLineEdit;
  f->addRow("Este o longitud", x);
  f->addRow("Norte o latitud", y);
  f->addRow(menor("En " + QString::fromStdString(malla_->crs) + ", o en grados decimales (sur y oeste con signo menos)."));
  auto* b = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  connect(b, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  connect(b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  f->addRow(b);
  if (d.exec() != QDialog::Accepted) return;
  bool a, c;
  double u = lee_numero(x->text(), &a), v = lee_numero(y->text(), &c);
  if (!a || !c) return falla("No se pudo delimitar", Error("dato", "Las coordenadas no se entienden."));
  try {
    if (std::fabs(u) <= 180 && std::fabs(v) <= 90) a_terreno(*malla_, u, v);
    delimita_en(u, v);
  } catch (const Error& e) {
    falla("No se pudo delimitar", e);
  }
}
void Ventana::pide_umbral() {
  bool ok;
  auto c = la_cuenca();
  double v = QInputDialog::getDouble(this, "Red de ríos", "Un río empieza cuando recibe esta área (km²).\nCon 0, el programa la elige según el tamaño de la cuenca.",
                                     umbral_ > 0 ? umbral_ : c ? c->umbral : 1, 0, 10000, 3, &ok);
  if (!ok) return;
  umbral_ = v;
  if (c && flujo_) {
    p_.recuerda();
    delimita_celda(malla_->celda_en(c->x, c->y), QString::fromStdString(p_.activa()), {});
  }
}

// ---------- Cuencas
void Ventana::delimita_en(double x, double y, std::function<void()> luego) {
  if (!flujo_) {
    if (relieve_) {
      espera_punto_ = QPointF(x, y);
      dice("Punto marcado. La cuenca saldrá en cuanto termine de prepararse el agua.", 0);
    }
    return;
  }
  try {
    auto s = propone_salidas(*malla_, *flujo_, x, y, std::max(150.0, 10 * malla_->celda));
    p_.recuerda();
    delimita_celda(s[0].celda, {}, luego);
  } catch (const Error& e) {
    falla("No se pudo delimitar", e);
  }
}
void Ventana::delimita_celda(int s, const QString& id, std::function<void()> luego, bool callada) {
  if (s < 0 || !flujo_) return;
  auto c = std::make_shared<Cuenca>();
  auto j = std::make_shared<json>();
  auto m = malla_;
  auto f = flujo_;
  const int turno = turno_;
  const std::string lim = ss(carpeta_datos() + "/limites/peru.gpkg");
  double um = umbral_;
  if (um <= 0) {  // según el tamaño de la cuenca, en un número redondo
    double a = f->acum[s] * m->celda * m->celda / 1e6 / 800, o = std::pow(10, std::floor(std::log10(std::max(a, .001))));
    um = std::max(.02, a / o < 1.5 ? o : a / o < 3.5 ? 2 * o : a / o < 7.5 ? 5 * o : 10 * o);
  }
  tareas_->lanza(
      "Delimitar la cuenca",
      [=](Contexto& q) {
        Contexto a = q;
        if (q.avance) a.avance = [g = q.avance](double x) { return g(.5 * x); };
        *c = delimita(*m, *f, s, um, a);
        *j = cuenca_json(*c);
        if (q.avance) a.avance = [g = q.avance](double x) { return g(.5 + .5 * x); };
        (*j)["morfologia"] = morfologia(*c, json::object(), a);
        try {
          (*j)["lugar"] = lugar_de(*c, lim);
        } catch (const Error&) {  // sin los límites no se sabe el lugar; lo demás no cambia
        }
      },
      [this, c, j, um, id, luego, turno, callada] {
        if (turno != turno_) return;
        QString n = id;
        if (id.isEmpty())
          n = QString::fromStdString(p_.agrega_cuenca(*j, c->x, c->y, um));
        else
          p_.cambia_cuenca(ss(id), *j, um);
        cu_[n] = c;
        if (p_.activa() == ss(n)) {
          double tc = valor((*j)["morfologia"], "tc");
          if (!std::isnan(tc)) comun("tc", tc, "calculado", "Mediana de las fórmulas válidas", false);
        }
        if (callada) {
          refresca_mapa();
          if (luego) luego();
          return;
        }
        if (mapa_->modo() == Mapa::Salida) modo_mapa(Mapa::Mover);
        if (!tema_.isEmpty()) quita_tema();
        for (auto& d : docs_) {
          json r = p_.rellena(ss(d->metodo));
          if (!r.empty()) d->form->pon(r);
        }
        refresca();
        refresca_mapa();
        refresca_cajon();
        if (vista_ == 1) refresca_morfologia();
        if (vista_ == 2) refresca_3d();
        mapa_->encuadra("activa");
        mapa_->anima_agua(bAgua_[0]->isChecked());
        dice(numero_es(c->area, 5) + " km². La morfología ya está calculada: véala a la derecha o con el botón Morfología.", 9000);
        if (luego) luego();
      },
      [this](const Error& e) { falla("No se pudo delimitar la cuenca", e); });
}
// Al abrir un proyecto o deshacer: vuelve a trazar las que falten
void Ventana::rehace_cuencas() {
  if (!flujo_) return;
  const bool antes = p_.cambiado;
  auto quedan = std::make_shared<int>(0);
  for (auto& c : p_.j["cuencas"]) {
    QString id = qs(c["id"]);
    if (cu_.contains(id) && std::fabs(cu_[id]->umbral - c["umbral_km2"].get<double>()) < 1e-9) continue;
    int s = malla_->celda_en(c["salida"]["x"], c["salida"]["y"]);
    if (s < 0) continue;
    ++*quedan;
    const double u = umbral_;
    umbral_ = c["umbral_km2"];
    delimita_celda(s, id, [this, quedan, antes] {
      if (--*quedan) return;
      p_.cambiado = antes;
      refresca();
      refresca_cajon();
      mapa_->encuadra("activa");
    }, true);
    umbral_ = u;
  }
  if (!*quedan) refresca_cajon();
}
void Ventana::activa(const QString& id) {
  if (id.isEmpty() || p_.activa() == ss(id)) return;
  p_.activa_cuenca(ss(id));
  if (auto* c = p_.cuenca(ss(id)); c && c->contains("morfologia"))
    if (double tc = valor((*c)["morfologia"], "tc"); !std::isnan(tc)) comun("tc", tc, "calculado", "Mediana de las fórmulas válidas", false);
  if (!tema_.isEmpty()) {
    QString t = tema_;
    quita_tema();
    if (t != "interpolado") tema(t);
  }
  refresca();
  refresca_mapa();
  refresca_cajon();
  if (vista_ == 1) refresca_morfologia();
  if (vista_ == 2) refresca_3d();
}
void Ventana::quita_cuenca(const QString& id) {
  auto* c = p_.cuenca(ss(id));
  if (!c) return;
  p_.recuerda();
  QString n = qs((*c)["nombre_propio"]);
  p_.quita_cuenca(ss(id));
  quita_tema();
  refresca();
  refresca_mapa();
  refresca_cajon();
  if (vista_) vista_mapa(p_.j["cuenca"].is_null() ? 0 : vista_);
  mapa_->encuadra("activa");
  dice(n + " quitada. Con Ctrl+Z vuelve.");
}
void Ventana::refresca_mapa() {
  QVector<CuencaMapa> v;
  int k = 0;
  for (auto& c : p_.j["cuencas"]) {
    QString id = qs(c["id"]);
    if (cu_.contains(id)) v.push_back({id, qs(c["nombre_propio"]), cu_[id], color_cuenca(k), c.value("visible", true)});
    k++;
  }
  mapa_->pon_cuencas(v, QString::fromStdString(p_.activa()));
}
void Ventana::refresca_lista() {
  llenando_ = true;
  lCuencas_->clear();
  int k = 0;
  for (auto& c : p_.j["cuencas"]) {
    auto* i = new QTreeWidgetItem(lCuencas_, {qs(c["nombre_propio"]), numero_es(c["valores"][0]["v"], 4) + " km²"});
    QPixmap p(14, 14);
    p.fill(Qt::transparent);
    QPainter q(&p);
    q.setRenderHint(QPainter::Antialiasing);
    q.setPen(Qt::NoPen);
    q.setBrush(color_cuenca(k++));
    q.drawRoundedRect(1, 1, 12, 12, 3, 3);
    i->setIcon(0, QIcon(p));
    i->setIcon(2, icono("cruz", colores().tinta2));
    i->setToolTip(0, "Clic para usarla, doble clic para cambiar el nombre. La casilla la muestra o la esconde.");
    i->setToolTip(2, "Quitar esta cuenca");
    i->setFlags(i->flags() | Qt::ItemIsEditable | Qt::ItemIsUserCheckable);
    i->setCheckState(0, c.value("visible", true) ? Qt::Checked : Qt::Unchecked);
    i->setData(0, Qt::UserRole, qs(c["id"]));
    i->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
    i->setSizeHint(0, QSize(0, 30));
    if (c["id"] == p_.activa()) {
      QFont f = lCuencas_->font();
      f.setWeight(QFont::DemiBold);
      i->setFont(0, f);
      i->setFont(1, f);
      lCuencas_->setCurrentItem(i);
    }
  }
  lCuencas_->setVisible(k);
  lCuencas_->setFixedHeight(std::min(6, std::max(1, k)) * 30 + 4);
  llenando_ = false;
}
void Ventana::refresca_resumen() {
  auto* t = props_;
  t->limpia();
  if (p_.j["cuencas"].empty()) {
    auto* w = new QWidget;
    auto* v = new QVBoxLayout(w);
    v->setContentsMargins(14, 6, 14, 0);
    v->setSpacing(10);
    v->addWidget(menor(relieve_ || !p_.j["terreno"].is_null()
                           ? "Haga clic en el río donde termina la cuenca. El límite, los ríos y todas las medidas salen solos."
                           : "Abra un terreno para empezar. Sirve un GeoTIFF en grados o en UTM, por ejemplo Copernicus GLO-30, SRTM o ALOS."));
    v->addWidget(boton(this, relieve_ ? "salida" : "raster", relieve_ ? "Marcar la salida" : "Abrir terreno…", [this] { relieve_ ? marca_salida() : abre_terreno_dialogo(); }, true));
    t->agrega(w);
    return;
  }
  auto& c = p_.j["cuenca"];
  if (c.is_object()) {
    const json& r = c.contains("morfologia") ? c["morfologia"] : c;
    auto* w = new QWidget;
    auto* v = new QVBoxLayout(w);
    v->setContentsMargins(14, 6, 14, 8);
    v->setSpacing(0);
    v->addWidget(menor("Área de " + qs(c["nombre_propio"])));
    auto* l = new QLabel(numero_es(valor(r, "area"), 5) + "<span style='font-size:13px;font-weight:400;color:" + colores().tinta2.name() + "'>&nbsp;km²</span>");
    l->setObjectName("grandota");
    l->setTextInteractionFlags(Qt::TextSelectableByMouse);
    v->addWidget(l);
    for (auto& a : c["avisos"])
      if (a["nivel"] == "grave") {
        auto* e = new QLabel("<b>No adoptar.</b> " + qs(a["texto"]));
        e->setWordWrap(true);
        e->setObjectName("error");
        v->addWidget(e);
      }
    t->agrega(w);
    auto grupo = [&](const char* ic, const char* n, std::initializer_list<const char*> ids, bool ab = true) {
      t->seccion(ic, n, ab);
      for (auto* id : ids)
        for (auto& x : r["valores"])
          if (x["id"] == id) t->fila(qs(x["nombre"]), (x["v"].is_number() ? numero_es(x["v"], 4) : QString("–")) + (qs(x["unidad"]).isEmpty() ? "" : " " + qs(x["unidad"])));
    };
    grupo("cuenca", "Forma", {"perimetro", "perimetro_celdas", "ancho", "kc", "kc_celdas", "kf", "rc", "re", "rect_l", "rect_b"});
    grupo("terreno", "Relieve", {"zmax", "zmed", "zmediana", "zmin", "relieve", "pendiente", "integral", "rel", "melton", "masividad", "orografico", "rugosidad", "pendiente_global"});
    grupo("perfil", "Cauce principal", {"cauce", "s1085", "simple", "compensada", "taylor", "sinuosidad", "lc"});
    grupo("red", "Red de ríos", {"orden", "orden_horton", "dd", "fc", "ct", "rb", "es", "mantenimiento", "textura"}, false);
    grupo("tiempo", "Tiempo de concentración", {"tc"});
    t->seccion("salida", "Salida", false);
    t->fila("Este", numero_es(std::round(c["salida"]["x"].get<double>()), 9) + " m");
    t->fila("Norte", numero_es(std::round(c["salida"]["y"].get<double>()), 9) + " m");
    if (relieve_) t->fila("Sistema", QString::fromStdString(malla_->crs));
    t->fila("Ríos desde", numero_es(c["umbral_km2"], 3) + " km²");
    if (c.contains("lugar") && c["lugar"].is_object()) {
      t->seccion("zona", "Ubicación", true);
      for (auto [k, n] : {std::pair{"departamento", "Departamento"}, {"provincia", "Provincia"}, {"distrito", "Distrito"}})
        if (c["lugar"].contains(k)) t->fila(n, qs(c["lugar"][k]));
    }
  }
  auto* w = new QWidget;
  auto* v = new QVBoxLayout(w);
  v->setContentsMargins(14, 8, 14, 4);
  v->setSpacing(7);
  v->addWidget(boton(this, "morfologia", "Ver toda la morfología", [this] { vista_mapa(1); }, true));
  auto* h = new QHBoxLayout;
  h->addWidget(boton(this, "mas", "Otra cuenca", [this] { marca_salida(); }));
  h->addWidget(boton(this, "borrar", "Quitar todas", [this] {
    p_.recuerda();
    while (!p_.j["cuencas"].empty()) p_.quita_cuenca(p_.j["cuencas"][0]["id"]);
    quita_tema();
    refresca();
    refresca_mapa();
    refresca_cajon();
    vista_mapa(0);
    dice("Cuencas quitadas. Con Ctrl+Z vuelven.");
  }));
  v->addLayout(h);
  t->agrega(w);
}
static int indice(const json&, const char* t) {  // en qué orden salen en la hoja de morfología
  return std::string(t) == "hipsometrica" ? 0 : std::string(t) == "franjas" ? 1 : 4;
}
static const json* grafico(const json& r, const char* t) {
  for (auto& g : r["graficos"])
    if (g["tabla"] == t) return &g;
  return nullptr;
}
void Ventana::refresca_cajon() {
  vacia_caja(cajonL_);
  mapa_->pon_marca(NaN, NaN);
  auto& c = p_.j["cuenca"];
  const bool hay = c.is_object() && c.contains("morfologia");
  const bool ve = hay && QSettings().value("cajon", true).toBool();
  cajon_->setVisible(ve);
  if (!ve) return;
  const json& r = c["morfologia"];
  for (auto* t : {"perfil", "hipsometrica", "franjas"})
    if (auto* g = grafico(r, t)) {
      const int k = indice(r, t);
      auto [q0, w] = carta(*g, r["tablas"], 0, [this, k] {
        vista_mapa(1);
        morf_->figura(k);
      });
      w->setMinimumHeight(150);
      cajonL_->addWidget(q0, 1);
      if (std::string(t) == "perfil")
        connect(w, &Grafica::senala, this, [this](double km) {
          auto q = la_cuenca();
          if (std::isnan(km) || !q || q->cauce.empty()) return mapa_->pon_marca(NaN, NaN);
          size_t a = 0;
          while (a + 1 < q->perfil.size() && q->perfil[a][0] < km * 1000) a++;
          a = std::min(a, q->cauce.size() - 1);
          mapa_->pon_marca(q->m->x(q->cauce[a]), q->m->y(q->cauce[a]));
        });
    }
}
void Ventana::perfil_trazo(const QVector<QPointF>& l) {
  json f = json::array();
  double s = 0;
  for (int i = 1; i < l.size(); i++) {
    double d = std::hypot(l[i].x() - l[i - 1].x(), l[i].y() - l[i - 1].y());
    int n = std::max(1, (int)(d / malla_->celda));
    for (int k = i == 1 ? 0 : 1; k <= n; k++) {
      QPointF q = l[i - 1] + (l[i] - l[i - 1]) * (k / (double)n);
      int c = malla_->celda_en(q.x(), q.y());
      f.push_back({(s + d * k / n) / 1000, c < 0 || std::isnan(malla_->z[c]) ? json(nullptr) : json(malla_->z[c])});
    }
    s += d;
  }
  if (f.size() < 2) return;
  json t{{{"id", "p"}, {"nombre", "Perfil trazado"}, {"columnas", {{{"id", "s"}, {"nombre", "Distancia"}, {"unidad", "km"}}, {{"id", "z"}, {"nombre", "Altitud"}, {"unidad", "m"}}}}, {"filas", f}, {"rotulos", json::array()}}};
  json g{{"titulo", "Perfil trazado"}, {"tabla", "p"}, {"x", "s"}, {"escala_x", "lineal"}, {"series", {{{"columna", "z"}, {"tipo", "area"}}}}};
  vacia_caja(cajonL_);
  auto [q0, w] = carta(g, t, 0, {});
  w->setMinimumHeight(150);
  cajonL_->addWidget(q0, 1);
  auto* b = herramienta(cajon_, "cruz", "", "Cerrar el perfil", [this] {
    modo_mapa(Mapa::Mover);
    refresca_cajon();
  });
  cajonL_->addWidget(b, 0, Qt::AlignTop);
  cajon_->show();
  connect(w, &Grafica::senala, this, [this, l](double km) {
    if (std::isnan(km)) return mapa_->pon_marca(NaN, NaN);
    double r = km * 1000;
    for (int i = 1; i < l.size(); i++) {
      double d = std::hypot(l[i].x() - l[i - 1].x(), l[i].y() - l[i - 1].y());
      if (r <= d || i == l.size() - 1) {
        QPointF q = l[i - 1] + (l[i] - l[i - 1]) * std::min(1.0, r / std::max(d, 1e-9));
        return mapa_->pon_marca(q.x(), q.y());
      }
      r -= d;
    }
  });
}
void Ventana::refresca_morfologia() {
  auto& c = p_.j["cuenca"];
  if (c.is_null() || !c.contains("morfologia")) {
    morf_->vacio("cuenca", "Todavía no hay una cuenca", "Marque la salida en el mapa. La forma, el relieve, la red, el perfil y los tiempos salen solos.", relieve_ ? "Marcar la salida" : "Abrir terreno…",
                 [this] { relieve_ ? marca_salida() : abre_terreno_dialogo(); });
    return;
  }
  const json& r = c["morfologia"];
  auto* t = morf_;
  t->limpia();
  t->cabecera(qs(c["nombre_propio"]), "Salida en E " + numero_es(std::round(c["salida"]["x"].get<double>()), 9) + ", N " + numero_es(std::round(c["salida"]["y"].get<double>()), 9) +
                                          ". Ríos desde " + numero_es(c["umbral_km2"], 3) + " km².",
              qs(r["estado"]) == "no_adoptar" ? "no_adoptar" : "");
  json av = json::array();
  for (auto& a : r["avisos"])
    if (a["nivel"] != "nota") av.push_back(a);
  t->avisos(av);
  t->apunta("Morfología de la cuenca", r);
  if (r.contains("calculos"))
    for (auto& x : r["calculos"]) t->apunta(qs(x["nombre"]), x);
  t->cifras(cifras_de(r, {"area", "perimetro", "zmed", "pendiente", "cauce", "orden", "dd", "tc"}), 120);
  for (auto* id : {"hipsometrica", "franjas", "clases_pendiente", "orientacion", "perfil", "ordenes", "tiempo_area"})
    if (auto* q = grafico(r, id)) t->grafica(*q, r["tablas"]);
  t->seccion("Medidas");
  t->lista("Forma", cifras_de(r, {"ancho", "kc", "rc", "kf", "re", "rect_l", "rect_b"}));
  t->lista("Relieve", cifras_de(r, {"zmin", "zmediana", "zmax", "relieve", "integral", "rel", "melton", "masividad", "orografico", "rugosidad", "pendiente_global"}));
  t->lista("Cauce y red", cifras_de(r, {"simple", "compensada", "s1085", "taylor", "sinuosidad", "lc", "orden_horton", "fc", "ct", "rb", "es", "mantenimiento", "textura"}));
  for (auto& q : r["tablas"]) t->guarda_tabla(q);
  t->fin();
}

// ---------- 3D
QImage Ventana::textura(int lado) {
  auto c = la_cuenca();
  if (!c || !relieve_) return {};
  const Malla &m = *c->m, &g = *malla_;
  const double e = std::min(4.0, lado / (double)std::max(m.nx, m.ny));
  Encuadre v;
  v.t = QSize(std::max(2, (int)std::lround(m.nx * e)), std::max(2, (int)std::lround(m.ny * e)));
  v.k = v.t.width() / (double)m.nx;
  v.o = {(m.x0 - g.x0) / g.celda, (g.y0 - m.y0) / g.celda};
  Escena s = mapa_->escena();
  s.activa = c;
  s.atenua = false;
  s.rios = false;
  s.oscuro = false;
  s.frente = -1;
  const QString t = cTex_->currentData().toString();
  if (t != "tema") s.tema.reset();
  if (t != "base") s.zoom = -1, s.teselas.clear();
  QImage im = pinta_fondo(s, v);
  QPainter p(&im);
  p.setRenderHint(QPainter::Antialiasing);
  for (auto& r : c->red) {
    QPolygonF l;
    for (int i : r.celdas) l << QPointF((i % m.nx + .5) * v.k, (i / m.nx + .5) * v.k);
    p.setPen(QPen(QColor("#1f66b0"), std::max(1.0, .55 * r.orden * v.t.width() / 1400.0 * 1.6), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolyline(l);
  }
  for (auto& a : c->contorno) {
    QPolygonF l;
    for (auto& [x, y] : a) l << QPointF((x - m.x0) / m.celda * v.k, (m.y0 - y) / m.celda * v.k);
    p.setPen(QPen(QColor("#10211f"), 2));
    p.drawPolygon(l);
  }
  return im;
}
void Ventana::refresca_3d() {
  if (vista_ != 2) return;
  auto c = la_cuenca();
  v3_->pon(c, c ? textura(2048) : QImage());
}
void Ventana::guarda_3d(bool anim) {
  if (!la_cuenca()) return;
  QString n = qs(p_.j["cuenca"]["nombre_propio"]) + " en 3D";
  if (!anim) {
    QString f = guarda_como(this, "Guardar imagen", n + ".png", "PNG (*.png)");
    if (!f.isEmpty() && !v3_->imagen(QSize(2400, 1500)).save(f)) falla("No se pudo guardar", Error("archivo", "Revise el permiso de la carpeta."));
    return;
  }
  QString f = guarda_como(this, "Guardar animación", n + ".gif", "GIF animado (*.gif)");
  if (f.isEmpty()) return;
  QProgressDialog d("Dibujando la vuelta completa…", "Detener", 0, 100, this);
  d.setWindowModality(Qt::WindowModal);
  d.setMinimumDuration(0);
  const bool ok = v3_->graba_gif(f, QSize(860, 540), 90, [&](double a) {
    d.setValue((int)(100 * a));
    QApplication::processEvents();
    return !d.wasCanceled();
  });
  const bool paro = d.wasCanceled();
  d.setValue(100);
  if (ok)
    dice("Animación guardada");
  else if (!paro)
    falla("No se pudo guardar la animación", Error("archivo", "Revise el permiso de la carpeta."));
}

// ---------- Mapas temáticos
std::shared_ptr<Tematico> Ventana::tematico(const Producto& p, std::shared_ptr<const Malla> m) {
  static const std::map<std::string, Rampa> R{{"altitud", Rampa::Altitud}, {"pendiente", Rampa::Pendiente}, {"rosa", Rampa::Rosa}, {"azul", Rampa::Azul},
                                              {"calor", Rampa::Calor}, {"verde", Rampa::Verde}, {"divergente", Rampa::Divergente}, {"clases", Rampa::Clases}};
  auto t = std::make_shared<Tematico>();
  t->id = QString::fromStdString(p.id);
  t->nombre = QString::fromStdString(p.nombre);
  t->unidad = QString::fromStdString(p.unidad);
  t->m = m;
  t->v = p.v;
  t->v0 = p.v0;
  t->v1 = p.v1;
  t->logaritmica = p.logaritmica;
  t->rampa = R.at(p.rampa);
  for (auto& [n, c] : p.clases) t->clases.push_back({QString::fromStdString(n), QColor::fromRgb(c)});
  if (p.id == "isocronas" || p.id == "distancia") {  // unas diez franjas, con un paso redondo
    double q = p.v1 / 10, o = std::pow(10, std::floor(std::log10(q)));
    t->paso = q / o < 1.5 ? o : q / o < 3.5 ? 2 * o : q / o < 7.5 ? 5 * o : 10 * o;
  }
  for (size_t k = 0; k < p.columnas.size(); k++)
    if (p.columnas[k].id == "area" && p.tabla.size() == p.clases.size())
      for (auto& f : p.tabla) t->areas << f[k];
  if (p.id == "subcuencas" || p.id == "pfafstetter") {  // el número va en la celda de la clase más cercana a su centro
    const int n = (int)p.clases.size();
    std::vector<std::array<double, 4>> a(n, {0, 0, 0, 1e300});
    std::vector<int> mejor(n, -1);
    for (size_t i = 0; i < p.v.size(); i++)
      if (!std::isnan(p.v[i])) {
        auto& w = a[(int)p.v[i]];
        w[0] += i % m->nx, w[1] += i / m->nx, w[2]++;
      }
    for (size_t i = 0; i < p.v.size(); i++)
      if (!std::isnan(p.v[i])) {
        const int k = (int)p.v[i];
        auto& w = a[k];
        double d = std::hypot(i % m->nx - w[0] / w[2], i / m->nx - w[1] / w[2]);
        if (d < w[3]) w[3] = d, mejor[k] = (int)i;
      }
    for (int k = 0; k < n; k++)
      if (mejor[k] >= 0 && a[k][2] > p.v.size() * 5e-4) t->rotulos.push_back({QPointF(m->x(mejor[k]), m->y(mejor[k])), t->clases[k].first.section(' ', -1)});
  }
  return t;
}
struct ParTema {
  const char *id, *campo, *nombre, *si;
};
static const ParTema PAR[] = {{"bandas", "bandas", "Número de bandas", "10"},
                              {"subcuencas", "area_minima", "Área mínima del río, km²", ""},
                              {"pfafstetter", "nivel", "Nivel (1 a 3)", "1"},
                              {"isocronas", "tc", "Tiempo de concentración, h", ""},
                              {"ls", "largo_max", "Largo máximo de ladera, m", "300"},
                              {"rusle", "r", "R, MJ·mm/(ha·h·año)", ""},
                              {"rusle", "k", "K, t·h/(MJ·mm)", ""},
                              {"rusle", "c", "C", ""},
                              {"rusle", "p", "P", "1"},
                              {"lluvia_anual", "p", "Lluvia, mm/año", ""},
                              {"lluvia_anual", "zp", "Altitud de la estación, m", ""},
                              {"lluvia_anual", "gp", "Cambio cada 100 m, mm", "0"},
                              {"etr_anual", "p", "Lluvia, mm/año", ""},
                              {"etr_anual", "zp", "Altitud de la lluvia, m", ""},
                              {"etr_anual", "gp", "Cambio cada 100 m, mm", "0"},
                              {"etr_anual", "t", "Temperatura media, °C", ""},
                              {"etr_anual", "zt", "Altitud de la temperatura, m", ""},
                              {"etr_anual", "gt", "Cambio cada km, °C", "-6.5"},
                              {"etr_anual", "etr", "ETR de un ráster", ""},
                              {"escorrentia_anual", "p", "Lluvia, mm/año", ""},
                              {"escorrentia_anual", "zp", "Altitud de la lluvia, m", ""},
                              {"escorrentia_anual", "gp", "Cambio cada 100 m, mm", "0"},
                              {"escorrentia_anual", "t", "Temperatura media, °C", ""},
                              {"escorrentia_anual", "zt", "Altitud de la temperatura, m", ""},
                              {"escorrentia_anual", "gt", "Cambio cada km, °C", "-6.5"},
                              {"escorrentia_anual", "etr", "ETR de un ráster", ""},
                              {"embalse", "altura", "Altura de la presa, m", ""},
                              {"embalse", "paso", "Paso de la tabla, m", ""},
                              {"propio", "archivo", "Ráster", ""},
                              {"propio", "factor", "Multiplicar por", "1"}};
// Los que también se pueden dar con un ráster
static bool con_raster(const QString& id, const QString& campo) { return id == "rusle" || campo == "etr" || campo == "archivo" || ((campo == "p" || campo == "t") && id.endsWith("_anual")); }
// Lo que se puede sacar de las series del proyecto para los mapas del balance
double Ventana::de_las_series(const QString& campo) const {
  auto media = [&](const QString& t) {
    for (auto& s : p_.j["series"])
      if (s.contains("v") && qs(s.value("tipo", json(""))) == t) {
        double a = 0, n = 0;
        for (auto& x : s["v"])
          if (x.is_number()) a += x.get<double>(), n++;
        if (n > 300) return a / n;
      }
    return NaN;
  };
  if (campo == "p") return 365.25 * media("lluvia");
  if (campo == "t") {
    const double m = media("tmed");
    return std::isfinite(m) ? m : (media("tmax") + media("tmin")) / 2;
  }
  return NaN;
}
json Ventana::par_tema(const QString& id) const {
  json p = json::object();
  for (auto& q : PAR)
    if (id == q.id) {
      QString t = pT_.contains(q.campo) ? pT_[q.campo]->text().trimmed() : QString(q.si);
      if (t.isEmpty()) continue;
      bool ok;
      double v = lee_numero(t, &ok);
      if (ok)
        p[q.campo] = v;
      else if (QFileInfo::exists(t))
        p[std::string(q.campo) + "_archivo"] = ss(QDir::fromNativeSeparators(t));
      else
        throw Error("dato", std::string(q.nombre) + ": escriba un número o elija un ráster.");
    }
  if (id == "isocronas" && !p.contains("tc") && p_.j["comunes"].contains("tc")) p["tc"] = p_.j["comunes"]["tc"]["v"];
  return p;
}
void Ventana::quita_tema() {
  if (tema_ == "embalse") mapa_->encuadra("activa");  // se había acercado a la presa
  tema_.clear();
  anima_onda(false);
  mapa_->pon_tema(nullptr);
  pT_.clear();
  vacia_caja(resumenT_);
  lTemas_->show();
  lTemas_->clearSelection();
  lTemas_->setCurrentItem(nullptr);
  if (cTex_->currentData() == "tema") {
    cTex_->setCurrentIndex(0);
    refresca_3d();
  }
}
void Ventana::anima_onda(bool si) {
  if (!si) {
    onda_.stop();
    mapa_->pon_frente(-1);
    return;
  }
  frente_ = 0;
  onda_.start();
}
void Ventana::tema(const QString& id) {
  auto c = la_cuenca();
  if (!c) {
    if (relieve_) marca_salida();
    dice("Delimite primero una cuenca.");
    return;
  }
  json par;
  if (tema_ != id) pT_.clear();
  try {
    par = par_tema(id);
  } catch (const Error& e) {
    return falla("Mapa temático", e);
  }
  const bool nuevo = tema_ != id;
  if (nuevo && tema_ == "embalse") mapa_->encuadra("activa");
  tema_ = id;
  if (principal_->currentIndex() != PMapa || doc()) espacio(HCuenca);
  if (vista_ == 1) vista_mapa(0);
  izq_->setCurrentIndex(2);
  for (QTreeWidgetItemIterator i(lTemas_); *i; ++i)
    if ((*i)->data(0, Qt::UserRole).toString() == id) lTemas_->setCurrentItem(*i);
  // Datos que pide este mapa
  if (nuevo) {
    vacia_caja(resumenT_);
    lTemas_->hide();
    resumenT_->addWidget(herramienta(this, "atras", "Todos los mapas", "Volver a la lista de mapas", [this] { quita_tema(); }));
    for (auto& q : productos())
      if (q.id == ss(id)) {
        auto* l = new QLabel(QString::fromStdString(q.nombre));
        l->setObjectName("subtitulo");
        resumenT_->addWidget(l);
        resumenT_->addWidget(menor(QString::fromStdString(q.que)));
      }
    fijos_ = resumenT_->count();
    auto* g = new QFormLayout;
    g->setRowWrapPolicy(QFormLayout::WrapLongRows);
    int n = 0;
    for (auto& q : PAR)
      if (id == q.id) {
        auto* e = new QLineEdit(q.campo == std::string("tc") && par.contains("tc") ? numero_es(par["tc"], 4) : QString(q.si));
        if (!*q.si) e->setPlaceholderText("Lo elige el programa");
        if (e->text().isEmpty())
          if (const double v = de_las_series(q.campo); std::isfinite(v)) e->setText(numero_es(v, 4));
        if (con_raster(id, q.campo)) e->setPlaceholderText(q.campo == std::string("etr") ? "Si no, por Turc" : q.campo == std::string("archivo") ? "Elija el archivo" : "Número o ráster");
        if (id == "embalse" && q.campo == std::string("altura")) e->setPlaceholderText("Por ejemplo, 40");
        if (QString(q.campo).startsWith("z")) e->setPlaceholderText("La media de la cuenca");
        pT_[q.campo] = e;
        connect(e, &QLineEdit::returnPressed, this, [this, id] { tema(id); });
        auto* fila = new QHBoxLayout;
        fila->addWidget(e, 1);
        if (con_raster(id, q.campo)) {
          fila->addWidget(herramienta(this, "raster", "", "Elegir un ráster", [this, e] {
            QString f = abre_archivo(this, "Elegir un ráster", F_TERRENO);
            if (!f.isEmpty()) e->setText(QDir::toNativeSeparators(f));
          }));
        }
        g->addRow(q.nombre, fila);
        n++;
      }
    if (n) {
      auto* w = new QWidget;
      g->setContentsMargins(0, 4, 0, 0);
      w->setLayout(g);
      resumenT_->addWidget(w);
      resumenT_->addWidget(boton(this, "calc", "Calcular otra vez", [this, id] { tema(id); }));
      fijos_ += 2;
    } else
      delete g;
  }
  if (nuevo && (id.endsWith("_anual") || id == "propio")) try {  // ya con lo que salió de las series
      par = par_tema(id);
    } catch (const Error&) {
    }
  if ((id.endsWith("_anual") && ((!par.contains("p") && !par.contains("p_archivo")) || (id != "lluvia_anual" && !par.contains("t") && !par.contains("t_archivo") && !par.contains("etr_archivo")))) || (id == "propio" && !par.contains("archivo_archivo"))) {
    dice(id == "propio" ? "Elija el ráster y pulse Calcular otra vez." : "Escriba los datos que faltan, o elija un ráster, y pulse Calcular otra vez.", 0);
    return;
  }
  if (id == "rusle" && (!par.contains("r") && !par.contains("r_archivo"))) {
    dice("Escriba R, K, C y P, o elija un ráster para cada uno, y pulse Calcular otra vez.", 0);
    return;
  }
  if (id == "embalse" && !par.contains("altura")) {
    dice("La presa va en el punto de salida de la cuenca. Escriba su altura y pulse Calcular otra vez.", 15000);
    return;
  }
  auto p = std::make_shared<Producto>();
  const int turno = turno_;
  tareas_->lanza(
      "Mapa temático", [p, c, id = ss(id), par](Contexto& q) { *p = producto(*c, id, par, q); },
      [this, p, c, id, turno] {
        if (turno != turno_ || tema_ != id || la_cuenca() != c) return;
        mapa_->pon_tema(tematico(*p, c->m));
        // Debajo de la lista: tabla, opacidad y órdenes
        while (resumenT_->count() > fijos_) {
          auto* i = resumenT_->takeAt(resumenT_->count() - 1);
          if (i->widget()) i->widget()->deleteLater();
          if (i->layout()) vacia_caja(i->layout());
          delete i;
        }
        if (!p->resumen.empty()) {
          auto* a = new QGridLayout;
          a->setHorizontalSpacing(8);
          int n = 0;
          for (auto& q : p->resumen) {
            a->addWidget(menor(QString::fromStdString(q.nombre)), n, 0);
            auto* l = new QLabel("<b>" + numero_es(q.v, 4) + "</b> " + QString::fromStdString(q.unidad));
            l->setTextInteractionFlags(Qt::TextSelectableByMouse);
            a->addWidget(l, n++, 1, Qt::AlignRight);
          }
          auto* w = new QWidget;
          a->setContentsMargins(0, 4, 0, 4);
          w->setLayout(a);
          resumenT_->addWidget(w);
        }
        if (!p->tabla.empty()) {
          json t{{"id", "t"}, {"nombre", p->nombre}, {"columnas", json::array()}, {"filas", json::array()}, {"rotulos", json::array()}};
          const bool cl = !p->clases.empty();
          for (size_t i = cl; i < p->columnas.size(); i++) t["columnas"].push_back({{"id", p->columnas[i].id}, {"nombre", p->columnas[i].nombre}, {"unidad", p->columnas[i].unidad}});
          for (auto& f : p->tabla) {
            json q = json::array();
            for (size_t i = cl; i < f.size(); i++) q.push_back(std::isnan(f[i]) ? json(nullptr) : json(f[i]));
            t["filas"].push_back(q);
            if (cl) t["rotulos"].push_back(p->clases[(size_t)f[0]].first);
          }
          resumenT_->addWidget(tabla_resultado(t, 8));
        }
        if (id == "embalse") {
          json n = json::array();
          for (auto& f : p->tabla) n.push_back({f[0], f[2]});
          comun("niveles_embalse", n, "calculado", "Del terreno, con una presa de " + cifra(p->tabla.back()[1], 4) + " m", false);
          resumenT_->addWidget(boton(this, "embalse", "Curva y vertedero", [this] { metodo("hid.curva_embalse"); }));
          mapa_->encuadra("tema");
          dice("Espejo de agua: " + numero_es(p->tabla.back()[2], 4) + " ha. Volumen: " + numero_es(p->tabla.back()[3], 4) + " hm³.", 12000);
          resumenT_->addWidget(menor("La presa sigue el borde de la cuenca en la salida. El volumen sale del terreno tal como está, sin excavar."));
        }
        auto* h = new QHBoxLayout;
        h->addWidget(menor("Opacidad"));
        auto* s = new QSlider(Qt::Horizontal);
        s->setRange(20, 100);
        s->setValue(85);
        s->setAccessibleName("Opacidad del mapa temático");
        connect(s, &QSlider::valueChanged, this, [this](int v) { mapa_->pon_opaco(v / 100.0); });
        h->addWidget(s, 1);
        resumenT_->addLayout(h);
        auto* h2 = new QHBoxLayout;
        if (id == "isocronas" || id == "distancia") {
          auto* b = herramienta(this, "calc", "Animar", "Ver cómo llega el agua a la salida", {});
          b->setCheckable(true);
          connect(b, &QToolButton::toggled, this, &Ventana::anima_onda);
          h2->addWidget(b);
        }
        h2->addWidget(herramienta(this, "guardar", "GeoTIFF", "Exportar este mapa a GeoTIFF", [this] { exporta_tema(); }));
        h2->addStretch();
        resumenT_->addLayout(h2);
        if (cTex_->currentData() != "base") cTex_->setCurrentIndex(1);
        refresca_3d();
      },
      [this](const Error& e) { falla("No se pudo hacer el mapa", e); });
}
void Ventana::exporta_tema() {
  auto t = mapa_->tema();
  if (!t) {
    dice("Elija primero un mapa temático: está en la cinta, hoja Cuenca.");
    return;
  }
  QString f = guarda_como(this, "Exportar mapa", t->nombre + ".tif", "GeoTIFF (*.tif)");
  if (f.isEmpty()) return;
  try {
    exporta_malla(*t->m, t->v, ss(f));
    dice("Mapa exportado");
  } catch (const Error& e) {
    falla("No se pudo exportar", e);
  }
}
void Ventana::exporta_cuenca_d() {
  auto c = la_cuenca();
  if (!c) {
    dice("Delimite primero una cuenca.");
    return;
  }
  QString f = guarda_como(this, "Exportar cuenca", qs(p_.j["cuenca"]["nombre_propio"]) + ".gpkg",
                          "GeoPackage (*.gpkg);;Shapefile (*.shp);;GeoJSON (*.geojson);;Google Earth (*.kml *.kmz);;Terreno recortado (*.tif)");
  if (f.isEmpty()) return;
  try {
    if (f.endsWith(".tif", Qt::CaseInsensitive)) {
      auto z = c->m->z;
      for (size_t i = 0; i < z.size(); i++)
        if (!c->dentro[i]) z[i] = NAN;
      exporta_malla(*c->m, z, ss(f));
    } else
      exporta_cuenca(*c, p_.j["cuenca"], ss(f));
    anota("Cuenca exportada: " + f);
    dice("Cuenca exportada");
  } catch (const Error& e) {
    falla("No se pudo exportar", e);
  }
}

// ---------- Láminas
bool Ventana::laminas_en(const QString& r, const QStringList& ids) {
  if (!la_cuenca()) return false;
  espacio(HLaminas);
  return laminas_->guarda(r, ids);
}

// ---------- Capas propias
void Ventana::agrega_capa_dialogo() {
  if (!malla_) {
    dice("Abra primero un terreno.");
    return;
  }
  QString f = abre_archivo(this, "Agregar capa", "Capas (*.shp *.gpkg *.geojson *.json *.kml *.kmz);;Todos los archivos (*)");
  if (!f.isEmpty()) agrega_capa(f);
}
void Ventana::agrega_capa(const QString& r) {
  if (!malla_) {
    dice("Abra primero un terreno y después agregue la capa.");
    return;
  }
  for (auto& c : *capasP_)
    if (c.id == r) return;
  auto l = std::make_shared<CapaLeida>();
  auto m = malla_;
  tareas_->lanza(
      "Abrir la capa", [l, m, r](Contexto&) { *l = lee_capa(*m, ss(QDir::fromNativeSeparators(r))); },
      [this, l, r] {
        CapaPropia c;
        c.id = r;
        c.nombre = QFileInfo(r).completeBaseName();
        static const char* C[] = {"#c23b6b", "#8a4fbf", "#c4541a", "#0b8f7a", "#1c62a8", "#a87a00"};
        c.color = QColor(C[capasP_->size() % 6]);
        auto pasa = [](const CapaLeida::Linea& v) {
          QPolygonF p;
          for (auto& [x, y] : v) p << QPointF(x, y);
          return p;
        };
        for (auto& v : l->lineas) c.lineas.push_back(pasa(v));
        for (auto& v : l->poligonos) c.poligonos.push_back(pasa(v));
        c.puntos = pasa(l->puntos);
        for (auto& s : l->rotulos) c.rotulos << QString::fromStdString(s);
        capasP_->push_back(c);
        bool esta = false;
        for (auto& q : p_.j["capas"]) esta |= qs(q["ruta"]) == r;
        if (!esta) {
          p_.j["capas"].push_back({{"ruta", ss(r)}});
          p_.cambiado = true;
        }
        refresca_capas();
        // Cuántos de sus puntos caen en la cuenca: sirve para huaicos, tomas o estaciones
        if (auto q = la_cuenca(); q && !c.puntos.isEmpty()) {
          int n = 0;
          for (auto& x : c.puntos)
            if (const int k = q->m->celda_en(x.x(), x.y()); k >= 0 && q->dentro[k]) n++;
          dice(QString("%1: %2 de sus %3 puntos están dentro de la cuenca.").arg(c.nombre).arg(n).arg(c.puntos.size()), 12000);
          anota(QString("Capa %1: %2 puntos dentro de la cuenca, de %3").arg(c.nombre).arg(n).arg(c.puntos.size()));
        }
      },
      [this](const Error& e) { falla("No se pudo agregar la capa", e); });
}
void Ventana::refresca_capas() {
  llenando_ = true;
  lCapas_->clear();
  for (auto& c : *capasP_) {
    auto* i = new QTreeWidgetItem(lCapas_, {c.nombre});
    i->setCheckState(0, c.visible ? Qt::Checked : Qt::Unchecked);
    i->setIcon(0, icono("capa", c.color));
    i->setIcon(1, icono("cruz", colores().tinta2));
    i->setToolTip(0, QDir::toNativeSeparators(c.id));
    i->setToolTip(1, "Quitar la capa");
    i->setSizeHint(0, QSize(0, 30));
  }
  lCapas_->setFixedHeight(std::min(6, (int)capasP_->size()) * 30 + (capasP_->isEmpty() ? 0 : 4));
  lCapas_->setVisible(!capasP_->isEmpty());
  llenando_ = false;
  QVector<CapaPropia> v = *capasL_ + *capasP_;
  v << capa_estaciones() << capa_puntos();
  mapa_->pon_capas(v);
}

// ---------- Estaciones y rásteres
// Con una sola banda da la media de la cuenca; con una por fecha (NetCDF como PISCO), una serie nueva
void Ventana::promedio_raster() {
  auto c = la_cuenca();
  if (!c) {
    dice("Delimite primero una cuenca.");
    return;
  }
  const QString f = abre_archivo(this, "Ráster o NetCDF para promediar en la cuenca", "Ráster y NetCDF (*.nc *.nc4 *.tif *.tiff *.asc *.img *.vrt *.grd);;Todos los archivos (*)");
  if (f.isEmpty()) return;
  const std::string r = ss(QDir::fromNativeSeparators(f));
  const QString nombre = QFileInfo(f).completeBaseName();
  std::string var;
  const auto V = variables_raster(r);
  QStringList n;
  for (auto& x : V)
    if (x.find("bnds") == std::string::npos) n << QString::fromStdString(x);
  if (n.size() > 1) {
    bool ok;
    const QString e = QInputDialog::getItem(this, "Variables del archivo", "¿Cuál quiere?", n, 0, false, &ok);
    if (!ok) return;
    var = ss(e);
  }
  auto s = std::make_shared<SerieRaster>();
  tareas_->lanza(
      "Leer el ráster", [s, c, r, var](Contexto& x) { *s = serie_raster(*c, r, var, x); },
      [this, s, f, nombre] {
        const size_t n = s->v.size();
        if (n == 1) {
          const double m = s->v[0];
          if (std::isnan(m)) return falla("Promedio del ráster", Error("dato", "El ráster no tiene datos dentro de la cuenca."));
          QMessageBox q(QMessageBox::Information, "Promedio en la cuenca", "<b>" + numero_es(m, 5) + " " + QString::fromStdString(s->unidad) + "</b>", QMessageBox::Close, this);
          q.setInformativeText(nombre + ". Cubre el " + numero_es(100 * s->cubre, 3) + " % de la cuenca.");
          QPushButton* nc = m > 20 && m <= 100 ? q.addButton("Usar como número de curva", QMessageBox::AcceptRole) : nullptr;
          q.exec();
          if (nc && q.clickedButton() == nc) {
            p_.recuerda();
            comun("nc", m, "calculado", ss("Promedio de " + nombre));
          }
          return;
        }
        // ¿Diaria o mensual?
        if (!s->fechas[0]) return falla("Serie del ráster", Error("dato", "El archivo tiene " + std::to_string(n) + " bandas, pero no dice la fecha de cada una."));
        auto dia = [](int q) { return dia_corrido(q / 10000, q / 100 % 100, q % 100); };
        const double paso = (dia(s->fechas.back()) - dia(s->fechas[0])) / (double)(n - 1);
        if (paso > 1.5) {
          json t{{"id", "m"}, {"nombre", ss(nombre)}, {"columnas", {{{"id", "f"}, {"nombre", "Fecha"}, {"unidad", ""}}, {{"id", "v"}, {"nombre", s->variable.empty() ? "Valor" : s->variable}, {"unidad", s->unidad}}}}, {"filas", json::array()}, {"rotulos", json::array()}};
          for (size_t i = 0; i < n; i++) t["filas"].push_back({s->fechas[i], std::isnan(s->v[i]) ? json(nullptr) : json(s->v[i])});
          QDialog q(this);
          q.setWindowTitle("Media de la cuenca en cada fecha");
          q.resize(900, 620);
          auto* v = new QVBoxLayout(&q);
          v->addWidget(menor("El archivo no es diario: va cada " + numero_es(paso, 3) + " días. Puede copiar la tabla o usarla en los métodos mensuales."));
          auto [w, g] = carta({{"titulo", ss(nombre)}, {"tabla", "m"}, {"x", "f"}, {"escala_x", "fecha"}, {"series", {{{"columna", "v"}, {"tipo", "linea"}}}}}, json::array({t}), 0, {});
          v->addWidget(w, 1);
          v->addWidget(tabla_resultado(t, 7));
          q.exec();
          return;
        }
        // Diaria: se completa el calendario y entra como serie del proyecto
        const long z0 = dia(s->fechas[0]);
        Vec v(dia(s->fechas.back()) - z0 + 1, NaN);
        for (size_t i = 0; i < n; i++) v[dia(s->fechas[i]) - z0] = s->v[i];
        const QString u = QString::fromStdString(s->unidad).toLower(), va = sin_tildes(QString::fromStdString(s->variable) + " " + nombre);
        const bool k = u == "k" || u.startsWith("kelvin");
        if (k)
          for (double& x : v) x -= 273.15;
        const QString ti = u.contains("mm") || va.contains("pr") || va.contains("lluvia") || va.contains("pisco") ? (va.contains("pet") || va.contains("etp") || va.contains("eto") ? "etp" : "lluvia") : k || u.contains("c") || va.startsWith("t") ? (va.contains("max") || va.contains("tx") ? "tmax" : va.contains("min") || va.contains("tn") ? "tmin" : "tmed") : "otra";
        p_.recuerda();
        p_.agrega_serie(ss(nombre + ", media de la cuenca"), ti == "lluvia" || ti == "etp" ? "mm" : ti.startsWith("t") ? "°C" : s->unidad, s->fechas[0], v);
        p_.j["series"].back()["tipo"] = ss(ti);
        refresca();
        llena_formularios();
        espacio(HSeries);
        ver_serie(p_.j["series"].size() - 1);
        dice("Serie creada con la media de la cuenca en " + numero_es((double)n, 6) + " fechas.");
      },
      [this](const Error& e) { falla("No se pudo leer el ráster", e); });
}
}  // namespace ys
