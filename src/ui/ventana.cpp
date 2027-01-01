#include "ventana.h"
#include <QApplication>
#include <QBoxLayout>
#include <QButtonGroup>
#include <QClipboard>
#include <QCloseEvent>
#include <QComboBox>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDockWidget>
#include <QFileInfo>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSet>
#include <QHash>
#include <QSettings>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableWidget>
#include <QTime>
#include <QSplitter>
#include <QTabBar>
#include <QTextBrowser>
#include <QTextDocument>
#include <QToolButton>
#include <QTreeWidget>
#include <QUrl>
#include "../data/csv.h"
#include "../data/fechas.h"
#include "../projects/series.h"
#include "../reports/informe.h"
#include "../visualization/grafica.h"
#include "../visualization/mapa.h"
#include "../visualization/tema.h"
#include "../visualization/vista3d.h"
#include "ajustes.h"
#include "cinta.h"
#include "formulario.h"
#include "hojas.h"
#include "laminas.h"
#include "tablero.h"
#include "tareas.h"
#include "vista_resultado.h"
namespace ys {
QString carpeta_datos() {
  for (QString d :
       {QCoreApplication::applicationDirPath() + "/datos", QCoreApplication::applicationDirPath() + "/../datos",
        QCoreApplication::applicationDirPath() + "/../../datos", QString(YS_FUENTE) + "/datos"})
    if (QDir(d).exists()) return QDir(d).canonicalPath();
  return {};
}
static QString carpeta_manuales() {
  for (QString d : {QCoreApplication::applicationDirPath() + "/manuales/manual",
                    QCoreApplication::applicationDirPath() + "/../manuales/manual", QString(YS_FUENTE) + "/docs/manual"})
    if (QDir(d).exists()) return QDir(d).canonicalPath();
  return {};
}
// Icono de cada grupo de métodos
static QString icono_grupo(const QString& g) {
  static const QHash<QString, QString> I{{"Series diarias", "serie"}, {"Lluvia", "lluvia"}, {"Intensidad", "idf"}, {"Series", "comparar"}, {"Frecuencia", "frecuencia"},
                                         {"Evapotranspiración", "etp"}, {"Balance", "balance"}, {"Sequías", "sequia"}, {"Nieve", "nieve"}, {"Tiempo de concentración", "tiempo"},
                                         {"Pérdidas", "suelo"}, {"Caudal máximo", "crecida"}, {"Hidrogramas", "tormenta"}, {"Tránsito", "transito"}, {"Embalses", "embalse"},
                                         {"Régimen", "ecologico"}, {"Hidráulica", "caudal"}, {"Erosión", "sedimento"}, {"Flujo", "pozo"}, {"Pozos", "pozo"}, {"Recarga", "pozo"},
                                         {"Acuífero y río", "pozo"}, {"Lluvia-caudal", "modelo"}, {"Modelos", "modelo"}, {"Calibración", "calibrar"}, {"Incertidumbre", "incertidumbre"},
                                         {"Morfometría", "morfologia"}, {"Aforos", "caudal"}, {"Cauces", "transito"}, {"Riego", "demanda"}, {"Propio", "param"}};
  return I.value(g, "metodos");
}

Ventana::Ventana() {
  setObjectName("ventana");
  setWindowIcon(QIcon(":/icono-pequeno.svg"));
  setAcceptDrops(true);
  p_ = Proyecto::nuevo("Proyecto sin nombre");
  capasP_ = new QVector<CapaPropia>;
  capasL_ = new QVector<CapaPropia>;
  QSettings s;
  recientes_ = s.value("recientes").toStringList();
  tareas_ = new Tareas;
  arma_centro();
  arma_mapa();
  arma_datos();
  arma_lados();
  arma_barra();
  arma_cinta();
  connect(tareas_, &Tareas::termino, this, [this](const QString& n, double t, const QString& e) {
    anota(n + ": " + insignia_estado(e).texto.toLower() + ", " + (t < .1 ? "menos de 0.1 s" : numero_es(t, 3) + " s"));
  });
  connect(tareas_, &Tareas::cambio, this, [this](int n) {
    for (auto* b : oParar_) b->setEnabled(n);
  });
  for (auto* b : oParar_) b->setEnabled(false);
  const QSize lib = screen() ? screen()->availableGeometry().size() : QSize(1480, 900);
  resize(QSize(1480, 900).boundedTo(lib));
  setMinimumSize(1040, 640);
  if (s.contains("geometria")) restoreGeometry(s.value("geometria").toByteArray());
  partes_->setSizes({264, 880, 346});
  if (s.contains("partes")) partes_->restoreState(s.value("partes").toByteArray());
  cinta_->retema();
  refresca();
  espacio(HInicio);
  anota("YakuSheds " + QString(VERSION) + ", " + QString::number(Registro::uno().todos().size()) + " métodos, GDAL " +
        QString::fromStdString(version_gdal()));
}
Ventana::~Ventana() {
  cerrando_ = true;
  delete capasP_;
  delete capasL_;
}
int Ventana::activas() const { return tareas_->activas(); }
void Ventana::dice(const QString& t, int ms) { statusBar()->showMessage(t, ms); }

// ---------- Armazón
void Ventana::arma_centro() {
  centro_ = new QTabWidget;
  centro_->setObjectName("paginas");
  centro_->setDocumentMode(true);
  centro_->setTabsClosable(true);
  centro_->setTabBarAutoHide(true);  // las pestañas solo salen cuando hay métodos abiertos
  principal_ = new QStackedWidget;
  centro_->addTab(principal_, "Inicio");
  for (auto l : {QTabBar::LeftSide, QTabBar::RightSide})
    if (auto* b = centro_->tabBar()->tabButton(0, l)) {
      b->hide();
      centro_->tabBar()->setTabButton(0, l, nullptr);
    }
  connect(centro_, &QTabWidget::tabCloseRequested, this, &Ventana::cierra_doc);
  connect(centro_, &QTabWidget::currentChanged, this, [this] { contexto(); });
  // 0: inicio
  inicio_ = new Tablero;
  principal_->addWidget(inicio_);
  // 1: catálogo de métodos
  auto* ct = new QWidget;
  ct->setObjectName("hoja");
  ct->setAttribute(Qt::WA_StyledBackground);
  auto* v = new QVBoxLayout(ct);
  v->setContentsMargins(18, 14, 18, 8);
  filtro_ = new QLineEdit;
  filtro_->setPlaceholderText("Buscar entre todos los métodos");
  filtro_->setClearButtonEnabled(true);
  filtro_->setAccessibleName("Buscar métodos");
  filtro_->setMaximumWidth(460);
  v->addWidget(filtro_);
  catalogo_ = new QTreeWidget;
  catalogo_->setHeaderHidden(true);
  catalogo_->setColumnCount(2);
  catalogo_->setRootIsDecorated(false);
  catalogo_->setIndentation(26);
  catalogo_->setAccessibleName("Catálogo de métodos");
  catalogo_->header()->resizeSection(0, 400);
  catalogo_->setObjectName("catalogo");
  v->addWidget(catalogo_, 1);
  principal_->addWidget(ct);
  connect(filtro_, &QLineEdit::textChanged, this, [this] { llena_catalogo(); });
  connect(catalogo_, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* i) {
    QString id = i->data(0, Qt::UserRole).toString();
    if (!id.isEmpty()) metodo(id);
  });
  connect(catalogo_, &QTreeWidget::itemActivated, catalogo_, &QTreeWidget::itemClicked);
  // 2: el mapa lo llena arma_mapa
  principal_->addWidget(pilaMapa_ = new QStackedWidget);
  // 3: resultados guardados
  auto* rt = new QWidget;
  rt->setObjectName("hoja");
  rt->setAttribute(Qt::WA_StyledBackground);
  auto* w = new QVBoxLayout(rt);
  w->setContentsMargins(18, 14, 18, 8);
  auto* h = new QHBoxLayout;
  auto* tt = new QLabel("Resultados del proyecto");
  tt->setObjectName("titulo");
  h->addWidget(tt);
  h->addStretch();
  h->addWidget(boton(this, "comparar", "Comparar", [this] { compara(); }));
  h->addWidget(boton(this, "tabla", "Exportar CSV…", [this] {
    for (auto& i : elegidos())
      if (auto* r = p_.resultado(ss(i))) {
        exporta_csv((*r)["resultado"]);
        break;
      }
  }));
  h->addWidget(boton(this, "borrar", "Borrar", [this] {
    auto e = elegidos();
    if (e.isEmpty()) return;
    p_.recuerda();
    for (auto& i : e) {
      p_.quita(ss(i));
      for (auto& d : docs_)
        if (d->guardado == i) d->guardado.clear();
    }
    refresca();
    dice((e.size() == 1 ? "Resultado borrado" : QString("%1 resultados borrados").arg(e.size())) + ". Con Ctrl+Z vuelve.");
  }));
  w->addLayout(h);
  resultados_ = new QTableWidget(0, 6);
  resultados_->setHorizontalHeaderLabels({"N.º", "Método", "Resultado principal", "Estado", "Fecha", "Nota"});
  resultados_->verticalHeader()->hide();
  resultados_->verticalHeader()->setDefaultSectionSize(30);
  resultados_->setSelectionBehavior(QAbstractItemView::SelectRows);
  resultados_->setShowGrid(false);
  resultados_->setAccessibleName("Resultados guardados");
  resultados_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
  resultados_->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
  connect(resultados_, &QTableWidget::cellDoubleClicked, this, [this](int f, int c) {
    if (c != 5) abre_resultado(resultados_->item(f, 0)->text());
  });
  connect(resultados_, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* i) {
    if (i->column() != 5) return;
    for (auto& r : p_.j["resultados"])
      if (qs(r["id"]) == resultados_->item(i->row(), 0)->text() && qs(r["nota"]) != i->text()) {
        r["nota"] = ss(i->text());
        p_.cambiado = true;
      }
  });
  w->addWidget(resultados_, 1);
  principal_->addWidget(rt);
}
void Ventana::arma_lados() {
  // --- Centro, entre las láminas y el informe
  laminas_ = new Laminas(*mapa_);
  principal_->addWidget(laminas_);
  connect(laminas_, &Laminas::cambio, this, [this](const json& m) {
    if (p_.j.value("membrete", json::object()) == m) return;
    p_.j["membrete"] = m;
    p_.cambiado = true;
    refresca_guia();
  });
  auto* vi = new QWidget;
  vi->setObjectName("mesa");
  vi->setAttribute(Qt::WA_StyledBackground);
  auto* vl = new QHBoxLayout(vi);
  vl->setContentsMargins(0, 0, 0, 0);
  vistaInf_ = new QTextBrowser;
  vistaInf_->setObjectName("papel");
  vistaInf_->setAccessibleName("Vista del informe");
  vistaInf_->setMaximumWidth(820);
  vistaInf_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  vl->addWidget(vistaInf_);
  principal_->addWidget(vi);
  panelInf_ = new QWidget;
  auto* q = new QVBoxLayout(panelInf_);
  q->setContentsMargins(14, 10, 14, 12);
  q->setSpacing(8);
  q->addWidget(menor("Lo que ve es el informe tal como se guarda: la cuenca, los estudios y cada resultado con sus datos, ecuaciones y fuentes."));
  q->addWidget(boton(this, "informe", "Guardar…", [this] { informe_dialogo(); }, true));
  q->addWidget(boton(this, "tabla", "Resultados que incluye", [this] { pagina(Guardados); }));
  q->addWidget(boton(this, "membrete", "Empresa y responsable", [this] { espacio(HLaminas); }));
  q->addStretch(1);

  // --- Izquierda: explorador, guía y capas
  izq_ = new QTabWidget;
  izq_->setObjectName("izquierda");
  izq_->setDocumentMode(true);
  izq_->setMinimumWidth(262);
  izq_->setUsesScrollButtons(false);
  arbol_ = new QTreeWidget;
  arbol_->setObjectName("arbol");
  arbol_->setHeaderHidden(true);
  arbol_->setAccessibleName("Contenido del proyecto");
  arbol_->setIndentation(15);
  arbol_->setIconSize({18, 18});
  connect(arbol_, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* i) {
    const QString t = i->data(0, Qt::UserRole).toString(), id = i->data(0, Qt::UserRole + 1).toString();
    if (t == "resultado")
      abre_resultado(id);
    else if (t == "cuenca") {
      espacio(HCuenca);
      activa(id);
    } else if (t == "mapa")
      espacio(HCuenca);
    else if (t == "estaciones")
      interpola();
    else if (t == "resultados")
      pagina(Guardados);
    else if (t == "hoja")
      espacio(id.toInt());
    else if (t == "serie") {
      espacio(HSeries);
      ver_serie(id.toInt());
    }
  });
  connect(arbol_, &QTreeWidget::itemActivated, arbol_, &QTreeWidget::itemClicked);
  guia_ = new Guia;
  izq_->addTab(arbol_, icono_de("explorador"), "Explorador");
  izq_->addTab(guia_, icono_de("guia"), "Guía");
  izq_->addTab(panelCapas_, icono_de("capas"), "Capas");

  // --- Derecha: los datos de la página y, en las lengüetas, lo que se consulta de ella
  derecha_ = new QStackedWidget;
  panelNada_ = new QWidget;
  auto* pn = new QVBoxLayout(panelNada_);
  pn->setContentsMargins(14, 12, 14, 12);
  pn->addWidget(menor("Elija un método de la lista. Aquí aparecerán los datos que pide."));
  pn->addStretch(1);
  for (auto* w : {panelNada_, panelMapa_, panelSeries_, panelCre_, panelCau_, laminas_->panel(), panelInf_}) derecha_->addWidget(w);
  lado_ = new QStackedWidget;
  lado_->addWidget(derecha_);
  lado_->addWidget(valores_ = new PanelValores);
  lado_->addWidget(pasos_ = new PanelPasos);
  lado_->addWidget(fuentes_ = new PanelFuentes);
  avisos_ = new QListWidget;
  avisos_->setWordWrap(true);
  avisos_->setAccessibleName("Avisos");
  lado_->addWidget(avisos_);
  connect(pasos_, &PanelPasos::abre, this, &Ventana::ver_paso);
  connect(avisos_, &QListWidget::itemActivated, this, [this](QListWidgetItem* i) {
    QString id = i->data(Qt::UserRole).toString();
    if (!id.isEmpty()) abre_resultado(id);
  });
  panelDer_ = new QWidget;
  panelDer_->setObjectName("lado");
  panelDer_->setAttribute(Qt::WA_StyledBackground);
  panelDer_->setMinimumWidth(324);
  auto* dv = new QVBoxLayout(panelDer_);
  dv->setContentsMargins(0, 0, 0, 0);
  dv->setSpacing(0);
  auto* cab = new QWidget;
  cab->setObjectName("cabL");
  cab->setAttribute(Qt::WA_StyledBackground);
  auto* ch = new QHBoxLayout(cab);
  ch->setContentsMargins(12, 5, 5, 5);
  iLado_ = new QLabel;
  tLado_ = new QLabel;
  tLado_->setObjectName("seccion");
  ch->addWidget(iLado_);
  ch->addWidget(tLado_, 1);
  ch->addWidget(herramienta(cab, "cruz", "", "Cerrar este panel", [this] { vista_lados(-1, 0); }));
  dv->addWidget(cab);
  dv->addWidget(lado_, 1);
  partes_ = new QSplitter;
  partes_->setObjectName("partes");
  partes_->setHandleWidth(5);
  partes_->setChildrenCollapsible(false);
  partes_->addWidget(izq_);
  partes_->addWidget(centro_);
  partes_->addWidget(panelDer_);
  partes_->setStretchFactor(1, 1);
  tiraDer_ = new QWidget;
  tiraDer_->setObjectName("tira");
  tiraDer_->setAttribute(Qt::WA_StyledBackground);
  auto* tv = new QVBoxLayout(tiraDer_);
  tv->setContentsMargins(0, 4, 0, 4);
  tv->setSpacing(2);
  const char* C[5][2] = {{"datos", "Datos"}, {"tabla", "Resultados"}, {"paso", "Paso a paso"}, {"fuentes", "Fuentes"}, {"avisos", "Avisos"}};
  for (int i = 0; i < 5; i++) {
    auto* k = new Canto(C[i][0], C[i][1]);
    connect(k, &QToolButton::clicked, this, [this, i] {
      if (panelDer_->isVisible() && lado_->currentIndex() == i)
        vista_lados(-1, 0);
      else
        lado(i);
    });
    cantos_ << k;
    tv->addWidget(k, 0, Qt::AlignHCenter);
  }
  tv->addStretch(1);
  auto* todo = new QWidget;
  todo->setObjectName("todo");
  auto* th = new QHBoxLayout(todo);
  th->setContentsMargins(5, 5, 0, 5);
  th->setSpacing(4);
  th->addWidget(partes_, 1);
  th->addWidget(tiraDer_);
  setCentralWidget(todo);

  // --- Abajo: registro y consola, escondidos hasta que se pidan
  abajo_ = new QTabWidget;
  abajo_->setDocumentMode(true);
  registro_ = new QPlainTextEdit;
  registro_->setReadOnly(true);
  registro_->setFrameShape(QFrame::NoFrame);
  registro_->setMaximumBlockCount(2000);
  abajo_->addTab(registro_, "Registro");
  auto* co = new QWidget;
  auto* cq = new QVBoxLayout(co);
  cq->setContentsMargins(8, 6, 8, 6);
  salida_ = new QPlainTextEdit;
  salida_->setReadOnly(true);
  salida_->setMaximumBlockCount(4000);
  QFont mono("Consolas");
  mono.setStyleHint(QFont::Monospace);
  salida_->setFont(mono);
  cq->addWidget(salida_, 1);
  consola_ = new QLineEdit;
  consola_->setFont(mono);
  consola_->setPlaceholderText("Escriba ayuda y pulse Intro");
  consola_->setAccessibleName("Consola");
  cq->addWidget(consola_);
  connect(consola_, &QLineEdit::returnPressed, this, [this] {
    QString t = consola_->text().trimmed();
    consola_->clear();
    if (!t.isEmpty()) orden(t);
  });
  abajo_->addTab(co, "Consola");
  abajo_->setCornerWidget(herramienta(abajo_, "borrar", "Limpiar", "Vaciar el registro y la consola", [this] {
    registro_->clear();
    salida_->clear();
  }));
  dAbajo_ = new QDockWidget("Actividad", this);
  dAbajo_->setObjectName("dAbajo");
  dAbajo_->setWidget(abajo_);
  addDockWidget(Qt::BottomDockWidgetArea, dAbajo_);
  dAbajo_->hide();
  connect(dAbajo_, &QDockWidget::visibilityChanged, this, [this](bool s) { bAba_->setChecked(s); });

  // --- Barra de estado
  auto* sb = statusBar();
  sb->setSizeGripEnabled(false);
  lPos_ = new QLabel;
  lEsc_ = new QLabel;
  lCrs_ = new QToolButton;
  lCrs_->setObjectName("crs");
  lCrs_->setToolTip("Cambiar el sistema de coordenadas de trabajo");
  connect(lCrs_, &QToolButton::clicked, this, &Ventana::sistema_dialogo);
  lEstado_ = new QLabel;
  for (auto* l : {lPos_, lEsc_, lEstado_}) l->setContentsMargins(8, 0, 8, 0);
  sb->addPermanentWidget(tareas_);
  for (QWidget* l : {(QWidget*)lPos_, (QWidget*)lEsc_, (QWidget*)lCrs_, (QWidget*)lEstado_}) sb->addPermanentWidget(l);
  auto panel = [&](const char* ic, const char* t, std::function<void(bool)> f) {
    auto* b = herramienta(this, ic, "", t, {});
    b->setCheckable(true);
    b->setObjectName("panelB");
    connect(b, &QToolButton::clicked, this, [f](bool s) { f(s); });
    sb->addPermanentWidget(b);
    return b;
  };
  bIzq_ = panel("panel_izq", "Panel izquierdo (Ctrl+B)", [this](bool s) { vista_lados(s, -1); });
  bAba_ = panel("panel_aba", "Registro y consola (Ctrl+L)", [this](bool s) { dAbajo_->setVisible(s); });
  bDer_ = panel("panel_der", "Panel derecho", [this](bool s) { vista_lados(-1, s); });
  bIzq_->setChecked(true);
  bDer_->setChecked(true);
}
void Ventana::arma_barra() {
  barra_ = new QWidget;
  barra_->setObjectName("barra");
  barra_->setAttribute(Qt::WA_StyledBackground);
  auto* h = new QHBoxLayout(barra_);
  h->setContentsMargins(10, 4, 10, 4);
  h->setSpacing(2);
  lMarca_ = new QLabel;
  lMarca_->setPixmap(marca(tema_oscuro() ? ":/simbolo-oscuro.svg" : ":/simbolo.svg", QSize(32, 28), devicePixelRatioF()));
  lMarca_->setAccessibleName("YakuSheds");
  h->addWidget(lMarca_);
  h->addSpacing(10);
  h->addWidget(herramienta(this, "mas!", "", "Proyecto nuevo (Ctrl+N)", [this] { nuevo(); }));
  h->addWidget(herramienta(this, "abrir!", "", "Abrir un proyecto (Ctrl+O)", [this] { abre_dialogo(); }));
  h->addWidget(bGua_ = herramienta(this, "guardar!", "", "Guardar el proyecto (Ctrl+S)", [this] { guarda(); }));
  h->addSpacing(6);
  h->addWidget(bDes_ = herramienta(this, "deshacer!", "", "Deshacer (Ctrl+Z)", [this] { deshace(false); }));
  h->addWidget(bReh_ = herramienta(this, "rehacer!", "", "Rehacer (Ctrl+Y)", [this] { deshace(true); }));
  h->addStretch(1);
  lProy_ = new QLabel;
  lProy_->setObjectName("proyecto");
  h->addWidget(lProy_);
  h->addStretch(1);
  auto* b = new QPushButton("  Buscar una orden o un método");
  b->setObjectName("buscador");
  b->setIcon(icono_de("buscar!"));
  b->setProperty("icono", "buscar!");
  b->setToolTip("Ctrl+K");
  b->setCursor(Qt::IBeamCursor);
  b->setFixedWidth(270);
  connect(b, &QPushButton::clicked, this, [this] { busca(); });
  h->addWidget(b);
  h->addSpacing(8);
  h->addWidget(bAv_ = herramienta(this, "aviso!", "", "Ver los avisos", [this] { lado(Avisos); }));
  h->addWidget(herramienta(this, "ayuda!", "", "Manual de la interfaz (F1)", [this] { manual("manual-de-usuario.html"); }));
  h->addWidget(herramienta(this, "tema!", "", "Tema claro u oscuro", [this] { pon_tema_ventana(!tema_oscuro()); }));
}
void Ventana::vista_lados(int i, int d) {
  if (i >= 0) izq_->setVisible(i);
  if (d >= 0) panelDer_->setVisible(d);
  bIzq_->setChecked(izq_->isVisibleTo(this));
  bDer_->setChecked(panelDer_->isVisibleTo(this));
  const bool v = panelDer_->isVisibleTo(this);
  for (int k = 0; k < cantos_.size(); k++) cantos_[k]->setChecked(v && lado_->currentIndex() == k);
  for (int k = 0; k < 5; k++)
    for (auto* o : oLado_[k]) o->setChecked(v && lado_->currentIndex() == k);
}
void Ventana::lado(int i) {
  lado_->setCurrentIndex(i);
  consulta();
  vista_lados(-1, 1);
}
Hojas* Ventana::hojas() const {
  if (auto* d = doc()) return d->vista->hojas();
  switch (principal_->currentIndex()) {
    case PMapa:
      return vista_ == 1 ? morf_ : nullptr;
    case Series:
      return tSerie_;
    case Crecidas:
      return tCre_;
    case Caudales:
      return tCau_;
  }
  return nullptr;
}
QVector<Apunte> Ventana::apuntes() const {
  if (!doc() && (principal_->currentIndex() == PMapa || principal_->currentIndex() == PLaminas)) {
    QVector<Apunte> a;
    const json& c = p_.j["cuenca"];
    if (c.is_object() && c.contains("morfologia")) {
      a.push_back({"Morfología de la cuenca", c["morfologia"]});
      if (c["morfologia"].contains("calculos"))
        for (auto& x : c["morfologia"]["calculos"]) a.push_back({qs(x["nombre"]), x});
    }
    return a;
  }
  auto* h = hojas();
  return h ? h->apuntes() : QVector<Apunte>{};
}
// Solo se llena lo que se está viendo
void Ventana::consulta() {
  if (cerrando_) return;
  const int i = lado_->currentIndex();
  auto* d = doc();
  const int p = principal_->currentIndex();
  const QString n = d || p != PMapa ? "Datos" : "Propiedades";
  cantos_[0]->pon(d || p != PMapa ? "datos" : "cuenca", n);
  static const char* T[5][2] = {{"datos", ""}, {"tabla", "Resultados"}, {"paso", "Paso a paso"}, {"fuentes", "Método y fuentes"}, {"avisos", "Avisos del proyecto"}};
  tLado_->setText(i ? QString(T[i][1]) : d ? "Datos" : p == PMapa ? "Propiedades de la cuenca" : p == Series ? "Series del proyecto" : p == Crecidas ? "Datos de la crecida" : p == Caudales ? "Datos de los modelos" : p == PLaminas ? "Lámina y cajetín" : p == PInforme ? "Informe" : "Datos");
  iLado_->setPixmap(icono_de(i ? T[i][0] : p == PMapa && !d ? "cuenca" : "datos").pixmap(18));
  const auto A = i && i < Avisos ? apuntes() : QVector<Apunte>{};
  if (i == Valores) valores_->pon(A);
  if (i == Pasos) pasos_->pon(A);
  if (i == Fuentes) {
    QStringList m;
    for (auto& a : A)
      if (Registro::uno().hay(a.resultado.value("metodo", ""))) m << qs(a.resultado["metodo"]);
    if (d && m.isEmpty()) m << d->metodo;
    fuentes_->pon(m);
  }
}
void Ventana::figuras(int m) {
  if (auto* h = hojas()) h->modo(m);
  contexto();
}

void Ventana::espacio(int e) {
  esp_ = e;
  cinta_->elige(e);
  static const int P[] = {Inicio, PMapa, Series, Crecidas, Caudales, Catalogo, Catalogo, PLaminas, PInforme, -1};
  if (e == HBalance) gruposC_ = {"Evapotranspiración", "Balance", "Sequías", "Nieve", "Régimen", "Embalses", "Recarga", "Flujo", "Pozos", "Acuífero y río", "Erosión"};
  if (e == HMetodos) gruposC_.clear();
  if (P[e] >= 0) pagina(P[e]);
}
void Ventana::pagina(int p) {
  principal_->setCurrentIndex(p);
  if (p == Catalogo) {
    QSignalBlocker b(filtro_);
    filtro_->clear();
    llena_catalogo();
  }
  if (p == Guardados) refresca_resultados();
  if (p == Inicio) refresca_inicio();
  if (p == Crecidas || p == Caudales) llena_formularios();
  if (p == Series && serie_ < 0 && !p_.j["series"].empty()) ver_serie(0);
  if (p == PLaminas) {
    json par = json::object();
    if (p_.j["comunes"].contains("tc")) par["tc"] = p_.j["comunes"]["tc"]["v"];
    laminas_->pon(la_cuenca(), p_.j, par, mapa_->tema());
  }
  if (p == PInforme) refresca_informe();
  static const char* N[] = {"Inicio", "Métodos", "Mapa", "Resultados", "Series", "Crecidas", "Caudales", "Láminas", "Informe"};
  centro_->setTabText(0, N[p]);
  centro_->setCurrentIndex(0);
  contexto();
}
void Ventana::contexto() {
  if (cerrando_) return;
  const int p = principal_->currentIndex();
  auto* d = doc();
  // Con un método abierto hacen falta los botones de calcular
  if (d && (esp_ == HInicio || esp_ == HCuenca || esp_ >= HLaminas)) cinta_->elige(esp_ = HMetodos);
  QWidget* w = d ? d->panel : p == PMapa ? panelMapa_ : p == Series ? panelSeries_ : p == Crecidas ? panelCre_ : p == Caudales ? panelCau_ : p == PLaminas ? laminas_->panel() : p == PInforme ? panelInf_ : panelNada_;
  const bool cambia = derecha_->currentWidget() != w;
  derecha_->setCurrentWidget(w);
  // Las capas solo hacen falta con el mapa a la vista
  const bool mapa = !d && (p == PMapa || p == PLaminas);
  if (!mapa && izq_->currentIndex() == 2) izq_->setCurrentIndex(0);
  izq_->setTabVisible(2, mapa);
  const bool nada = !d && (p == Inicio || p == Guardados || p == Catalogo);
  tiraDer_->setVisible(!nada);
  if (nada)
    panelDer_->hide();
  else if (cambia) {
    if (d) lado_->setCurrentIndex(Datos);
    panelDer_->show();
  }
  consulta();
  vista_lados(-1, -1);
  // Botones de la cinta
  auto* h = hojas();
  const bool hay = h && h->figuras();
  for (int i = 0; i < 3; i++)
    for (auto* o : oFig_[i]) {
      o->setEnabled(hay);
      o->setChecked(hay && h->modo() == i);
    }
  const bool calc = d || p == Crecidas || p == Caudales;
  for (auto* o : oCalc_) o->setEnabled(calc);
  for (auto& [k, b] : bVista_) b->setChecked(p == PMapa && vista_ == k);
  for (auto* o : oPag_) o->setChecked(!d && o->property("pag").toInt() == p);
  // Estado de lo que se ve
  QString e;
  if (d && d->vista->resultado().is_object()) e = d->vista->estado();
  else if (!d && p == Crecidas && p_.j["estudios"].contains("crecidas")) e = "calculado";
  else if (!d && p == Caudales && p_.j["estudios"].contains("caudales")) e = "calculado";
  else if (!d && p == PMapa && p_.j["cuenca"].is_object()) e = qs(p_.j["cuenca"].value("estado", json("calculado")));
  lEstado_->setVisible(!e.isEmpty());
  if (!e.isEmpty()) {
    const Insignia i = insignia_estado(e);
    lEstado_->setText("● " + i.texto);
    lEstado_->setStyleSheet("color:" + i.tinta.name());
  }
  for (QWidget* l : {(QWidget*)lPos_, (QWidget*)lEsc_, (QWidget*)lCrs_}) l->setVisible(!d && p == PMapa);
}

void Ventana::llena_catalogo() {
  catalogo_->clear();
  const QString f = sin_tildes(filtro_->text().trimmed());
  QStringList g = gruposC_;
  if (g.isEmpty() || !f.isEmpty()) {
    g.clear();
    for (auto& m : Registro::uno().todos())
      if (QString n = QString::fromStdString(m.ficha.grupo); !g.contains(n)) g << n;
  }
  for (auto& n : g) {
    QTreeWidgetItem* p = nullptr;
    for (auto& m : Registro::uno().todos())
      if (QString::fromStdString(m.ficha.grupo) == n) {
        QString t = QString::fromStdString(m.ficha.nombre), q = QString::fromStdString(m.ficha.proposito);
        if (!f.isEmpty() && !sin_tildes(t + " " + q + " " + n).contains(f)) continue;
        if (!p) {
          p = new QTreeWidgetItem(catalogo_, {" " + n});
          p->setIcon(0, icono_de(icono_grupo(n)));
          p->setFirstColumnSpanned(true);
          p->setFlags(Qt::ItemIsEnabled);
          p->setForeground(0, colores().acento);
          QFont b = catalogo_->font();
          b.setWeight(QFont::DemiBold);
          p->setFont(0, b);
          p->setSizeHint(0, QSize(0, 38));
          p->setExpanded(true);
        }
        auto* i = new QTreeWidgetItem(p, {t, q});
        i->setData(0, Qt::UserRole, QString::fromStdString(m.ficha.id));
        i->setForeground(1, colores().tinta2);
        i->setToolTip(1, q);
        i->setSizeHint(0, QSize(0, 30));
      }
  }
  if (!catalogo_->topLevelItemCount()) new QTreeWidgetItem(catalogo_, {"Ningún método coincide"});
}

// ---------- Métodos sueltos
DocMetodo* Ventana::doc() const {
  int i = centro_->currentIndex();
  return i > 0 && i <= (int)docs_.size() ? docs_[i - 1].get() : nullptr;
}
void Ventana::metodo(const QString& id, const json& datos) {
  for (size_t i = 0; i < docs_.size(); i++)
    if (docs_[i]->metodo == id && datos.is_null()) {
      centro_->setCurrentIndex(i + 1);
      return;
    }
  json f = Registro::uno().ficha(ss(id));
  auto d = std::make_unique<DocMetodo>();
  d->metodo = id;
  d->vista = new VistaResultado;
  d->pagina = d->vista;
  d->form = new Formulario(f);
  d->panel = new QWidget;
  auto* v = new QVBoxLayout(d->panel);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(0);
  auto* s = new QScrollArea;
  s->setWidgetResizable(true);
  s->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  s->setWidget(d->form);
  v->addWidget(s, 1);
  auto* pie = new QWidget;
  pie->setObjectName("panel");
  auto* h = new QVBoxLayout(pie);
  h->setContentsMargins(14, 8, 14, 12);
  DocMetodo* q = d.get();
  d->calcular = boton(this, "calc", "Calcular", [this] { calcula(); }, true);
  d->calcular->setToolTip("F5");
  h->addWidget(d->calcular);
  auto* g = new QHBoxLayout;
  g->addWidget(boton(this, "ejemplo", "Datos de ejemplo", [q] { q->form->pon(Registro::uno().ejemplo(ss(q->metodo))); }));
  d->copia = boton(this, "copiar", "Guardar copia", [this, q] {
    p_.recuerda();
    q->guardado = QString::fromStdString(p_.agrega(q->entradas, q->vista->resultado()));
    dice("Guardado aparte como " + q->guardado + ". El anterior se conserva para comparar.");
    refresca();
  });
  d->copia->setToolTip("Guarda este resultado con otro número, para compararlo con el siguiente");
  d->copia->setEnabled(false);
  g->addWidget(d->copia);
  h->addLayout(g);
  v->addWidget(pie);
  connect(d->form, &Formulario::cambio, this, [this, q] {
    q->form->limpia_fallas();
    if (q->vista->resultado().is_object() && q->vista->estado() != "desactualizado") {
      q->vista->pon_estado("desactualizado");
      contexto();
    }
  });
  connect(d->vista->hojas(), &Hojas::cambia, this, [this, q] {
    if (doc() == q) contexto();
  });
  connect(d->vista, &VistaResultado::ejemplo, this, [this, q] {
    q->form->pon(Registro::uno().ejemplo(ss(q->metodo)));
    calcula();
  });
  connect(d->form, &Formulario::pide_archivo, this, &Ventana::trae_archivo);
  connect(d->form, &Formulario::pide_serie, this, &Ventana::trae_serie);
  connect(d->vista, &VistaResultado::usar, this, [this](const QString& dato, const QString& e, const json& val) {
    p_.recuerda();
    comun(ss(dato), val, "calculado", ss(e));
  });
  // Vienen puestos las opciones y los valores de costumbre. Lo demás queda vacío, salvo que esté en el proyecto
  json ini = json::object();
  for (auto& e : f["entradas"])
    if (e["tipo"] == "opcion" || e.value("habitual", false)) ini[e["id"].get<std::string>()] = e["ejemplo"];
  json sr = llena_de_series(p_, ss(id), serie_), r = p_.rellena(ss(id));
  for (auto& [k, x] : sr.items()) ini[k] = x;
  for (auto& [k, x] : r.items())
    if (!sr.contains(k) || sr[k]["v"].is_null()) ini[k] = x;
  if (!datos.is_null())
    for (auto& [k, x] : datos.items()) ini[k] = x;
  d->form->pon(ini);
  d->vista->vacia(f);
  derecha_->addWidget(d->panel);
  QString t = qs(f["nombre"]);
  int i = centro_->addTab(d->pagina, icono_de(icono_grupo(qs(f["grupo"]))), t.size() > 30 ? t.left(28) + "…" : t);
  centro_->setTabToolTip(i, t);
  docs_.push_back(std::move(d));
  centro_->setCurrentIndex(i);
}
void Ventana::cierra_doc(int i) {
  if (i < 1 || i > (int)docs_.size()) return;
  auto d = std::move(docs_[i - 1]);
  docs_.erase(docs_.begin() + i - 1);
  centro_->removeTab(i);
  derecha_->removeWidget(d->panel);
  d->panel->deleteLater();
  d->pagina->deleteLater();
  contexto();
}
void Ventana::calcula() {
  DocMetodo* d = doc();
  if (!d) {
    if (principal_->currentIndex() == Crecidas) calcula_crecidas();
    if (principal_->currentIndex() == Caudales) calcula_caudales();
    return;
  }
  if (!d->calcular->isEnabled()) return;
  json in;
  try {
    in = d->form->datos();
  } catch (const Error& e) {
    d->form->marca_falla(QString::fromStdString(e.campo), e.what());
    return;
  }
  d->form->limpia_fallas();
  d->calcular->setEnabled(false);
  QPointer<QWidget> vivo = d->pagina;
  auto r = std::make_shared<json>();
  std::string id = ss(d->metodo);
  tareas_->lanza(
      QString::fromStdString(Registro::uno().busca(id).ficha.nombre),
      [r, id, in](Contexto& c) { *r = Registro::uno().ejecuta(id, in, c); },
      [this, d, vivo, r, in, id] {
        if (!vivo) return;
        d->calcular->setEnabled(true);
        d->entradas = in;
        d->vista->pon(*r, Registro::uno().ficha(id));
        d->copia->setEnabled(true);
        // Se guarda solo. Volver a calcular en la misma pestaña cambia el mismo resultado
        p_.recuerda();
        if (!d->guardado.isEmpty() && p_.resultado(ss(d->guardado)))
          p_.cambia(ss(d->guardado), in, *r);
        else
          d->guardado = QString::fromStdString(p_.agrega(in, *r));
        refresca();
        contexto();
      },
      [this, d, vivo](const Error& e) {
        if (!vivo) return;
        d->calcular->setEnabled(true);
        if (e.codigo == "cancelado") return;
        if (!e.campo.empty())
          d->form->marca_falla(QString::fromStdString(e.campo), e.what());
        else
          falla("No se pudo calcular", e);
      });
}
void Ventana::abre_resultado(const QString& id) {
  for (size_t i = 0; i < docs_.size(); i++)
    if (docs_[i]->guardado == id) {
      centro_->setCurrentIndex(i + 1);
      return;
    }
  const json* g = p_.resultado(ss(id));
  if (!g) return;
  json in = (*g)["entradas"], r = (*g)["resultado"];
  QString e = QString::fromStdString(p_.estado(*g));
  metodo(qs(r["metodo"]), in);
  if (auto* d = doc()) {
    d->entradas = in;
    d->guardado = id;
    d->vista->pon(r, Registro::uno().ficha(r["metodo"]));
    d->copia->setEnabled(true);
    if (e == "desactualizado") d->vista->pon_estado(e, "Un dato del proyecto cambió después de este cálculo. Pulse F5 para hacerlo otra vez.");
    int i = centro_->currentIndex();
    centro_->setTabText(i, id + " " + centro_->tabText(i));
    contexto();
  }
}
void Ventana::ver_paso(const json& r) {
  json in = json::object();
  for (auto& [k, v] : r["entradas"].items())
    in[k] = r.contains("origenes") && r["origenes"].contains(k)
                ? json{{"v", v}, {"origen", r["origenes"][k].value("origen", "")}, {"nota", r["origenes"][k].value("nota", "")}}
                : v;
  metodo(qs(r["metodo"]), in);
  if (auto* d = doc()) {
    d->entradas = in;
    d->vista->pon(r, Registro::uno().ficha(r["metodo"]));
    d->copia->setEnabled(true);
    contexto();
  }
}
void Ventana::comun(const std::string& d, const json& v, const std::string& o, const std::string& n, bool avisa) {
  p_.pon_comun(d, v, o, n);
  QString nom;
  for (auto& q : datos_comunes())
    if (q.id == d) nom = QString::fromStdString(q.nombre);
  json c = p_.comun(d);
  for (auto& q : docs_)
    for (auto& x : datos_comunes())
      if (x.id == d)
        for (auto& [m, campo] : x.destinos)
          if (m == ss(q->metodo)) q->form->pon(json{{campo, c}});
  if (!avisa) return;
  dice(nom + " guardado en el proyecto. Los métodos que lo piden lo reciben solos.", 7000);
  refresca();
}

// ---------- Proyecto
void Ventana::refresca() {
  QString n = qs(p_.j["nombre"]);
  setWindowTitle((p_.cambiado ? "● " : "") + n + " – YakuSheds");
  lProy_->setText("<b>" + n.toHtmlEscaped() + "</b>&nbsp;&nbsp;<span style='color:" + colores().tinta2.name() + "'>" + (p_.ruta.empty() ? "sin guardar" : p_.cambiado ? "con cambios" : "guardado") + "</span>");
  bDes_->setEnabled(p_.puede_deshacer());
  bReh_->setEnabled(p_.puede_rehacer());
  bGua_->setEnabled(p_.cambiado || p_.ruta.empty());
  refresca_arbol();
  refresca_guia();
  refresca_avisos();
  refresca_lista();
  refresca_resumen();
  refresca_series();
  if (principal_->currentIndex() == Guardados) refresca_resultados();
  if (principal_->currentIndex() == Inicio) refresca_inicio();
  if (principal_->currentIndex() == PInforme) refresca_informe();
}
void Ventana::refresca_arbol() {
  const int y = arbol_->verticalScrollBar()->value();
  QSet<QString> cerradas{"Datos del proyecto"}, vistas;  // esa lista es larga: se abre cuando se pide
  for (int i = 0; i < arbol_->topLevelItemCount(); i++) {
    const QString t = arbol_->topLevelItem(i)->data(0, Qt::UserRole + 2).toString();
    if (arbol_->topLevelItem(i)->isExpanded())
      cerradas.remove(t);
    else
      cerradas << t;
    vistas << t;
  }
  arbol_->clear();
  auto it = [](QTreeWidgetItem* p, const QString& ic, const QString& t, const QString& tipo = {}, const QString& id = {}) {
    auto* i = new QTreeWidgetItem(p, {t});
    i->setIcon(0, icono_de(ic));
    i->setData(0, Qt::UserRole, tipo);
    i->setData(0, Qt::UserRole + 1, id);
    i->setToolTip(0, t);
    i->setSizeHint(0, QSize(0, 25));
    return i;
  };
  auto raiz = [&](const QString& ic, const QString& t, int n, int hoja) {
    auto* i = new QTreeWidgetItem(arbol_, {t + (n ? QString("  (%1)").arg(n) : "")});
    i->setIcon(0, icono_de(ic));
    QFont f = arbol_->font();
    f.setWeight(QFont::DemiBold);
    i->setFont(0, f);
    i->setData(0, Qt::UserRole, hoja == HInforme ? "resultados" : "hoja");
    i->setData(0, Qt::UserRole + 1, QString::number(hoja));
    i->setData(0, Qt::UserRole + 2, t);
    i->setSizeHint(0, QSize(0, 28));
    i->setExpanded(!cerradas.contains(t) || (!vistas.contains(t) && t != "Datos del proyecto"));
    return i;
  };
  const auto& j = p_.j;
  auto* c0 = raiz("cuenca", "Cuencas", j["cuencas"].size(), HCuenca);
  if (!j["terreno"].is_null())
    it(c0, "terreno", QFileInfo(qs(j["terreno"]["ruta"])).fileName() + ", " + numero_es(j["terreno"]["celda_m"], 3) + " m", "mapa")
        ->setToolTip(0, QDir::toNativeSeparators(qs(j["terreno"]["ruta"])));
  for (auto& c : j["cuencas"]) {
    auto* i = it(c0, "cuenca", qs(c["nombre_propio"]) + ", " + numero_es(c["valores"][0]["v"], 4) + " km²", "cuenca", qs(c["id"]));
    if (c["id"] == p_.activa()) arbol_->setCurrentItem(i);
  }
  for (auto& c : j["capas"]) it(c0, "capas", QFileInfo(qs(c["ruta"])).completeBaseName(), "mapa");
  if (j.contains("estaciones") && j["estaciones"].is_object()) it(c0, "interpola", QString("Estaciones, %1").arg(j["estaciones"]["filas"].size()), "estaciones");
  auto* s0 = raiz("serie", "Series", j["series"].size(), HSeries);
  int k = 0;
  for (auto& q : j["series"]) {
    const QString u = qs(q["unidad"]), t = q.contains("tipo") ? qs(q["tipo"]) : u == "mm" ? "lluvia" : u == "m³/s" ? "caudal" : u == "°C" ? "tmed" : "otra";
    it(s0, t == "lluvia" ? "lluvia" : t == "maximos" ? "maximos" : t == "caudal" || t == "qmax" ? "caudal" : t == "etp" ? "etp" : t.startsWith("t") ? "temperatura" : "serie", qs(q["nombre"]) + (u.isEmpty() ? "" : ", " + u), "serie", QString::number(k++));
  }
  auto* e0 = raiz("crecida", "Estudios", 0, HCrecidas);
  auto est = [&](const char* id, const char* ic, const char* t, int h) {
    auto* i = it(e0, ic, t, "hoja", QString::number(h));
    if (!j["estudios"].contains(id)) i->setForeground(0, colores().tinta2);
  };
  est("crecidas", "crecida", "Crecidas de diseño", HCrecidas);
  est("caudales", "calibrar", "Caudales diarios", HCaudales);
  if (!j["comunes"].empty()) {
    auto* s = raiz("datos", "Datos del proyecto", 0, HMetodos);
    for (auto& d : datos_comunes())
      if (j["comunes"].contains(d.id)) {
        auto& c = j["comunes"][d.id];
        QString un;
        for (auto& [me, ca] : d.destinos)
          if (un.isEmpty() && Registro::uno().hay(me))
            for (auto& e : Registro::uno().busca(me).ficha.entradas)
              if (e.id == ca) un = QString::fromStdString(e.unidad);
        QString v = c["v"].is_number() ? numero_es(c["v"], 4) + (un.isEmpty() ? "" : " " + un) : QString::number(c["v"].size()) + (c["v"].size() && c["v"][0].is_array() ? " filas" : " datos");
        it(s, "datos", QString::fromStdString(d.nombre) + ": " + v)->setToolTip(0, "Origen: " + qs(c["origen"]) + ". " + qs(c["nota"]));
      }
  }
  auto* r0 = raiz("informe", "Resultados", j["resultados"].size(), HInforme);
  for (auto& q : j["resultados"]) {
    std::string e = p_.estado(q);
    QString ic = "metodos";
    if (Registro::uno().hay(q["resultado"]["metodo"])) ic = icono_grupo(QString::fromStdString(Registro::uno().busca(q["resultado"]["metodo"]).ficha.grupo));
    it(r0, e == "no_adoptar" || e == "desactualizado" ? "avisos" : ic, qs(q["id"]) + " " + qs(q["resultado"]["nombre"]), "resultado", qs(q["id"]));
  }
  arbol_->verticalScrollBar()->setValue(y);
}
// Los pasos del trabajo, con lo que ya está y lo que falta
void Ventana::refresca_guia() {
  const auto& j = p_.j;
  QVector<PasoGuia> P;
  auto val = [](const json& r, const char* id) {
    if (r.is_object() && r.contains("valores"))
      for (auto& v : r["valores"])
        if (v["id"] == id && v["v"].is_number()) return v["v"].get<double>();
    return (double)NAN;
  };
  const bool te = !j["terreno"].is_null();
  P.push_back({te ? 1 : 0, "Terreno", te ? numero_es(j["terreno"]["columnas"], 6) + " × " + numero_es(j["terreno"]["filas"], 6) + " celdas de " + numero_es(j["terreno"]["celda_m"], 3) + " m" : "Abra un GeoTIFF: Copernicus GLO-30, SRTM, ALOS…", [this, te] { te ? espacio(HCuenca) : abre_terreno_dialogo(); }});
  const json& c = j["cuenca"];
  const bool cu = c.is_object(), mal = cu && c.value("estado", "") == "no_adoptar";
  P.push_back({mal ? 2 : cu ? 1 : 0, "Cuenca", cu ? numero_es(val(c, "area"), 4) + " km²" + (mal ? ". Toca el borde del terreno" : ", con su morfología") : "Haga clic en el río donde termina", [this, cu] { espacio(HCuenca); if (!cu) marca_salida(); }});
  const size_t ns = j["series"].size();
  P.push_back({ns ? 1 : 0, "Series", ns ? (ns == 1 ? QString("1 serie: ") : QString("%1 series: ").arg(ns)) + qs(j["series"][0]["nombre"]) + (ns > 1 ? "…" : "") : "Lluvia y temperatura, en CSV o Excel", [this, ns] { espacio(HSeries); if (!ns) importa_dialogo(); }});
  QString dc = "Elija la lluvia y pulse Calcular todo";
  int ec = 0;
  if (j["estudios"].contains("crecidas")) {
    const json& r = j["estudios"]["crecidas"]["resultado"];
    ec = 1;
    dc = "Lluvia de diseño calculada";
    for (auto& a : r["avisos"])
      if (const QString t = qs(a["texto"]); t.startsWith("Para llegar al caudal falta")) dc += ". " + t.section(". ", 0, 0);
    for (auto& p : r["pasos"])
      if (p["clave"] == "crecida" && p["resultado"]["tablas"].size())
        for (auto& f : p["resultado"]["tablas"][0]["filas"])
          if (f[0] == 100) dc = numero_es(f[3], 4) + " m³/s con 100 años de periodo de retorno";
    for (auto& a : r["avisos"])
      if (a["nivel"] == "grave") ec = 2, dc = qs(a["texto"]);
  }
  tCreG_ = dc;
  P.push_back({ec, "Crecidas de diseño", dc, [this] { espacio(HCrecidas); }});
  QString dq = busca_serie(j, "caudal") >= 0 ? "Calibre uno o más modelos con el caudal medido" : "Sin aforos también: se generan desde la lluvia";
  int eq = 0;
  if (j["estudios"].contains("caudales") && j["estudios"]["caudales"]["resultado"].value("modo", "") == "generado") {
    const json& r = j["estudios"]["caudales"]["resultado"];
    for (auto& p : r["pasos"])
      if (p["clave"] == "generado") dq = "Generado: " + numero_es(val(p["resultado"], "medio"), 3) + " m³/s de media" + (r["saber"] == "nada" ? ". Falta un caudal de apoyo" : "");
    eq = r["saber"] == "nada" ? 2 : 1;
  } else if (j["estudios"].contains("caudales")) {
    eq = 1;
    dq = "Modelos calibrados";
    const json& t = j["estudios"]["caudales"]["resultado"]["resumen"]["tablas"][0];
    double mj = -1e9;
    for (size_t i = 0; i < t["filas"].size(); i++)
      if (const json& k = t["filas"][i][4].is_number() ? t["filas"][i][4] : t["filas"][i][1]; k.is_number() && k.get<double>() > mj) mj = k, dq = qs(t["rotulos"][i]) + ": KGE " + numero_es(mj, 2);
    if (mj < .5) eq = 2;
  }
  tCauG_ = dq;
  P.push_back({eq, "Caudales diarios", dq, [this] { espacio(HCaudales); }});
  const json m = j.value("membrete", json::object());
  QStringList falta;
  for (auto [k, n] : {std::pair{"empresa", "empresa"}, {"responsable", "responsable"}, {"reviso", "revisión"}})
    if (qs(m.value(k, json(""))).isEmpty()) falta << n;
  P.push_back({!cu ? 0 : falta.isEmpty() ? 1 : 2, "Láminas", !cu ? "Plano A3 con ubicación, leyenda y cajetín" : falta.isEmpty() ? "El cajetín está completo" : "En el cajetín falta: " + falta.join(", "), [this] { espacio(HLaminas); }});
  P.push_back({0, "Informe", "PDF, Word o página web", [this] { espacio(HInforme); }});
  guia_->pon(P);
}
void Ventana::refresca_avisos() {
  avisos_->clear();
  int graves = 0;
  auto pon = [&](const QString& t, const QString& n, const QString& id) {
    auto& c = colores();
    graves += n == "grave";
    auto* i = new QListWidgetItem(icono("aviso", n == "grave" ? c.error : c.aviso), t);
    i->setData(Qt::UserRole, id);
    avisos_->addItem(i);
  };
  for (auto& c : p_.j["cuencas"])
    for (auto& a : c["avisos"])
      if (a["nivel"] != "nota") pon(qs(c["nombre_propio"]) + ": " + qs(a["texto"]), qs(a["nivel"]), "");
  for (auto& [k, e] : p_.j["estudios"].items())
    for (auto& a : e["resultado"]["avisos"])
      if (a["nivel"] != "nota") pon((k == "crecidas" ? "Crecidas: " : "Caudales: ") + qs(a["texto"]), qs(a["nivel"]), "");
  for (auto& r : p_.j["resultados"]) {
    QString id = qs(r["id"]);
    if (p_.estado(r) == "desactualizado")
      pon(id + ": un dato del proyecto cambió después de calcular " + qs(r["resultado"]["nombre"]).toLower() + ". Ábralo y calcule otra vez.", "aviso", id);
    for (auto& a : r["resultado"]["avisos"])
      if (a["nivel"] != "nota") pon(id + ": " + qs(a["texto"]), qs(a["nivel"]), id);
  }
  const int n = avisos_->count();
  if (!n) avisos_->addItem("Sin avisos.");
  cantos_[Avisos]->cuenta(n);
  bAv_->setText(n ? QString::number(n) : "");
  bAv_->setToolButtonStyle(n ? Qt::ToolButtonTextBesideIcon : Qt::ToolButtonIconOnly);
}
void Ventana::refresca_resultados() {
  QSignalBlocker b(resultados_);
  resultados_->setRowCount(0);
  for (auto& r : p_.j["resultados"]) {
    int i = resultados_->rowCount();
    resultados_->insertRow(i);
    auto& q = r["resultado"];
    auto pon = [&](int c, const QString& t) {
      auto* x = new QTableWidgetItem(t);
      if (c != 5) x->setFlags(x->flags() & ~Qt::ItemIsEditable);
      resultados_->setItem(i, c, x);
      return x;
    };
    pon(0, qs(r["id"]));
    pon(1, qs(q["nombre"]));
    const json* v = nullptr;
    for (auto& x : q["valores"])
      if (x["id"] == q.value("principal", "")) v = &x;
    pon(2,
        v ? qs((*v)["nombre"]) + ": " + ((*v)["v"].is_null() ? "–" : numero_es((*v)["v"], 4)) + " " + qs((*v)["unidad"])
          : "");
    Insignia s = insignia_estado(QString::fromStdString(p_.estado(r)));
    auto* e = pon(3, s.texto);
    e->setForeground(s.tinta);
    e->setBackground(s.fondo);
    pon(4, qs(r["fecha"]).replace('T', ' ').left(16));
    pon(5, qs(r["nota"]))->setToolTip("Doble clic para escribir una nota");
  }
  for (int c = 0; c < 5; c++) resultados_->resizeColumnToContents(c);
  for (int c = 1; c < 3; c++)
    resultados_->setColumnWidth(c, std::min(resultados_->columnWidth(c) + 12, c == 1 ? 236 : 262));
}
void Ventana::exporta_csv(const json& r) {
  QStringList n;
  for (auto& t : r["tablas"]) n << qs(t["nombre"]);
  if (n.isEmpty()) {
    dice("Este resultado no tiene tablas.");
    return;
  }
  bool ok = true;
  QString e = n.size() == 1 ? n[0] : QInputDialog::getItem(this, "Exportar CSV", "Tabla", n, 0, false, &ok);
  if (ok) guarda_csv(this, r["tablas"][n.indexOf(e)]);
}
QStringList Ventana::elegidos() const {
  QStringList l;
  for (auto& i : resultados_->selectionModel()->selectedRows()) l << resultados_->item(i.row(), 0)->text();
  return l;
}
void Ventana::compara() {
  if (principal_->currentIndex() != Guardados || doc()) pagina(Guardados);
  QStringList e = elegidos();
  if (e.size() < 2) {
    QMessageBox::information(this, "Comparar", "Elija dos o más resultados de la lista (con Ctrl) y pulse Comparar.");
    return;
  }
  QDialog d(this);
  d.setWindowTitle("Comparar resultados");
  d.resize(820, 560);
  auto* v = new QVBoxLayout(&d);
  auto* t = new QTableWidget;
  t->setColumnCount(e.size() + 2);
  QStringList h{"Dato", "Unidad"};
  std::vector<const json*> R;
  for (auto& i : e) {
    auto* r = p_.resultado(ss(i));
    R.push_back(r);
    h << i + "\n" + qs((*r)["resultado"]["nombre"]);
  }
  t->setHorizontalHeaderLabels(h);
  t->verticalHeader()->hide();
  t->setEditTriggers(QAbstractItemView::NoEditTriggers);
  auto fila = [&](const QString& n, const QString& u, std::function<QString(const json&)> f, bool negrita) {
    QStringList x;
    for (auto* r : R) x << f(*r);
    int i = t->rowCount();
    t->insertRow(i);
    t->setItem(i, 0, new QTableWidgetItem(n));
    t->setItem(i, 1, new QTableWidgetItem(u));
    for (int k = 0; k < x.size(); k++) {
      auto* q = new QTableWidgetItem(x[k]);
      q->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
      if (negrita) {
        QFont z = t->font();
        z.setWeight(QFont::DemiBold);
        q->setFont(z);
      }
      if (x[k] != x[0]) q->setBackground(colores().avisoF);
      t->setItem(i, k + 2, q);
    }
  };
  std::vector<std::array<std::string, 3>> D;
  for (auto* r : R)
    for (auto& x : (*r)["resultado"]["valores"]) {
      std::array<std::string, 3> q{x["id"], x["nombre"], x["unidad"]};
      if (std::none_of(D.begin(), D.end(), [&](auto& z) { return z[0] == q[0]; })) D.push_back(q);
    }
  for (auto& x : D)
    fila(
        QString::fromStdString(x[1]), QString::fromStdString(x[2]),
        [&](const json& r) {
          for (auto& q : r["resultado"]["valores"])
            if (q["id"] == x[0]) return q["v"].is_null() ? QString("–") : numero_es(q["v"], 5);
          return QString();
        },
        true);
  std::vector<std::string> K;
  for (auto* r : R)
    for (auto& [k, x] : (*r)["resultado"]["entradas"].items())
      if ((x.is_number() || x.is_string()) && std::find(K.begin(), K.end(), k) == K.end()) K.push_back(k);
  for (auto& k : K)
    fila(
        "Dato usado: " + QString::fromStdString(k), "",
        [&](const json& r) {
          auto& x = r["resultado"]["entradas"];
          return !x.contains(k) ? QString() : x[k].is_number() ? numero_es(x[k], 6) : qs(x[k]);
        },
        false);
  t->resizeColumnsToContents();
  auto* l = new QLabel("Con fondo, lo que es distinto del primero.");
  l->setObjectName("menor");
  v->addWidget(l);
  v->addWidget(t, 1);
  auto* b = new QDialogButtonBox(QDialogButtonBox::Close);
  connect(b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  v->addWidget(b);
  d.exec();
}


// Los datos del proyecto: cuáles ya están, cuáles son opcionales y qué hace el programa si no los hay
QWidget* Ventana::tarjetas_datos() {
  const auto& j = p_.j;
  auto* r = new Rejilla(250, 3);
  r->parejas();
  enum { Listo, Opcional, Falta };
  auto una = [&](const QString& ic, const QString& t, int e, const QString& x, const QString& o, std::function<void()> f) {
    auto* k = new QFrame;
    k->setObjectName("tarjeta");
    auto* h = new QHBoxLayout(k);
    h->setContentsMargins(13, 11, 13, 11);
    h->setSpacing(12);
    auto* i = new QLabel;
    i->setPixmap(icono_de(ic).pixmap(32));
    h->addWidget(i, 0, Qt::AlignTop);
    auto* v = new QVBoxLayout;
    v->setSpacing(3);
    auto* c = new QHBoxLayout;
    c->addWidget(seccion(t), 1);
    const auto& C = colores();
    const Insignia li = insignia_estado("calculado");
    auto* m = new QLabel(e == Listo ? "Listo" : e == Opcional ? "Opcional" : "Falta");
    m->setStyleSheet(QString("background:%1;color:%2;border-radius:4px;padding:2px 8px;font-weight:600").arg(e == Listo ? li.fondo.name() : e == Opcional ? C.panel.name() : C.avisoF.name(), e == Listo ? li.tinta.name() : e == Opcional ? C.tinta2.name() : C.aviso.name()));
    c->addWidget(m, 0, Qt::AlignTop);
    v->addLayout(c);
    v->addWidget(menor(x));
    v->addStretch(1);
    auto* b = new QPushButton(o);
    b->setObjectName("enlace");
    b->setCursor(Qt::PointingHandCursor);
    b->setAccessibleName(t + ": " + o);
    connect(b, &QPushButton::clicked, this, [f] { f(); });
    v->addWidget(b, 0, Qt::AlignLeft);
    h->addLayout(v, 1);
    r->agrega(k);
  };
  auto fin = [&](const json& s) {
    const int f = s["inicio"];
    const long d = dia_corrido(f / 10000, f / 100 % 100, f % 100);
    const auto& v = s["v"];  // del primer dato al último: un río suele tener muchos menos años que la lluvia
    long p = 0, u = (long)v.size() - 1;
    while (p < u && !v[p].is_number()) p++;
    while (u > p && !v[u].is_number()) u--;
    const int a = fecha(d + p).a, b = fecha(d + u).a;
    return a == b ? QString::number(a) : QString::number(a) + "–" + QString::number(b);
  };
  auto de = [&](const char* c, bool g = false) { return busca_serie(j, c, g); };
  auto ve = [this](int k) { return [this, k] { espacio(HSeries), ver_serie(k); }; };
  const bool te = !j["terreno"].is_null(), cu = !j["cuencas"].empty();
  const json& c = j["cuenca"].is_null() && cu ? j["cuencas"][0] : j["cuenca"];
  una("cuenca", "Cuenca", cu ? Listo : Falta, cu ? qs(c["nombre_propio"]) + ", " + numero_es(c["valores"][0]["v"], 4) + " km², con su morfología" : te ? "El terreno está abierto. Haga clic en el río donde termina." : "Del terreno salen el área, la pendiente y los tiempos.", cu ? "Ver" : te ? "Marcar la salida" : "Abrir el terreno…", [this, cu, te] {
    if (!te) return abre_terreno_dialogo();
    espacio(HCuenca);
    if (!cu) marca_salida();
  });
  const int ll = de("lluvia"), mx = de("maximos"), et = de("etp"), tx = de("tmax"), tn = de("tmin"), tm = de("tmed"), q = de("caudal"), qg = de("caudal", true);
  una("lluvia", "Lluvia", ll >= 0 || mx >= 0 ? Listo : Falta, ll >= 0 ? qs(j["series"][ll]["nombre"]) + ", diaria, " + fin(j["series"][ll]) : mx >= 0 ? "Máximos anuales: sirven para crecidas" : "Diaria, en CSV o Excel. Es lo único que no puede faltar.", ll >= 0 || mx >= 0 ? "Ver" : "Traer…", ll >= 0 || mx >= 0 ? std::function<void()>(ve(ll >= 0 ? ll : mx)) : [this] { importa_dialogo(); });
  const bool ht = tm >= 0 || (tx >= 0 && tn >= 0);
  una("temperatura", "Temperatura", ht ? Listo : et >= 0 ? Opcional : Falta, ht ? QString(tm >= 0 ? "Media" : "Máxima y mínima") + ", " + fin(j["series"][tm >= 0 ? tm : tx]) : et >= 0 ? "No hace falta: ya hay evapotranspiración. Sirve para la nieve." : "De ella sale la evapotranspiración, que piden los modelos de caudal.", ht ? "Ver" : "Traer…", ht ? std::function<void()>(ve(tm >= 0 ? tm : tx)) : [this] { importa_dialogo(); });
  una("etp", "Evapotranspiración", et >= 0 ? Listo : ht ? Opcional : Falta, et >= 0 ? qs(j["series"][et]["nombre"]) + ", " + fin(j["series"][et]) + (ht ? ". Donde no llegue se completa con la temperatura" : "") : ht ? "No hace falta traerla: se calcula de la temperatura con Oudin." : "Tráigala, o traiga la temperatura y se calcula.", et >= 0 ? "Ver" : "Traer…", et >= 0 ? std::function<void()>(ve(et)) : [this] { importa_dialogo(); });
  una("caudal", "Caudal medido", q >= 0 ? Listo : Opcional, q >= 0 ? qs(j["series"][q]["nombre"]) + ", " + fin(j["series"][q]) + ". Con él se calibran los modelos" : qg >= 0 ? "No hay, pero ya se generó uno desde la lluvia. Con uno medido se podría comprobar." : "Si no lo tiene, se genera desde la lluvia. Con un solo dato conocido mejora mucho.", q >= 0 ? "Ver" : "Traer o generar", q >= 0 ? std::function<void()>(ve(q)) : [this] { espacio(HCaudales); });
  const bool nc = j["comunes"].contains("nc");
  una("suelo", "Número de curva", nc ? Listo : Opcional, nc ? numero_es(j["comunes"]["nc"]["v"], 3) + ". Dice cuánta lluvia de una tormenta escurre" : "Solo hace falta para el caudal de las crecidas. Se estima por uso del suelo.", nc ? "Ver" : "Estimar", [this] { espacio(HCrecidas); });
  return r;
}
void Ventana::refresca_inicio() {
  auto* t = inicio_;
  t->limpia();
  auto* lg = new QLabel;
  lg->setPixmap(marca(tema_oscuro() ? ":/simbolo-oscuro.svg" : ":/simbolo.svg", QSize(74, 64), devicePixelRatioF()));
  lg->setAccessibleName("YakuSheds");
  t->agrega(lg);
  t->agrega(menor("Hidrología de cuencas. Por Juan Pablo Sebastián Chavarría Castillo"));
  auto tarjeta = [this](const QString& ic, const QString& a, const QString& b, std::function<void()> f) {
    auto* k = new QPushButton;
    k->setObjectName("grande");
    k->setCursor(Qt::PointingHandCursor);
    k->setAccessibleName(a + ". " + b);
    auto* h = new QHBoxLayout(k);
    h->setContentsMargins(14, 12, 14, 12);
    h->setSpacing(13);
    auto* i = new QLabel;
    i->setPixmap(icono_de(ic).pixmap(36));
    h->addWidget(i, 0, Qt::AlignTop);
    auto* v = new QVBoxLayout;
    v->setSpacing(2);
    v->addWidget(seccion(a));
    v->addWidget(menor(b));
    v->addStretch(1);
    h->addLayout(v, 1);
    for (auto* l : k->findChildren<QLabel*>()) l->setAttribute(Qt::WA_TransparentForMouseEvents);
    k->setMinimumHeight(78);
    connect(k, &QPushButton::clicked, this, [f] { f(); });
    return k;
  };
  const auto& j = p_.j;
  const bool algo = !j["cuencas"].empty() || !j["series"].empty() || !j["resultados"].empty() || !j["terreno"].is_null();
  // Dónde soltar los archivos
  auto* su = new QFrame;
  su->setObjectName("soltar");
  auto* sh = new QHBoxLayout(su);
  sh->setContentsMargins(20, 14, 20, 14);
  sh->setSpacing(16);
  auto* si = new QLabel;
  si->setPixmap(icono_de("importar").pixmap(38));
  sh->addWidget(si);
  auto* sv = new QVBoxLayout;
  sv->setSpacing(2);
  sv->addWidget(seccion("Arrastre aquí sus archivos, todos juntos"));
  sv->addWidget(menor("El terreno (.tif), las series (.csv o Excel), un límite (.shp, .kml) o un proyecto. El programa reconoce qué es cada uno."));
  sh->addLayout(sv, 1);
  sh->addWidget(boton(this, "abrir", "Elegir archivos…", [this] {
    if (const QStringList l = abre_archivos_de(this, "Abrir archivos", F_TODO); !l.isEmpty()) abre_archivos(l);
  }, !algo));
  auto* oe = boton(this, "ejemplo", "Cómo deben venir", {});
  connect(oe, &QPushButton::clicked, this, [oe] { ventana_ejemplo(oe, muestras_series()); });
  sh->addWidget(oe);
  t->agrega(su);
  if (algo) {
    t->seccion("Qué tiene y qué falta", p_.ruta.empty() ? qs(j["nombre"]) + ". Todavía no está guardado" : qs(j["nombre"]) + ". " + QDir::toNativeSeparators(QString::fromStdString(p_.ruta)));
    t->agrega(tarjetas_datos());
    auto* w = new QWidget;
    auto* h = new QHBoxLayout(w);
    h->setContentsMargins(0, 2, 0, 0);
    const bool ll = busca_serie(j, "lluvia") >= 0 || busca_serie(j, "maximos") >= 0;
    auto* b = boton(this, "calc", "Calcular todo con lo que hay", [this] { calcula_todo(); }, true);
    b->setEnabled(ll);
    h->addWidget(b);
    h->addWidget(menor(ll ? "Crecidas de diseño y caudales de cada día. Lo opcional que falte se calcula o se avisa." : "Hace falta al menos la lluvia."), 1);
    t->agrega(w);
    auto* r = new Rejilla(280, 4);
    if (j["estudios"].contains("crecidas")) r->agrega(tarjeta("crecida", "Crecidas de diseño", tCreG_, [this] { espacio(HCrecidas); }));
    if (j["estudios"].contains("caudales")) r->agrega(tarjeta("calibrar", "Caudales diarios", tCauG_, [this] { espacio(HCaudales); }));
    if (!j["resultados"].empty()) r->agrega(tarjeta("informe", j["resultados"].size() == 1 ? "1 resultado" : QString("%1 resultados").arg(j["resultados"].size()), "Con su informe", [this] { espacio(HInforme); }));
    if (r->vacia()) delete r;
    else t->seccion("Resultados"), t->agrega(r);
  }
  t->seccion(algo ? "También puede" : "Empezar");
  auto* r = new Rejilla(260, 4);
  if (!algo) {
    r->agrega(tarjeta("terreno", "Delimitar una cuenca", "Abra un GeoTIFF y haga clic en el río. La morfología sale sola.", [this] { abre_terreno_dialogo(); }));
    r->agrega(tarjeta("importar", "Cargar series", "Lluvia y temperatura. El caudal es opcional: se puede generar.", [this] { importa_dialogo(); }));
  }
  if (!j["cuencas"].empty()) r->agrega(tarjeta("lamina", "Láminas", "Planos A3 de la cuenca, listos para imprimir", [this] { espacio(HLaminas); }));
  r->agrega(tarjeta("metodos", "Todos los métodos", QString("%1 métodos con su ecuación, sus límites y su fuente").arg(Registro::uno().todos().size()), [this] { espacio(HMetodos); }));
  r->agrega(tarjeta("ejemplo", "Ejemplo: río Lurín", "Con caudal medido en Antapucro y todo calculado", [this] { ejemplo(); }));
  if (algo) r->agrega(tarjeta("ayuda", "Tutorial", "Un estudio completo, paso a paso, con datos reales", [this] { manual("tutorial-antapucro.html"); }));
  t->agrega(r);
  QStringList rs;
  for (auto& q : recientes_)
    if (QFileInfo::exists(q) && rs.size() < 6) rs << q;
  if (!rs.isEmpty()) {
    t->seccion("Proyectos recientes");
    auto* g = new Rejilla(280, 3);
    for (auto& q : rs)
      g->agrega(tarjeta("proyecto", QFileInfo(q).completeBaseName(), QDir::toNativeSeparators(QFileInfo(q).path()), [this, q] {
        if (deja_cerrar()) abre(q);
      }));
    t->agrega(g);
  }
  t->agrega(menor("Versión " + QString(VERSION) + ". Todo funciona sin internet, menos el mapa base."));
  t->fin();
}
void Ventana::pon_proyecto(Proyecto p) {
  while (!docs_.empty()) cierra_doc(docs_.size());
  tareas_->cancela_todo();
  turno_++;
  p_ = std::move(p);
  malla_.reset();
  relieve_.reset();
  flujo_.reset();
  cu_.clear();
  espera_punto_.reset();
  serie_ = -1;
  capasP_->clear();
  quita_tema();
  // Los formularios no guardan nada del proyecto de antes
  for (auto* e : {eC_["area"], eC_["tc"], eC_["nc"], eQ_["area"], eQ_["lat"], eQ_["q_medio"], eQ_["z"], eQ_["desde"], eQ_["hasta"]}) e->clear();
  for (auto* c : {cC_["lluvia"], cC_["caudales"], cQ_["lluvia"], cQ_["caudal"], cQ_["clima"]}) c->clear(), c->setProperty("habia", 0);
  mapa_->pon_espera({}, 0);
  mapa_->pon_terreno(nullptr);
  mapa_->pon_flujo(nullptr, nullptr);
  mapa_->pon_capas({});
  lCrs_->setText({});
  lPos_->clear();
  lEsc_->clear();
  refresca();
  refresca_mapa();
  refresca_capas();
  muestra_crecidas();
  muestra_caudales();
  sin_series();
  espacio(HInicio);
}
void Ventana::nuevo() {
  if (deja_cerrar()) pon_proyecto(Proyecto::nuevo("Proyecto sin nombre"));
}
void Ventana::abre_dialogo() {
  if (!deja_cerrar()) return;
  QString f = abre_archivo(this, "Abrir proyecto", F_PROYECTO);
  if (!f.isEmpty()) abre(f);
}
void Ventana::abre(const QString& r) {
  try {
    pon_proyecto(Proyecto::abre(ss(QDir::fromNativeSeparators(r))));
    reciente(r);
    anota("Proyecto abierto: " + r);
    std::string t = p_.terreno();
    if (!t.empty()) {
      espacio(HCuenca);
      refresca_morfologia();
      if (QFileInfo::exists(QString::fromStdString(t)))
        abre_terreno(QString::fromStdString(t));
      else
        QMessageBox::warning(this, "Falta el terreno",
                             "No se encuentra el terreno del proyecto:\n" + QDir::toNativeSeparators(QString::fromStdString(t)) +
                                 "\n\nLas medidas y los resultados se pueden ver. Para volver a ver el mapa, abra el terreno desde su lugar nuevo.");
    }
  } catch (const Error& e) {
    falla("No se pudo abrir el proyecto", e);
    recientes_.removeAll(r);
  }
}
void Ventana::guarda_en(const QString& r) {
  p_.guarda(ss(QDir::fromNativeSeparators(r)));
  reciente(r);
  refresca();
}
bool Ventana::guarda(bool como) {
  QString r = QString::fromStdString(p_.ruta);
  if (como || r.isEmpty()) {
    QString n = qs(p_.j["nombre"]);
    r = guarda_como(this, "Guardar proyecto", n + ".yks", F_PROYECTO);
    if (r.isEmpty()) return false;
    if (!r.endsWith(".yks", Qt::CaseInsensitive)) r += ".yks";
    if (n == "Proyecto sin nombre") p_.j["nombre"] = ss(QFileInfo(r).completeBaseName());
  }
  try {
    guarda_en(r);
    dice("Proyecto guardado", 4000);
    return true;
  } catch (const Error& e) {
    falla("No se pudo guardar", e);
    return false;
  }
}
bool Ventana::deja_cerrar() {
  if (!p_.cambiado) return true;
  auto r = QMessageBox::question(this, "Guardar cambios", "El proyecto «" + qs(p_.j["nombre"]) + "» tiene cambios sin guardar.",
                                 QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
  return r == QMessageBox::Discard || (r == QMessageBox::Save && guarda());
}
void Ventana::reciente(const QString& r) {
  QString a = QFileInfo(r).absoluteFilePath();
  recientes_.removeAll(a);
  recientes_.prepend(a);
  while (recientes_.size() > 10) recientes_.removeLast();
  QSettings().setValue("recientes", recientes_);
}
void Ventana::deshace(bool rehacer) {
  if (!(rehacer ? p_.rehace() : p_.deshace())) return;
  if (tema_.size()) quita_tema();
  refresca();
  rehace_cuencas();
  refresca_mapa();
  mapa_->encuadra("activa");
  muestra_crecidas();
  muestra_caudales();
  if (serie_ >= (int)p_.j["series"].size()) serie_ = -1;
  dice(rehacer ? "Hecho otra vez" : "Deshecho", 2500);
}
static const double NC_EJEMPLO = 83.9;  // el que halla estudio_crecidas con los datos del ejemplo; el recorrido lo comprueba
void Ventana::ejemplo() {
  if (!deja_cerrar()) return;
  const QString t = carpeta_datos() + "/lurin.tif";
  if (!QFileInfo::exists(t)) {
    QMessageBox::warning(this, "Ejemplo", "No se encuentra el terreno de ejemplo. Vuelva a instalar el programa.");
    return;
  }
  pon_proyecto(Proyecto::nuevo("Cuenca del río Lurín"));
  // Se calibra con cuatro años seguidos de caudal medido en Antapucro. Los de antes y los de después comprueban
  p_.j["conocido"]["periodo"] = {20180901, 20220831};
  // La lluvia media de la cuenca sirve para los caudales diarios. Para las crecidas hacen falta los máximos de un punto
  importa(carpeta_datos() + "/lurin-maximos.csv", false);
  if (!p_.j["series"].empty()) p_.j["series"][0]["nombre"] = "Lluvia máxima anual, parte alta";
  importa(carpeta_datos() + "/lurin-series.csv", false);
  for (auto& s : p_.j["series"])
    if (s["tipo"] == "lluvia" || s["tipo"] == "maximos") s["lectura"] = "fija";
  abre_terreno(t, [this] {
    auto nombra = [this](const char* n) {
      p_.cuenca(p_.activa())->operator[]("nombre_propio") = n;
      p_.activa_cuenca(p_.activa());  // la copia en uso lleva también el nombre
    };
    delimita_en(293475, 8642205, [this, nombra] {
      nombra("Río Lurín, hasta el mar");
      delimita_en(322905, 8669475, [this, nombra] {
        nombra("Río Lurín en Antapucro");
        comun("nc", NC_EJEMPLO, "calculado", "Hallado con los caudales máximos medidos en Antapucro en 10 años, para un periodo de 10 años", false);
        refresca();
        refresca_lista();
        refresca_resumen();
        refresca_mapa();
        mapa_->encuadra("cuencas");
        llena_formularios();
        cC_["lluvia"]->setCurrentIndex(std::max(0, cC_["lluvia"]->findData("0")));
        cQ_["objetivo"]->setCurrentIndex(std::max(0, cQ_["objetivo"]->findData("kge_raiz")));  // crecidas y estiaje a la vez
        pon_lectura();
        calcula_todo();
      });
    });
  });
}
void Ventana::refresca_informe() {
  QApplication::setOverrideCursor(Qt::WaitCursor);
  try {
    const int y = vistaInf_->verticalScrollBar()->value();
    vista_informe(p_, mapa_informe(), vistaInf_->document());
    vistaInf_->verticalScrollBar()->setValue(y);
  } catch (const Error& e) {
    vistaInf_->setPlainText(e.what());
  }
  QApplication::restoreOverrideCursor();
}
// El informe siempre va en claro, aunque la ventana esté en oscuro
QImage Ventana::mapa_informe() {
  if (!la_cuenca()) return {};
  const bool o = tema_oscuro();
  if (o) ys::pon_tema(false);
  const auto t = mapa_->tema();  // y con las altitudes, aunque en la ventana haya un mapa temático
  if (t) mapa_->pon_tema({});
  QImage m = mapa_->imagen(QSize(640, 430), 2);
  if (t) mapa_->pon_tema(t);
  if (o) ys::pon_tema(true);
  return m;
}
void Ventana::informe_dialogo(const QStringList& ids) {
  QString f = guarda_como(this, "Guardar informe", qs(p_.j["nombre"]) + ".pdf", F_INFORME);
  if (!f.isEmpty() && informe(f, ids)) QDesktopServices::openUrl(QUrl::fromLocalFile(f));
}
bool Ventana::informe(const QString& r, const QStringList& ids) {
  QApplication::setOverrideCursor(Qt::WaitCursor);
  try {
    escribe_informe(p_, ids, mapa_informe(), r);
    QApplication::restoreOverrideCursor();
    anota("Informe: " + r);
    dice("Informe guardado");
    return true;
  } catch (const Error& e) {
    QApplication::restoreOverrideCursor();
    falla("No se pudo hacer el informe", e);
    return false;
  }
}

// ---------- Varios
void Ventana::falla(const QString& t, const Error& e) {
  if (e.codigo == "cancelado") {
    dice("Detenido", 3000);
    return;
  }
  anota("Error: " + QString::fromStdString(e.what()));
  QMessageBox m(QMessageBox::Warning, "YakuSheds", "<b>" + t.toHtmlEscaped() + "</b>", QMessageBox::Ok, this);
  m.setInformativeText(e.what());
  m.exec();
}
void Ventana::anota(const QString& t) { registro_->appendPlainText(QTime::currentTime().toString("HH:mm:ss") + "  " + t); }
void Ventana::pon_tema_ventana(bool o) {
  ys::pon_tema(o);
  QSettings().setValue("oscuro", o);
  lMarca_->setPixmap(marca(o ? ":/simbolo-oscuro.svg" : ":/simbolo.svg", QSize(32, 28), devicePixelRatioF()));
  for (auto* b : findChildren<QAbstractButton*>())
    if (QString i = b->property("icono").toString(); !i.isEmpty()) b->setIcon(icono_de(i));
  for (auto* a : findChildren<QAction*>())
    if (QString i = a->property("icono").toString(); !i.isEmpty()) a->setIcon(icono_de(i));
  cinta_->retema();
  for (auto* k : cantos_) k->retema();
  izq_->setTabIcon(0, icono_de("explorador"));
  izq_->setTabIcon(1, icono_de("guia"));
  izq_->setTabIcon(2, icono_de("capas"));
  mapa_->retema();
  refresca();
  refresca_mapa();
  refresca_morfologia();
  refresca_capas();
  llena_catalogo();
  muestra_crecidas();
  muestra_caudales();
  if (serie_ >= 0) ver_serie(serie_);
  for (auto& d : docs_) {
    d->form->retema();
    if (d->vista->resultado().is_object()) {
      json r = d->vista->resultado();
      d->vista->pon(r, Registro::uno().ficha(ss(d->metodo)));
    } else
      d->vista->vacia(Registro::uno().ficha(ss(d->metodo)));
  }
  contexto();
}
void Ventana::acerca_de() {
  QDialog d(this);
  d.setWindowTitle("Acerca de YakuSheds");
  auto* v = new QVBoxLayout(&d);
  v->setContentsMargins(26, 22, 26, 16);
  auto* l = new QLabel;
  l->setPixmap(marca(tema_oscuro() ? ":/simbolo-oscuro.svg" : ":/simbolo.svg", QSize(80, 70), devicePixelRatioF()));
  v->addWidget(l);
  auto* t = new QLabel(
      QString("<p><b>YakuSheds</b>, versión %1</p><p>© 2026 Juan Pablo Sebastián Chavarría Castillo<br>Código libre, con licencia Apache 2.0. Se entrega sin garantía.<br>"
              "<a href='https://blocks37.github.io/yakusheds/'>blocks37.github.io/yakusheds</a></p><p>%2 métodos. GDAL %3, Qt "
              "%4.</p><p>Usa Qt (LGPL v3), GDAL, PROJ, SQLite, HDF5, netCDF, Expat, Boost,<br>JSON for Modern C++ y la letra STIX. "
              "Las licencias están en "
              "la carpeta del programa.</p><p>Ejemplo del río Lurín: terreno SRTM de NASA; clima y caudal de CAMELS-PE 2.0<br>"
              "(Llauca y otros, 2026, CC BY 4.0); lluvias máximas de PISCOp 3.0 (GPL 3.0). Detalle en datos/LEAME.txt.</p><p>Límites del Perú: INEI (2023 y 2025), por GeoGPS Perú. Son de referencia.<br>Países vecinos: Natural Earth.</p>")
          .arg(VERSION)
          .arg(Registro::uno().todos().size())
          .arg(QString::fromStdString(version_gdal()), qVersion()));
  t->setTextInteractionFlags(Qt::TextBrowserInteraction);
  t->setOpenExternalLinks(true);
  v->addWidget(t);
  auto* b = new QDialogButtonBox(QDialogButtonBox::Close);
  connect(b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  v->addWidget(b);
  d.exec();
}
void Ventana::manual(const QString& a) {
  QString d = carpeta_manuales();
  if (d.isEmpty() || !QFileInfo::exists(d + "/" + a)) {
    QMessageBox::information(this, "Manual", "No se encuentra el manual en la carpeta del programa.");
    return;
  }
  QDesktopServices::openUrl(QUrl::fromLocalFile(d + "/" + a));
}
void Ventana::busca() {
  QDialog d(this, Qt::Popup);
  d.setObjectName("fondo");
  d.resize(560, 380);
  auto* v = new QVBoxLayout(&d);
  auto* e = new QLineEdit;
  e->setPlaceholderText("Escriba el nombre de un método o de una orden");
  auto* l = new QListWidget;
  v->addWidget(e);
  v->addWidget(l);
  struct X {
    QString t;
    std::function<void()> f;
    QIcon i;
  };
  std::vector<X> x;
  for (auto& m : Registro::uno().todos()) {
    QString id = QString::fromStdString(m.ficha.id), g = QString::fromStdString(m.ficha.grupo);
    x.push_back({QString::fromStdString(m.ficha.nombre) + "   ·   " + g, [this, id] { metodo(id); }, icono_de(icono_grupo(g))});
  }
  for (auto& o : ord_) x.push_back({o.texto + "   ·   " + o.grupo, o.f, {}});
  auto llena = [&] {
    l->clear();
    QStringList p = sin_tildes(e->text()).split(' ', Qt::SkipEmptyParts);
    for (size_t i = 0; i < x.size(); i++) {
      QString t = sin_tildes(x[i].t);
      if (std::all_of(p.begin(), p.end(), [&](auto& q) { return t.contains(q); })) {
        auto* k = new QListWidgetItem(x[i].i, x[i].t);
        k->setData(Qt::UserRole, (int)i);
        l->addItem(k);
      }
    }
    l->setCurrentRow(0);
  };
  connect(e, &QLineEdit::textChanged, &d, llena);
  llena();
  std::function<void()> f;
  auto va = [&] {
    if (auto* i = l->currentItem()) {
      f = x[i->data(Qt::UserRole).toInt()].f;
      d.accept();
    }
  };
  connect(e, &QLineEdit::returnPressed, &d, va);
  connect(l, &QListWidget::itemClicked, &d, va);
  connect(l, &QListWidget::itemActivated, &d, va);
  struct F : QObject {
    QListWidget* l;
    bool eventFilter(QObject*, QEvent* ev) override {
      if (ev->type() == QEvent::KeyPress) {
        int k = static_cast<QKeyEvent*>(ev)->key();
        if (k == Qt::Key_Down || k == Qt::Key_Up) {
          l->setCurrentRow(std::clamp(l->currentRow() + (k == Qt::Key_Down ? 1 : -1), 0, l->count() - 1));
          return true;
        }
      }
      return false;
    }
  } fl;
  fl.l = l;
  e->installEventFilter(&fl);
  d.move(mapToGlobal(QPoint(width() / 2 - 280, 70)));
  e->setFocus();
  if (d.exec() == QDialog::Accepted && f) f();
}
void Ventana::orden(const QString& t) {
  salida_->appendPlainText("› " + t);
  QString c = t.section(' ', 0, 0).toLower(), id = t.section(' ', 1, 1), resto = t.section(' ', 2);
  auto dice = [this](const std::string& s) { salida_->appendPlainText(QString::fromStdString(s)); };
  try {
    if (c == "ayuda")
      dice(
          "lista [texto]            métodos disponibles\nficha <método>           datos que pide, límites y "
          "fuentes\nejemplo <método>         datos de ejemplo en JSON\ncalcula <método> [JSON]  calcula; sin JSON usa "
          "el ejemplo\nabrir <método>           abre el método en una pestaña\nlimpia");
    else if (c == "lista") {
      for (auto& m : Registro::uno().todos()) {
        QString l = QString::fromStdString(m.ficha.id + "   " + m.ficha.nombre);
        if (id.isEmpty() || l.contains(id, Qt::CaseInsensitive)) salida_->appendPlainText(l);
      }
    } else if (c == "ficha") {
      json f = Registro::uno().ficha(ss(id));
      dice(f["nombre"].get<std::string>() + "\n" + f["proposito"].get<std::string>());
      for (auto& e : f["entradas"])
        dice("  " + e["id"].get<std::string>() + ": " + e["nombre"].get<std::string>() +
             (e["unidad"] == "" ? "" : ", " + e["unidad"].get<std::string>()));
      for (auto& e : f["limites"]) dice("  Límite: " + e.get<std::string>());
    } else if (c == "ejemplo")
      dice(Registro::uno().ejemplo(ss(id)).dump());
    else if (c == "calcula") {
      json r =
          Registro::uno().ejecuta(ss(id), resto.isEmpty() ? Registro::uno().ejemplo(ss(id)) : json::parse(ss(resto)));
      for (auto& v : r["valores"])
        salida_->appendPlainText("  " + qs(v["nombre"]) + " = " + (v["v"].is_null() ? "–" : numero_es(v["v"], 7)) +
                                 " " + qs(v["unidad"]));
      for (auto& a : r["avisos"]) dice("  " + a["nivel"].get<std::string>() + ": " + a["texto"].get<std::string>());
    } else if (c == "abrir") {
      Registro::uno().busca(ss(id));
      metodo(id);
    } else if (c == "limpia")
      salida_->clear();
    else
      dice("No conozco esa orden. Escriba ayuda.");
  } catch (const json::exception&) {
    dice("Error: el JSON no se entiende.");
  } catch (const std::exception& e) {
    dice(std::string("Error: ") + e.what());
  }
}
void Ventana::distribucion(int k, const QString& n) {
  if (k < 3) {
    vista_lados(k == 0, k != 1);
    dAbajo_->setVisible(false);
    if (k == 0) partes_->setSizes({264, 880, 346});
    return;
  }
  if (k == 4) {
    bool ok;
    const QString t = QInputDialog::getText(this, "Guardar la distribución", "Nombre", QLineEdit::Normal, {}, &ok).trimmed().replace('/', '-');
    if (!ok || t.isEmpty()) return;
    QSettings().setValue("distribuciones/" + t, QVariantMap{{"partes", partes_->saveState()}, {"izq", izq_->isVisible()}, {"der", panelDer_->isVisible()}, {"abajo", dAbajo_->isVisible()}});
    dice("Distribución guardada. Está en Ver, Distribución.");
    return;
  }
  const QVariantMap m = QSettings().value("distribuciones/" + n).toMap();
  if (m.isEmpty()) return;
  vista_lados(m["izq"].toBool(), m["der"].toBool());
  dAbajo_->setVisible(m["abajo"].toBool());
  partes_->restoreState(m["partes"].toByteArray());
}
void Ventana::closeEvent(QCloseEvent* e) {
  if (!deja_cerrar()) {
    e->ignore();
    return;
  }
  cerrando_ = true;
  QSettings().setValue("geometria", saveGeometry());
  QSettings().setValue("partes", partes_->saveState());
  tareas_->cancela_todo();
  e->accept();
}
void Ventana::dragEnterEvent(QDragEnterEvent* e) {
  if (e->mimeData()->hasUrls()) e->acceptProposedAction();
}
void Ventana::dropEvent(QDropEvent* e) {
  QStringList f;
  for (auto& u : e->mimeData()->urls())
    if (u.isLocalFile()) f << u.toLocalFile();
  e->acceptProposedAction();
  // Se abre al terminar de soltar: un cuadro de diálogo aquí dejaría trabado al explorador de archivos
  if (!f.isEmpty()) QTimer::singleShot(0, this, [this, f] { abre_archivos(f); });
}
}  // namespace ys
