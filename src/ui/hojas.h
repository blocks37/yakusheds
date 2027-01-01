// YakuSheds · La página de un estudio y lo que se consulta a su lado.
//   Hojas          resumen con todas las figuras, una hoja por figura y las tablas
//   PanelPasos     el cálculo paso a paso, con las ecuaciones en su forma matemática
//   PanelValores   todos los valores de lo que se ve
//   PanelFuentes   qué supone el método, sus límites y de dónde sale
//   Acordeon       propiedades en secciones que se pliegan
//   Guia           los pasos del trabajo: hecho, pendiente o por revisar
//   ventana_ejemplo  cuadro pequeño que enseña cómo deben venir los datos
#pragma once
#include <QWidget>
#include "tablero.h"
class QComboBox;
class QFrame;
class QHBoxLayout;
class QSplitter;
class QStackedWidget;
class QTabBar;
class QTextBrowser;
class QTreeWidget;
class QVBoxLayout;
namespace ys {
struct Apunte {  // un resultado del motor que se puede consultar al lado de la página
  QString titulo;
  json resultado;
};
class Hojas : public QWidget {
  Q_OBJECT
 public:
  enum Modo { Todas, Una, Dos };
  explicit Hojas(QWidget* p = nullptr);
  // Lo mismo que un tablero; además recuerda cada figura y cada tabla para darles su hoja
  void limpia();
  void cabecera(const QString& titulo, const QString& sub = {}, const QString& estado = {});
  void frase(const QString& html);
  QWidget* seccion(const QString& titulo, const QString& sub = {}, const QString& orden = {}, std::function<void()> f = {});
  void cifras(const QVector<Cifra>& c, int minimo = 148) { r_->cifras(c, minimo); }
  void lista(const QString& titulo, const QVector<Cifra>& c) { r_->lista(titulo, c); }
  Grafica* grafica(const json& g, const json& tablas, bool ancha = false, int alto = 270);
  void tabla(const json& t, bool ancha = false, int filas = 14);  // en el resumen y en la hoja de tablas
  void guarda_tabla(const json& t);                               // solo en la hoja de tablas
  void avisos(const json& a) { r_->avisos(a); }
  void texto(const QString& html) { r_->texto(html); }
  void agrega(QWidget* w) { r_->agrega(w); }
  void vacio(const QString& icono, const QString& titulo, const QString& texto, const QString& orden = {}, std::function<void()> f = {}, QWidget* extra = nullptr);
  void fin();
  QVector<Grafica*> graficas() const { return r_->graficas(); }
  // Consulta
  void apunta(const QString& titulo, const json& resultado) { ap_.push_back({titulo, resultado}); }
  const QVector<Apunte>& apuntes() const { return ap_; }
  // Qué se ve
  void modo(int m);
  int modo() const;
  void hoja_tablas();
  void figura(int i);  // -1: el resumen
  int figuras() const { return (int)f_.size(); }
  bool hay_tablas() const { return !t_.empty(); }
  void copia_tabla();
  json tabla_actual() const;
 signals:
  void listo();   // la página se armó de nuevo
  void cambia();  // se eligió otra hoja

 private:
  struct F {
    json g, t;
  };
  QTabBar* fichas_;
  QStackedWidget* pila_;
  Tablero* r_;
  QWidget *una_, *tablas_;
  QHBoxLayout* unaL_;
  QComboBox* cual_;
  QVBoxLayout* tablaL_;
  std::vector<F> f_;
  std::vector<json> t_;
  QVector<Apunte> ap_;
  bool dos_ = false, armando_ = false;
  void ve(int i);
  void pon_tabla(int i);
};
class PanelPasos : public QWidget {
  Q_OBJECT
 public:
  explicit PanelPasos(QWidget* p = nullptr);
  void pon(const QVector<Apunte>& a, const QString& titulo = {});  // titulo: cuál mostrar
 signals:
  void abre(const json& resultado);  // abrirlo como método, para cambiar sus datos

 private:
  QComboBox* c_;
  QVBoxLayout* v_;
  QVector<Apunte> a_;
  void muestra(int i);
};
class PanelValores : public QWidget {
  Q_OBJECT
 public:
  explicit PanelValores(QWidget* p = nullptr);
  void pon(const QVector<Apunte>& a);

 private:
  QTreeWidget* t_;
};
class PanelFuentes : public QWidget {
  Q_OBJECT
 public:
  explicit PanelFuentes(QWidget* p = nullptr);
  void pon(const QStringList& metodos);

 private:
  QComboBox* c_;
  QWidget* caja_;
  QVBoxLayout* v_;
  void muestra(const QString& id);
};
class Acordeon : public QWidget {
  Q_OBJECT
 public:
  explicit Acordeon(QWidget* p = nullptr);
  void limpia();
  QVBoxLayout* seccion(const QString& icono, const QString& titulo, bool abierta = true, const QString& nota = {});
  void fila(const QString& nombre, const QString& valor, const QString& ayuda = {});
  void agrega(QWidget* w);

 private:
  QVBoxLayout *v_, *s_ = nullptr;
  static QMap<QString, bool> plegadas_;
};
struct PasoGuia {
  int estado;  // 0 pendiente, 1 hecho, 2 por revisar
  QString titulo, detalle;
  std::function<void()> f;
};
class Guia : public QWidget {
 public:
  explicit Guia(QWidget* p = nullptr);
  void pon(const QVector<PasoGuia>& pasos);

 private:
  QVBoxLayout* v_;
};
// Ejemplo de cómo deben venir los datos
struct Muestra {
  QString nombre, explica;
  QStringList columnas;
  QVector<QStringList> filas;
  json datos;  // para «Usar estos datos»; vacío si no se puede
};
QVector<Muestra> muestras_series();                           // los formatos que acepta la importación de series
Muestra muestra_campo(const json& entrada);                   // los datos de ejemplo de una lista o tabla de un método
QWidget* ejemplo_fijo(const QVector<Muestra>& m);  // el mismo cuadro, dentro de una página
void ventana_ejemplo(QWidget* junto, const QVector<Muestra>& m, std::function<void(int)> usar = {});
QStringList reparte_filas(const QString& texto);
}  // namespace ys
