// YakuSheds · Ventana principal. Arriba la cinta de órdenes; a la izquierda el explorador, la guía y las capas; en el
// centro la página; a la derecha sus datos y lo que se puede consultar de ella. Está repartida en varios archivos:
// ventana.cpp (armazón y proyecto), ventana_cinta.cpp (órdenes), ventana_mapa.cpp (terreno, cuencas, mapas y 3D) y
// ventana_datos.cpp (series y estudios).
#pragma once
#include <QLineEdit>
#include <QMainWindow>
#include <QMap>
#include <QPointer>
#include <QTimer>
#include <memory>
#include <optional>
#include "../geospatial/productos.h"
#include "../geospatial/terreno.h"
#include "../projects/proyecto.h"
#include "../visualization/pintor.h"
class QAbstractButton;
class QButtonGroup;
class QCheckBox;
class QComboBox;
class QDockWidget;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QMenu;
class QPlainTextEdit;
class QPushButton;
class QSlider;
class QSplitter;
class QStackedWidget;
class QTabWidget;
class QTextBrowser;
class QTableWidget;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;
class QVBoxLayout;
namespace ys {
class Acordeon;
class Canto;
class Cinta;
class Formulario;
class Grafica;
class Guia;
class Hojas;
class Laminas;
class Mapa;
class Orden;
class PanelFuentes;
class PanelPasos;
class PanelValores;
class Segmentos;
struct Apunte;
class Tablero;
class Tareas;
class Vista3D;
class VistaResultado;
struct DocMetodo {
  QString metodo, guardado;  // guardado: número del resultado en el proyecto
  Formulario* form;
  VistaResultado* vista;
  QWidget *panel, *pagina;
  json entradas;
  QPushButton *calcular, *copia;
};
class Ventana : public QMainWindow {
  Q_OBJECT
 public:
  enum Pagina { Inicio, Catalogo, PMapa, Guardados, Series, Crecidas, Caudales, PLaminas, PInforme };
  enum Hoja { HInicio, HCuenca, HSeries, HCrecidas, HCaudales, HBalance, HMetodos, HLaminas, HInforme, HVer };  // las de la cinta
  enum Lado { Datos, Valores, Pasos, Fuentes, Avisos };                                                          // lo que se consulta a la derecha
  Ventana();
  ~Ventana() override;
  // Lo que usan los menús, el recorrido de prueba y quien abra el programa con un archivo
  void abre(const QString& ruta);
  void abre_terreno(const QString& ruta, std::function<void()> luego = {});
  void espacio(int i);
  void pagina(int p);
  void metodo(const QString& id, const json& datos = nullptr);
  void calcula();
  void delimita_en(double x, double y, std::function<void()> luego = {});
  void vista_mapa(int i);  // 0 planta, 1 morfología, 2 en 3D
  void lado(int i);        // qué se ve a la derecha
  void figuras(int modo);  // 0 todas, 1 una, 2 dos
  void tema(const QString& id);
  void pon_par(const QString& campo, const QString& v) { if (pT_.contains(campo)) pT_[campo]->setText(v); }  // un dato del mapa temático abierto
  void ver_serie(int i);
  bool exporta_excel(const QString& ruta = {});  // sin ruta, la pregunta y lo abre al terminar
  void quita_tema();
  void ver_limites(bool si);
  void interpola_con(const QString& metodo, const QString& nombre);
  void pon_sistema(int epsg, std::function<void()> luego = {});
  void pon_tema_ventana(bool oscuro);
  bool informe(const QString& ruta, const QStringList& ids = {});
  Proyecto& proyecto() { return p_; }
  int activas() const;
  void comun(const std::string& d, const json& v, const std::string& o, const std::string& n, bool avisa = true);
  void guarda_en(const QString& ruta);
  void ejemplo();
  QString pon_fuente(const QString& nombre, const QString& enlace, const QString& nota, int i = -1);  // agrega o cambia una de «Mis fuentes». Devuelve el error
  QString importa(const QString& ruta, bool pregunta = true);  // pregunta: abre el cuadro si alguna columna no se reconoce. Devuelve lo que trajo
  void abre_archivos(const QStringList& rutas);              // terreno, series, capas o proyecto, según lo que sea cada uno
  void calcula_todo();                                       // crecidas y caudales con lo que haya
  void usa_caudal();                                         // el caudal simulado pasa a ser una serie del proyecto
  QComboBox* campo_caudal(const QString& id) { return cQ_.value(id); }
  QLineEdit* dato_caudal(const QString& id) { return eQ_.value(id); }
  void calcula_crecidas();
  void pon_lectura();  // pone en el formulario cómo se leyó la lluvia elegida
  void calcula_caudales();
  bool laminas_en(const QString& carpeta_o_pdf, const QStringList& cuales);
  void puntos_en(const QString& renglones, double radio_m, std::function<void()> luego = {});  // «nombre, este, norte» por renglón
  void atlas_en(const QString& pdf, std::function<void()> luego = {});                         // una hoja por subcuenca
  bool paquete(const QString& ruta = {});                                                      // todo el estudio en un zip
  Mapa* mapa() { return mapa_; }
  Vista3D* tres_d() { return v3_; }
  void quita_cuenca(const QString& id);
  void agrega_capa(const QString& ruta);
  static std::shared_ptr<Tematico> tematico(const Producto& p, std::shared_ptr<const Malla> m);

 protected:
  void closeEvent(QCloseEvent* e) override;
  void dragEnterEvent(QDragEnterEvent* e) override;
  void dropEvent(QDropEvent* e) override;

 private:
  // --- Estado
  Proyecto p_;
  std::shared_ptr<Malla> malla_;
  std::shared_ptr<Relieve> relieve_;
  std::shared_ptr<Flujo> flujo_;
  QMap<QString, std::shared_ptr<Cuenca>> cu_;  // las del proyecto ya delimitadas en esta sesión
  QString tema_;                               // mapa temático en uso
  std::optional<QPointF> espera_punto_;        // salida marcada antes de que el terreno estuviera listo
  double umbral_ = 0;                          // km² para dibujar un río; 0 = según el tamaño de la cuenca
  int esp_ = 0, serie_ = -1, turno_ = 0;
  QStringList recientes_;
  QString tCreG_, tCauG_;  // en una frase, qué dieron los estudios
  bool cerrando_ = false, llenando_ = false;
  std::vector<std::unique_ptr<DocMetodo>> docs_;
  // --- Armazón
  struct OrdenB {  // lo que encuentra el buscador
    QString texto, grupo;
    std::function<void()> f;
  };
  std::vector<OrdenB> ord_;
  QWidget* barra_;
  Cinta* cinta_;
  QSplitter* partes_;
  QTabWidget *izq_, *centro_;
  QStackedWidget *principal_, *derecha_, *lado_;
  QWidget *panelDer_, *tiraDer_;
  QVector<Canto*> cantos_;
  QLabel *tLado_, *iLado_;
  PanelValores* valores_;
  PanelPasos* pasos_;
  PanelFuentes* fuentes_;
  Guia* guia_;
  QDockWidget* dAbajo_;
  QTreeWidget *arbol_, *catalogo_;
  QLineEdit *filtro_, *consola_;
  QTableWidget* resultados_;
  QListWidget* avisos_;
  QPlainTextEdit *registro_, *salida_;
  QTabWidget* abajo_;
  QToolButton* lCrs_;
  QLabel *lPos_, *lEsc_, *lProy_, *lMarca_, *lEstado_;
  QToolButton *bAv_, *bDes_, *bReh_, *bGua_, *bIzq_, *bAba_, *bDer_;
  QStringList gruposC_;                       // los que enseña el catálogo
  QVector<Orden*> oFig_[3], oCalc_, oParar_;  // botones repetidos en varias hojas de la cinta
  QVector<Orden*> oLado_[5], oPag_;
  Tareas* tareas_;
  Tablero* inicio_;
  Laminas* laminas_;
  QTextBrowser* vistaInf_;
  // --- Mapa
  Mapa* mapa_;
  Vista3D* v3_;
  Hojas* morf_;
  QStackedWidget* pilaMapa_;
  QSplitter* spMapa_;
  QWidget* cajon_;
  QHBoxLayout* cajonL_;
  QVector<Segmentos*> segs_;
  QVector<QPair<int, QAbstractButton*>> bModo_;         // herramientas del mapa, en la cinta y sobre él
  QCheckBox* kLim_ = nullptr;
  QMap<QString, QVector<QAbstractButton*>> bVer_;       // capas que se prenden y apagan
  QVector<QPair<int, QAbstractButton*>> bVista_;        // planta, morfología, 3D
  QVector<QAbstractButton*> bAgua_;
  QToolButton* b3Giro_;
  QComboBox *cTex_, *cBase_;
  QSlider* sEx_;
  QTreeWidget *lCuencas_, *lTemas_, *lCapas_;
  QVBoxLayout* resumenT_;
  Acordeon *props_, *capasA_;
  int vista_ = 0;
  QMap<QString, QLineEdit*> pT_;
  int fijos_ = 0;  // lo que no cambia al recalcular un mapa temático
  QTimer onda_;
  double frente_ = 0;
  QVector<struct CapaPropia>* capasP_;
  QVector<struct CapaPropia>* capasL_;  // límites políticos, si se piden
  // --- Series y estudios
  Hojas *tSerie_, *tCre_, *tCau_;
  QTreeWidget* lSeries_;
  QWidget *panelSeries_, *panelCre_, *panelCau_, *panelMapa_, *panelNada_, *panelInf_, *panelCapas_;
  QMap<QString, QLineEdit*> eC_, eQ_;
  QMap<QString, QComboBox*> cC_, cQ_;
  QMap<QString, QCheckBox*> kQ_;
  QPushButton *bCre_, *bCau_;
  QLabel *fCre_, *fCau_, *lMeses_;
  QMap<QString, QVector<QWidget*>> secQ_;  // las secciones del formulario de caudales

  // ventana.cpp
  void arma_centro();
  void arma_lados();
  void arma_barra();
  void refresca();
  void refresca_arbol();
  void refresca_avisos();
  void refresca_inicio();
  void refresca_resultados();
  void llena_catalogo();
  void contexto();  // qué va a la derecha y qué botones quedan marcados
  void consulta();  // vuelve a llenar lo que se consulta a la derecha
  Hojas* hojas() const;  // la página que se ve, si tiene figuras
  QVector<Apunte> apuntes() const;
  void refresca_guia();
  void refresca_informe();
  QImage mapa_informe();
  void sin_series();
  void pasos_de(const QString& titulo);
  void vista_lados(int izq, int der);  // 1 se ve, 0 se esconde, -1 como estaba
  void falla(const QString& t, const Error& e);
  void anota(const QString& t);
  void dice(const QString& t, int ms = 6000);
  bool deja_cerrar();
  bool guarda(bool como = false);
  void nuevo();
  void pon_proyecto(Proyecto p);
  void abre_dialogo();
  void informe_dialogo(const QStringList& ids = {});
  void exporta_csv(const json& r);
  void compara();
  void busca();
  void orden(const QString& t);
  void reciente(const QString& r);
  void acerca_de();
  void manual(const QString& a);
  DocMetodo* doc() const;
  void varia();  // incertidumbre de los datos de un método
  void corrige(int serie);
  void puntos();
  void ve_puntos();
  CapaPropia capa_puntos() const;
  void atlas();
  QMenu* menu_fuentes();
  bool fuente_dialogo(int i, QWidget* padre = nullptr);
  void fuentes_dialogo();
  QStringList elegidos() const;
  void cierra_doc(int i);
  void abre_resultado(const QString& id);
  void ver_paso(const json& resultado);
  void deshace(bool rehacer);
  void trae_archivo(const QString& campo);
  void trae_serie(const QString& campo);
  // ventana_cinta.cpp
  void arma_cinta();
  QAction* orden_(const QString& icono, const QString& texto, const QString& grupo, std::function<void()> f, const QString& tecla = {});
  // ventana_mapa.cpp
  void arma_mapa();
  void modo_mapa(int m);
  void pon_ver(const QString& capa, bool si);
  void agua(bool si);
  void arma_panel_mapa();
  void abre_terreno_dialogo();
  void marca_salida();
  void escribe_salida();
  void pide_umbral();
  void delimita_celda(int celda, const QString& id, std::function<void()> luego, bool callada = false);
  void rehace_cuencas();
  void activa(const QString& id);
  void refresca_mapa();
  void refresca_lista();
  void refresca_resumen();
  void refresca_morfologia();
  void refresca_cajon();
  void refresca_3d();
  void perfil_trazo(const QVector<QPointF>& p);
  void exporta_cuenca_d();
  void exporta_tema();
  void agrega_capa_dialogo();
  void refresca_capas();
  void interpola();  // estaciones: se escriben, se ven en el mapa y se interpolan
  void pon_limites(bool si);  // departamentos, provincias y distritos encima del mapa
  void distribucion(int cual, const QString& nombre = {});  // 0 todo, 1 centro, 2 centro y datos, 3 una guardada, 4 guardar la de ahora
  void sistema_dialogo();
  struct CapaPropia capa_estaciones() const;
  void promedio_raster();
  double de_las_series(const QString& campo) const;
  json par_tema(const QString& id) const;
  void anima_onda(bool si);
  QImage textura(int lado);
  std::shared_ptr<Cuenca> la_cuenca() const;
  void guarda_3d(bool animacion);
  // ventana_datos.cpp
  void arma_datos();
  void importa_dialogo();
  void refresca_series();
  void quita_serie();
  void edita_serie(int i);
  void pide_meses();   // los doce caudales medios que se conocen
  void usa_nc(const json& n);
  void campos_caudal();  // enseña los campos de calibrar o los de generar
  QWidget* tarjetas_datos();  // qué hay y qué falta
  void llena_formularios();
  void muestra_crecidas();
  void muestra_caudales();
  void pega_maximos();
  json serie_json(int i) const;
};
QString carpeta_datos();
}  // namespace ys
