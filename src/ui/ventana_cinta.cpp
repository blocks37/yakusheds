// YakuSheds · Órdenes de la cinta, el menú Archivo y los atajos del teclado.
#include <QCheckBox>
#include <QActionGroup>
#include <QClipboard>
#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QInputDialog>
#include <QMenu>
#include <QPlainTextEdit>
#include <QSettings>
#include <QShortcut>
#include <QVBoxLayout>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDockWidget>
#include <QLineEdit>
#include <QTabWidget>
#include <QUrl>
#include "../visualization/mapa.h"
#include "../visualization/tema.h"
#include "../visualization/teselas.h"
#include "ajustes.h"
#include "cinta.h"
#include "formulario.h"
#include "hojas.h"
#include "laminas.h"
#include "tareas.h"
#include "ventana.h"
#include "vista_resultado.h"
namespace ys {
// Una orden con atajo: queda en la ventana aunque su botón no se vea, y el buscador la encuentra
QAction* Ventana::orden_(const QString& ic, const QString& t, const QString& g, std::function<void()> f, const QString& k) {
  auto* a = accion(this, ic, t, f, k.isEmpty() ? QKeySequence() : QKeySequence(k));
  addAction(a);
  ord_.push_back({QString(t).remove('&'), g, f});
  return a;
}
void Ventana::arma_cinta() {
  auto* caja = new QWidget;
  auto* v = new QVBoxLayout(caja);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(0);
  v->addWidget(barra_);
  auto* c = cinta_ = new Cinta;
  v->addWidget(c);
  setMenuWidget(caja);
  connect(c, &Cinta::cambia, this, &Ventana::espacio);

  // --- Menú Archivo
  auto* ar = new QMenu(this);
  ar->addAction(orden_("nuevo", "&Nuevo proyecto", "Archivo", [this] { nuevo(); }, "Ctrl+N"));
  ar->addAction(orden_("abrir", "&Abrir proyecto…", "Archivo", [this] { abre_dialogo(); }, "Ctrl+O"));
  auto* rec = ar->addMenu(icono_de("tiempo"), "Abrir &reciente");
  connect(rec, &QMenu::aboutToShow, this, [this, rec] {
    rec->clear();
    for (auto& r : recientes_)
      rec->addAction(QFileInfo(r).fileName() + "  –  " + QDir::toNativeSeparators(QFileInfo(r).path()), this, [this, r] {
        if (deja_cerrar()) abre(r);
      });
    if (recientes_.isEmpty()) rec->addAction("No hay proyectos recientes")->setEnabled(false);
  });
  ar->addAction(orden_("ejemplo", "Abrir el &ejemplo del río Lurín", "Archivo", [this] { ejemplo(); }));
  ar->addSeparator();
  ar->addAction(orden_("guardar", "&Guardar", "Archivo", [this] { guarda(); }, "Ctrl+S"));
  ar->addAction(orden_("guardar", "Guardar &como…", "Archivo", [this] { guarda(true); }, "Ctrl+Shift+S"));
  ar->addAction(orden_("proyecto", "Cambiar el &nombre del proyecto…", "Archivo", [this] {
    bool ok;
    QString n = QInputDialog::getText(this, "Nombre del proyecto", "Nombre", QLineEdit::Normal, qs(p_.j["nombre"]), &ok);
    if (ok && !n.trimmed().isEmpty()) {
      p_.recuerda();
      p_.j["nombre"] = ss(n.trimmed());
      p_.cambiado = true;
      refresca();
    }
  }));
  ar->addAction(orden_("historial", "&Historial del proyecto", "Archivo", [this] {
    QString t;
    for (auto& r : p_.j["registro"]) t += qs(r["fecha"]).replace('T', ' ') + "   " + qs(r["texto"]) + "\n";
    QDialog d(this);
    d.setWindowTitle("Historial del proyecto");
    d.resize(620, 420);
    auto* v = new QVBoxLayout(&d);
    auto* e = new QPlainTextEdit(t);
    e->setReadOnly(true);
    v->addWidget(e);
    auto* k = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(k, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    v->addWidget(k);
    d.exec();
  }));
  ar->addSeparator();
  ar->addAction(orden_("lamina", "&Láminas…", "Archivo", [this] { espacio(HLaminas); }, "Ctrl+M"));
  ar->addAction(orden_("informe", "&Informe…", "Archivo", [this] { espacio(HInforme); }, "Ctrl+P"));
  ar->addSeparator();
  ar->addAction(orden_("ayuda", "&Tutorial paso a paso", "Ayuda", [this] { manual("tutorial-antapucro.html"); }));
  ar->addAction(orden_("ayuda", "&Manual de la interfaz", "Ayuda", [this] { manual("manual-de-usuario.html"); }, "F1"));
  ar->addAction(orden_("fuentes", "G&uía científica", "Ayuda", [this] { manual("guia-cientifica.html"); }));
  ar->addAction(orden_("param", "Manual de man&tenimiento", "Ayuda", [this] { manual("manual-de-mantenimiento.html"); }));
  ar->addAction(orden_("casa", "Ac&erca de YakuSheds", "Ayuda", [this] { acerca_de(); }));
  ar->addSeparator();
  ar->addAction(orden_("", "&Salir", "Archivo", [this] { close(); }, "Ctrl+Q"));
  c->pon_archivo(ar);
  // --- Atajos sin menú
  orden_("deshacer", "Deshacer", "Edición", [this] { deshace(false); }, "Ctrl+Z");
  orden_("rehacer", "Rehacer", "Edición", [this] { deshace(true); }, "Ctrl+Y");
  orden_("copiar", "Copiar los valores del resultado", "Edición", [this] {
    if (auto* d = doc()) d->vista->copia();
  }, "Ctrl+Shift+C");
  orden_("buscar", "Buscar una orden o un método", "Ayuda", [this] { busca(); }, "Ctrl+K");
  orden_("calc", "Calcular", "Cálculo", [this] { calcula(); }, "F5");
  orden_("parar", "Detener los cálculos", "Cálculo", [this] { tareas_->cancela_todo(); }, "Ctrl+.");
  orden_("", "Consola", "Ver", [this] {
    dAbajo_->show();
    abajo_->setCurrentIndex(1);
    consola_->setFocus();
  }, "Ctrl+J");
  orden_("", "Esconder o mostrar los botones de la cinta", "Ver", [this] { cinta_->pliega(!cinta_->plegada()); }, "Ctrl+F1");
  orden_("panel_izq", "Panel izquierdo", "Ver", [this] { vista_lados(!izq_->isVisible(), -1); }, "Ctrl+B");
  orden_("panel_aba", "Registro y consola", "Ver", [this] { dAbajo_->setVisible(!dAbajo_->isVisible()); }, "Ctrl+L");
  static const char* H[] = {"Inicio", "Cuenca", "Series", "Crecidas", "Caudales", "Balance", "Métodos", "Láminas", "Informe"};
  for (int i = 0; i < 9; i++) orden_("", QString("Ir a %1").arg(H[i]), "Cinta", [this, i] { espacio(i); }, QString("Ctrl+%1").arg(i + 1));

  // --- Piezas que se repiten
  auto metodos = [this](QMenu* m, const QStringList& ids) {
    for (auto& id : ids) {
      if (id.isEmpty()) {
        m->addSeparator();
        continue;
      }
      const Ficha& f = Registro::uno().busca(ss(id)).ficha;
      auto* a = m->addAction(QString::fromStdString(f.nombre), this, [this, id] { metodo(id); });
      a->setToolTip(QString::fromStdString(f.proposito));
    }
    m->setToolTipsVisible(true);
  };
  auto lista = [&](const QString& ic, const QString& t, const QString& ay, const QStringList& ids) {
    auto* o = c->grande(ic, t, ay, {});
    auto* m = new QMenu(o);
    metodos(m, ids);
    c->menu(o, m);
    return o;
  };
  auto listac = [&](const QString& ic, const QString& t, const QString& ay, const QStringList& ids) {
    auto* o = c->chico(ic, t, ay, {});
    auto* m = new QMenu(o);
    metodos(m, ids);
    c->menu(o, m);
    return o;
  };
  auto pagina_ = [this](Orden* o, int p) {
    o->setProperty("pag", p);
    oPag_ << o;
    return o;
  };
  auto calculo = [&] {
    c->grupo("Cálculo");
    oCalc_ << c->grande("calcular", "Calcular", "Calcular con los datos de la derecha (F5)", [this] { calcula(); });
    oParar_ << c->chico("parar", "Detener", "Detener los cálculos en curso (Ctrl+.)", [this] { tareas_->cancela_todo(); });
    c->chico("ejemplo", "Datos de ejemplo", "Llenar el método abierto con los datos de su ejemplo", [this] {
      if (auto* d = doc())
        d->form->pon(Registro::uno().ejemplo(ss(d->metodo)));
      else
        ventana_ejemplo(cinta_, muestras_series());
    });
    c->chico("incertidumbre", "¿Cuánto puede variar?", "Repetir el cálculo con cada dato movido dentro de su duda", [this] { varia(); });
    c->grupo("Figuras");
    oFig_[0] << c->chico("cuadricula", "Todas", "Ver todas las figuras", [this] { figuras(0); }, true);
    oFig_[1] << c->chico("una", "Una", "Ver una figura en grande, con sus datos", [this] { figuras(1); }, true);
    oFig_[2] << c->chico("dos", "Dos", "Ver dos figuras lado a lado", [this] { figuras(2); }, true);
    c->grupo("Consultar");
    oLado_[Valores] << c->grande("tabla", "Resultados", "Todos los valores de esta página", [this] { lado(Valores); }, true);
    oLado_[Pasos] << c->chico("paso", "Paso a paso", "Las ecuaciones con sus números", [this] { lado(Pasos); }, true);
    oLado_[Fuentes] << c->chico("fuentes", "Método y fuentes", "Qué supone, sus límites y de dónde sale", [this] { lado(Fuentes); }, true);
    c->chico("excel", "Tablas", "Las tablas completas, para copiarlas a Excel", [this] {
      if (auto* h = hojas()) h->hoja_tablas();
    });
  };

  // --- Inicio
  c->hoja("Inicio");
  c->grupo("Proyecto");
  c->grande("nuevo", "Nuevo", "Empezar un proyecto vacío (Ctrl+N)", [this] { nuevo(); });
  c->grande("abrir", "Abrir", "Abrir un proyecto guardado (Ctrl+O)", [this] { abre_dialogo(); });
  c->grande("guardar", "Guardar", "Guardar el proyecto (Ctrl+S)", [this] { guarda(); });
  c->grupo("Empezar");
  c->grande("terreno", "Abrir terreno", "Un GeoTIFF con las alturas (Ctrl+T)", [this] { abre_terreno_dialogo(); });
  c->grande("importar", "Importar series", "Lluvia, temperatura y lo que tenga, de CSV o Excel (Ctrl+I)", [this] { importa_dialogo(); });
  c->grande("ejemplo", "Ver el ejemplo", "La cuenca del río Lurín: terreno, 45 años de lluvia, caudal medido y el estudio completo", [this] { ejemplo(); });
  c->grupo("Ayuda");
  auto* oe = c->chico("datos", "Cómo deben venir los datos", "Ejemplos de archivos de series", {});
  connect(oe, &QToolButton::clicked, this, [this, oe] { ventana_ejemplo(oe, muestras_series()); });
  c->chico("ayuda", "Manual de la interfaz", "Qué hace cada botón y qué significa cada dato (F1)", [this] { manual("manual-de-usuario.html"); });
  c->chico("buscar", "Buscar una orden o un método", "Ctrl+K", [this] { busca(); });

  // --- Cuenca
  auto herr = [&](Orden* o, int m) { bModo_.push_back({m, o}); };
  auto capa = [&](const char* ic, const char* t, const char* ay, const char* id) {
    auto* o = c->chico(ic, t, ay, {}, true);
    o->setChecked(mapa_->ve(id));
    connect(o, &QToolButton::clicked, this, [this, id = QString(id)](bool s) { pon_ver(id, s); });
    bVer_[id] << o;
  };
  auto vista = [&](Orden* o, int i) { bVista_.push_back({i, o}); };
  c->hoja("Cuenca");
  c->grupo("Terreno");
  c->grande("terreno", "Abrir terreno", "Un GeoTIFF con las alturas (Ctrl+T)", [this] { abre_terreno_dialogo(); });
  c->grupo("Delimitar");
  herr(c->grande("salida", "Punto de salida", "Haga clic en el río donde termina la cuenca (Ctrl+D)", [this] { mapa_->modo() == Mapa::Salida ? modo_mapa(Mapa::Mover) : marca_salida(); }, true), Mapa::Salida);
  c->chico("coordenadas", "Por coordenadas…", "Escribir las coordenadas de la salida", [this] { escribe_salida(); });
  c->chico("tabla", "Varios puntos…", "Delimitar y calcular muchos puntos de una vez: cruces, tomas o estaciones", [this] { ve_puntos(); });
  c->chico("red", "Detalle de los ríos…", "Área desde la que se dibuja un río", [this] { pide_umbral(); });
  c->chico("subcuencas", "Subcuencas", "Dividir la cuenca en sus tributarios", [this] { tema("subcuencas"); });
  c->grupo("Analizar");
  vista(c->grande("morfologia", "Morfología", "Forma, relieve, cauce, red y tiempos", [this] { espacio(HCuenca), vista_mapa(vista_ == 1 ? 0 : 1); }, true), 1);
  herr(c->chico("perfil", "Perfil trazado", "Perfil del terreno por donde usted trace", [this] { modo_mapa(mapa_->modo() == Mapa::Perfil ? Mapa::Mover : Mapa::Perfil); }, true), Mapa::Perfil);
  herr(c->chico("medir", "Medir", "Distancias y áreas", [this] { modo_mapa(mapa_->modo() == Mapa::Medir ? Mapa::Mover : Mapa::Medir); }, true), Mapa::Medir);
  c->chico("raster", "Promedio de un ráster…", "Media de otro ráster dentro de la cuenca", [this] { promedio_raster(); });
  auto* mt = c->grande("isocronas", "Mapas temáticos", "Pendientes, isócronas, subcuencas, factor LS y otros", {});
  {
    auto* m = new QMenu(mt);
    QString g;
    for (auto& q : productos()) {
      if (g != QString::fromStdString(q.grupo)) m->addSection(g = QString::fromStdString(q.grupo));
      m->addAction(QString::fromStdString(q.nombre), this, [this, id = QString::fromStdString(q.id)] { tema(id); })->setToolTip(QString::fromStdString(q.que));
    }
    m->addSeparator();
    m->addAction(icono_de("interpola"), "Interpolar estaciones…", this, [this] { interpola(); });
    c->menu(mt, m);
  }
  c->grupo("Fondo");
  capa("terreno", "Altitud", "Colores según la altura", "altitud");
  capa("raster", "Relieve", "Sombras del relieve", "sombra");
  capa("curvas", "Curvas de nivel", "Curvas con su cota", "curvas");
  auto* mb = c->grande("globo", "Mapa base", "Calles, relieve o imagen satelital debajo del terreno", {});
  {
    auto* m = new QMenu(mb);
    auto* g = new QActionGroup(m);
    auto base = [this, m, g](const QString& id, const QString& n) {
      auto* a = m->addAction(n, this, [this, id] {
        mapa_->pon_base(id);
        QSettings().setValue("base", id);
        if (!id.isEmpty()) dice("El mapa base se baja de internet y queda guardado para usarlo después sin conexión.");
        refresca_3d();
      });
      a->setCheckable(true);
      g->addAction(a);
      if (id == QSettings().value("base").toString()) a->setChecked(true);
    };
    base("", "Sin mapa base");
    for (auto& f : fuentes_base()) base(f.id, f.nombre);
    m->addSeparator();
    m->addAction("Otra dirección de teselas…", this, [this] {
      bool ok;
      QString u = QInputDialog::getText(this, "Mapa base propio", "Dirección con {z}, {x} y {y}. Use solo servicios que le den permiso.", QLineEdit::Normal, QSettings().value("base_propia").toString(), &ok);
      if (!ok) return;
      QSettings().setValue("base_propia", u.trimmed());
      mapa_->pon_base(u.trimmed().isEmpty() ? "" : "propia");
    });
    c->menu(mb, m);
  }
  c->grupo("Vista");
  vista(c->grande("cubo", "En 3D", "El relieve en tres dimensiones (Ctrl+3, D)", [this] { espacio(HCuenca), vista_mapa(vista_ == 2 ? 0 : 2); }, true), 2);
  c->chico("cuenca", "Ver la cuenca", "Encuadrar la cuenca", [this] { espacio(HCuenca), vista_mapa(0), mapa_->encuadra("activa"); });
  c->chico("zona", "Ver todo", "Encuadrar todo el terreno", [this] { espacio(HCuenca), vista_mapa(0), mapa_->encuadra("todo"); });
  auto* oa = c->chico("gota", "Agua en movimiento", "Ver correr el agua por los ríos", {}, true);
  connect(oa, &QToolButton::clicked, this, &Ventana::agua);
  bAgua_ << oa;
  c->grupo("Seguir");
  c->chico("exportar", "Exportar la cuenca…", "GeoPackage, SHP, GeoJSON, KML o KMZ", [this] { exporta_cuenca_d(); });
  c->chico("crecida", "Crecidas de diseño", "Con el área y el tiempo de esta cuenca", [this] { espacio(HCrecidas); });
  c->chico("lamina", "Láminas", "Planos listos para imprimir", [this] { espacio(HLaminas); });

  // --- Series
  c->hoja("Series");
  c->grupo("Datos");
  c->grande("importar", "Importar series", "Uno o varios archivos CSV o Excel con la fecha y sus columnas (Ctrl+I)", [this] { importa_dialogo(); });
  auto* ej = c->grande("ejemplo", "Ejemplo de archivo", "Cómo deben venir sus datos", {});
  connect(ej, &QToolButton::clicked, this, [this, ej] { ventana_ejemplo(ej, muestras_series()); });
  c->chico("pegar", "Pegar máximos anuales", "Desde Excel: año y lluvia", [this] { pega_maximos(); });
  c->chico("interpola", "Estaciones…", "Escribir estaciones, verlas en el mapa e interpolarlas en la cuenca", [this] { interpola(); });
  auto* fo = c->chico("globo", "Mis fuentes", "Las páginas de donde usted baja sus datos. Agregue las suyas con su enlace", {});
  c->menu(fo, menu_fuentes());
  c->chico("raster", "Serie de un NetCDF…", "Media de la cuenca en cada fecha, por ejemplo de PISCO", [this] { promedio_raster(); });
  c->chico("editar", "Corregir un dato…", "Con su motivo. Queda escrito qué había antes", [this] { corrige(serie_); });
  listac("caudal", "Aforos", "Correntómetro, flotador, trazador y curva de gasto", {"hid.aforo", "hid.flotador", "hid.trazador", "", "hid.curva_gasto"});
  c->grupo("Revisar");
  listac("relleno", "Completar", "Rellenar los días sin dato", {"met.relleno", "met.faltantes", "", "met.anual"});
  listac("comparar", "Consistencia", "Saltos y cambios que no son del clima", {"met.homogeneidad", "met.doble_masa", "est.cambio", "", "mod.control"});
  listac("calibrar", "Tendencia", "Cambios a lo largo de los años", {"est.tendencia", "est.descriptiva", "est.histograma", "est.intervalos", "", "est.regresion", "est.multiple", "mod.ecuacion"});
  c->grupo("Lluvia y frecuencia");
  lista("lluvia", "Lluvia de la cuenca", "Media, polígonos, gradiente, máximos, satélite y clima futuro", {"met.lluvia_media", "met.thiessen", "met.gradiente", "met.mensual", "met.maximos", "", "met.satelite", "met.sesgo", "met.cambio_climatico"});
  lista("frecuencia", "Frecuencia", "Distribuciones y periodos de retorno", {"est.frecuencia", "est.ajuste", "est.posicion", "est.conocidos", "", "est.pot", "est.regional", "est.no_estacionario", "est.copula", "", "est.riesgo"});
  lista("idf", "IDF y tormenta", "Intensidades y hietogramas", {"met.pluviograma", "met.idf_pluviografo", "met.altura_area", "", "met.idf_ajuste", "met.idf", "met.leer_idf", "", "met.tormenta"});
  lista("duracion", "Caudales", "Duración, recesión, caudal base y pronóstico", {"hid.duracion", "est.persistencia", "hid.recesion", "hid.caudal_base", "", "est.pronostico", "est.sinteticas"});
  calculo();

  // --- Crecidas
  c->hoja("Crecidas");
  c->grupo("Estudio");
  pagina_(c->grande("crecida", "Crecidas de diseño", "De la lluvia al hidrograma, de una vez", [this] { pagina(Crecidas); }, true), Crecidas);
  c->grupo("Por partes");
  lista("tiempo", "Tiempo de concentración", "Diez fórmulas con sus límites, y por recorridos", {"hid.tc", "hid.tc_recorridos", "", "hid.pendiente_cuenca"});
  lista("suelo", "Lluvia que escurre", "Lo que infiltra y lo que corre", {"hid.numero_curva", "hid.horton", "hid.green_ampt", "hid.infiltracion_simple", "hid.holtan", "hid.inicial_constante", "", "hid.indice_phi", "hid.indice_w", "hid.horton_ajuste", "", "hid.intercepcion", "hid.depresiones", "hid.percolacion"});
  lista("tormenta", "Hidrogramas", "Unitarios, ModClark y convolución", {"hid.crecida", "", "hid.hu_scs", "hid.hu_snyder", "hid.hu_clark", "hid.hu_nash", "hid.modclark", "hid.convolucion", "", "hid.separar", "hid.hu_medido", "hid.curva_s"});
  lista("caudal", "Caudal máximo", "Racional, Témez, Mac Math, Creager y Fuller", {"hid.racional", "hid.temez", "hid.mac_math", "hid.creager", "hid.fuller"});
  lista("transito", "Tránsito", "Por el cauce o por un embalse", {"hid.manning", "", "hid.muskingum", "hid.muskingum_calibrar", "hid.muskingum_cunge", "hid.onda", "", "hid.embalse", "hid.curva_embalse", "hid.cota_volumen"});
  calculo();

  // --- Caudales
  c->hoja("Caudales");
  c->grupo("Estudio");
  pagina_(c->grande("calibrar", "Caudales diarios", "Calibrar modelos con el caudal medido, o generar el caudal si no hay estación", [this] { pagina(Caudales); }, true), Caudales);
  c->grupo("Modelos");
  lista("modelo", "Simular", "Con parámetros que usted conoce", {"mod.gr4j", "mod.gr5j", "mod.gr6j", "mod.hbv", "mod.sacramento", "mod.topmodel", "mod.tanque", "", "mod.semidistribuido", "", "mod.propio"});
  lista("comparar", "Calibrar uno", "Con todas sus opciones", {"mod.gr4j_calibrar", "mod.gr5j_calibrar", "mod.gr6j_calibrar", "mod.hbv_calibrar", "mod.sacramento_calibrar", "mod.topmodel_calibrar", "mod.tanque_calibrar", "", "mod.comparar", "mod.varios_objetivos"});
  lista("caudal", "Sin aforos y mensuales", "Generar caudales desde la lluvia, y modelos de paso mensual", {"mod.sin_aforo", "mod.lutz_scholz", "hid.vecinas", "hid.traslado", "", "mod.gr2m", "mod.temez", "", "mod.gr2m_ajustar", "mod.temez_ajustar"});
  c->grupo("Confianza");
  c->grande("incertidumbre", "Incertidumbre", "Banda de caudales con GLUE", [this] { metodo("mod.glue"); });
  c->grande("sensibilidad", "Sensibilidad", "Qué parámetro pesa más", [this] { metodo("mod.sensibilidad"); });
  c->chico("param", "Mi fórmula", "Cuánto puede variar el resultado de una fórmula suya", [this] { metodo("mod.formula"); });
  c->chico("comparar", "Medido contra simulado", "NSE, KGE, sesgo y otros", [this] { metodo("est.desempeno"); });
  c->chico("duracion", "Curva de duración", "Caudal que se supera cada parte del tiempo", [this] { metodo("hid.duracion"); });
  c->chico("caudal", "Caudal base", "Separar lo que viene del acuífero", [this] { metodo("hid.caudal_base"); });
  calculo();

  // --- Balance
  c->hoja("Balance");
  c->grupo("Agua en la cuenca");
  lista("etp", "Evapo- transpiración", "ETo, ETP y agua de los cultivos", {"met.eto_diaria", "met.eto_mensual", "met.eto_horaria", "met.oudin", "met.blaney_criddle", "", "met.cultivo", "met.evaporacion", "met.etr_anual"});
  lista("balance", "Balance hídrico", "De la cuenca y del suelo", {"hid.balance_cuenca", "met.balance_suelo", "", "sub.recarga_balance"});
  lista("sequia", "Sequías", "SPI, SPEI, RDI, SDI, SSI, Palmer, y su relación con el río y con El Niño", {"met.sequia", "met.pdsi", "", "met.sequia_rio", "met.el_nino"});
  lista("nieve", "Nieve y altura", "Nieve, glaciares, bofedales y qochas", {"hid.nieve", "hid.nieve_energia", "hid.glaciar", "", "hid.bofedal", "hid.qocha"});
  c->grupo("Gestión");
  lista("demanda", "Oferta y demanda", "Cuánta hay, cuánta se pide y el riego", {"hid.oferta_demanda", "hid.caudal_ecologico", "hid.duracion", "", "met.riego", "met.agua_util"});
  lista("embalse", "Reservorios", "Operación, volumen necesario, curva y colmatación", {"hid.reservorio", "est.sinteticas", "", "hid.curva_embalse", "hid.cota_volumen", "hid.colmatacion"});
  c->grande("embalse", "Embalse en el terreno", "Espejo de agua y volumen con una presa en la salida de la cuenca", [this] { tema("embalse"); });
  lista("sedimento", "Sedimentos", "Erosión, transporte y colmatación", {"hid.rusle", "hid.musle", "hid.gasto_solido", "hid.arrastre", "hid.colmatacion"});
  lista("pozo", "Agua subterránea", "Flujo, pozos, recarga y río", {"sub.darcy", "sub.thiem", "sub.theis", "sub.bombeo", "sub.recuperacion", "", "sub.recarga", "sub.recarga_balance", "sub.rio"});
  calculo();

  // --- Métodos
  c->hoja("Métodos");
  c->grupo("Catálogo");
  pagina_(c->grande("metodos", "Todos los métodos", "La lista completa, con buscador", [this] {
    gruposC_.clear();
    pagina(Catalogo);
  }, true), Catalogo);
  c->chico("buscar", "Buscar…", "Ctrl+K", [this] { busca(); });
  c->chico("comparar", "Comparar resultados", "Dos o más resultados guardados, lado a lado", [this] { compara(); });
  c->chico("param", "Consola", "Los mismos métodos, escritos (Ctrl+J)", [this] {
    dAbajo_->show();
    abajo_->setCurrentIndex(1);
    consola_->setFocus();
  });
  calculo();

  // --- Láminas
  c->hoja("Láminas");
  c->grupo("Lámina");
  pagina_(c->grande("lamina", "Armar láminas", "Elegir, llenar el cajetín y ver cómo queda", [this] { pagina(PLaminas); }, true), PLaminas);
  c->grupo("Guardar");
  c->grande("pdf", "Un solo PDF", "Las láminas marcadas, en un PDF", [this] { laminas_->pide(true); });
  c->grande("subcuencas", "Una hoja por subcuenca", "Un PDF con la cuenca y una hoja de cada subcuenca, con sus medidas", [this] { atlas(); });
  c->grande("imagen", "Imágenes PNG", "Una imagen por lámina, a 300 puntos por pulgada", [this] { laminas_->pide(false); });
  c->grupo("Cajetín");
  c->grande("membrete", "Empresa y logo", "Lo que va en el cajetín de cada lámina", [this] { laminas_->cajetin(); });
  c->chico("zona", "Límites políticos", "Departamento, provincia y distrito donde está la cuenca", [this] { laminas_->ubicacion(); });
  c->grupo("Capas");
  c->chico("capas", "Agregar una capa…", "SHP, GeoPackage, GeoJSON, KML o KMZ", [this] { agrega_capa_dialogo(); });
  c->chico("exportar", "Exportar el mapa temático…", "A GeoTIFF", [this] { exporta_tema(); });

  // --- Informe
  c->hoja("Informe");
  c->grupo("Informe");
  pagina_(c->grande("informe", "Ver el informe", "Cómo queda, antes de guardarlo", [this] { pagina(PInforme); }, true), PInforme);
  auto guarda_ = [this](const QString& x) {
    return [this, x] {
      const QString f = guarda_como(this, "Guardar informe", qs(p_.j["nombre"]) + "." + x, x == "pdf" ? "PDF (*.pdf)" : x == "docx" ? "Word (*.docx)" : "Página web (*.html)");
      if (!f.isEmpty() && informe(f)) QDesktopServices::openUrl(QUrl::fromLocalFile(f));
    };
  };
  c->grande("pdf", "PDF", "Guardar en PDF", guarda_("pdf"));
  c->grande("word", "Word", "Guardar en Word, para seguir editándolo", guarda_("docx"));
  c->chico("globo", "Página web", "Guardar en HTML", guarda_("html"));
  c->chico("membrete", "Empresa y responsable", "Lo que va en la portada", [this] { espacio(HLaminas), laminas_->cajetin(); });
  c->grupo("Resultados");
  pagina_(c->grande("tabla", "Resultados guardados", "Todo lo calculado en este proyecto", [this] { pagina(Guardados); }, true), Guardados);
  c->grande("excel", "Todo a Excel", "Valores y tablas de cada resultado, en un libro", [this] { exporta_excel(); });
  c->grande("exportar", "Paquete del estudio", "Un zip con el informe, los datos, las figuras y lo necesario para repetir los cálculos", [this] { paquete(); });
  c->chico("comparar", "Comparar", "Los que marque en la lista", [this] { compara(); });

  // --- Ver
  c->hoja("Ver");
  c->grupo("Aspecto");
  c->grande("tema", "Claro u oscuro", "Cambiar el tema", [this] { pon_tema_ventana(!tema_oscuro()); });
  c->grupo("Paneles");
  c->chico("panel_izq", "Explorador, guía y capas", "Ctrl+B", [this] { vista_lados(!izq_->isVisible(), -1); });
  c->chico("panel_der", "Datos y consulta", "", [this] { vista_lados(-1, !panelDer_->isVisible()); });
  c->chico("panel_aba", "Registro y consola", "Ctrl+L", [this] { dAbajo_->setVisible(!dAbajo_->isVisible()); });
  auto* dm = new QMenu(this);
  connect(dm, &QMenu::aboutToShow, this, [this, dm] {
    dm->clear();
    dm->addAction("Todo a la vista", this, [this] { distribucion(0); });
    dm->addAction("Solo el centro", this, [this] { distribucion(1); });
    dm->addAction("Centro y datos", this, [this] { distribucion(2); });
    QSettings s;
    s.beginGroup("distribuciones");
    const QStringList l = s.childKeys();
    if (!l.isEmpty()) dm->addSeparator();
    for (auto& n : l) dm->addAction(n, this, [this, n] { distribucion(3, n); });
    dm->addSeparator();
    dm->addAction(icono_de("guardar"), "Guardar la de ahora…", this, [this] { distribucion(4); });
    if (!l.isEmpty()) {
      auto* q = dm->addMenu("Quitar");
      for (auto& n : l) q->addAction(n, this, [n] { QSettings().remove("distribuciones/" + n); });
    }
  });
  auto* db = c->grande("dos", "Distribución", "Paneles que se ven y su ancho", {});
  db->setMenu(dm);
  db->setPopupMode(QToolButton::InstantPopup);
  c->grupo("Programa");
  c->chico("fuentes", "Guía científica", "De dónde sale cada método", [this] { manual("guia-cientifica.html"); });
  c->chico("param", "Manual de mantenimiento", "Para quien cambie el programa", [this] { manual("manual-de-mantenimiento.html"); });
  c->chico("casa", "Acerca de YakuSheds", "", [this] { acerca_de(); });

  // --- Otras órdenes que solo tienen atajo o van en el buscador
  orden_("terreno", "Abrir un terreno", "Cuenca", [this] { abre_terreno_dialogo(); }, "Ctrl+T");
  orden_("salida", "Marcar la salida de una cuenca", "Cuenca", [this] { marca_salida(); }, "Ctrl+D");
  orden_("coordenadas", "Escribir las coordenadas de la salida", "Cuenca", [this] { escribe_salida(); });
  orden_("tabla", "Delimitar varios puntos de una vez", "Cuenca", [this] { puntos(); });
  orden_("editar", "Corregir un dato de la serie", "Series", [this] { corrige(serie_); });
  orden_("subcuencas", "Una hoja por subcuenca", "Láminas", [this] { atlas(); });
  orden_("exportar", "Paquete del estudio para repetirlo", "Informe", [this] { paquete(); });
  orden_("red", "Área mínima para dibujar un río", "Cuenca", [this] { pide_umbral(); });
  orden_("cubo", "Ver en 3D", "Cuenca", [this] { espacio(HCuenca), vista_mapa(2); }, "Ctrl+3, D");
  orden_("morfologia", "Ver la morfología", "Cuenca", [this] { espacio(HCuenca), vista_mapa(1); });
  orden_("exportar", "Exportar la cuenca", "Cuenca", [this] { exporta_cuenca_d(); });
  orden_("importar", "Importar series", "Series", [this] { importa_dialogo(); }, "Ctrl+I");
  orden_("interpola", "Estaciones: verlas e interpolarlas", "Series", [this] { interpola(); });
  orden_("zona", "Límites políticos en el mapa", "Cuenca", [this] { kLim_->toggle(); });
  orden_("coordenadas", "Sistema de coordenadas", "Cuenca", [this] { sistema_dialogo(); });
  orden_("calcular", "Calcular todo con lo que hay", "Estudios", [this] { calcula_todo(); });
  orden_("caudal", "Generar el caudal sin estación de aforo", "Estudios", [this] { espacio(HCaudales); });
  orden_("serie", "Usar el caudal simulado como serie", "Estudios", [this] { usa_caudal(); });
  orden_("globo", "Mis fuentes: agregar o cambiar", "Series", [this] { fuentes_dialogo(); });
  orden_("pegar", "Pegar máximos anuales", "Series", [this] { pega_maximos(); });
  orden_("capas", "Agregar una capa propia", "Capas", [this] { agrega_capa_dialogo(); });
  orden_("incertidumbre", "¿Cuánto puede variar este resultado?", "Cálculo", [this] { varia(); });
  orden_("excel", "Exportar todo a Excel", "Informe", [this] { exporta_excel(); });
  orden_("tema", "Tema claro u oscuro", "Ver", [this] { pon_tema_ventana(!tema_oscuro()); });
  for (auto& q : productos())
    orden_("", "Mapa: " + QString::fromStdString(q.nombre), "Mapas temáticos", [this, id = QString::fromStdString(q.id)] { tema(id); });
}
}  // namespace ys
