// YakuSheds · Tablero: página con cifras, gráficos y tablas que se acomodan al ancho de la ventana.
#pragma once
#include <QScrollArea>
#include <QVector>
#include <functional>
#include "../core/tipos.h"
class QBoxLayout;
class QFrame;
class QGridLayout;
class QLabel;
class QVBoxLayout;
namespace ys {
class Grafica;
// Pone sus partes en columnas; cuántas, depende del ancho.
class Rejilla : public QWidget {
 public:
  Rejilla(int minimo, int maximo, QWidget* p = nullptr);
  void agrega(QWidget* w, bool ancho = false);
  bool vacia() const { return w_.isEmpty(); }
  void parejas() { par_ = true; }  // evita dejar una sola tarjeta en la última fila

 protected:
  void resizeEvent(QResizeEvent*) override;

 private:
  QGridLayout* g_;
  QVector<QPair<QWidget*, bool>> w_;
  int min_, max_, col_ = 0;
  bool par_ = false;
  void acomoda(int n);
};
struct Cifra {
  QString nombre, valor, unidad, nota;
};
class Tablero : public QScrollArea {
  Q_OBJECT
 public:
  explicit Tablero(QWidget* p = nullptr);
  void limpia();
  void cabecera(const QString& titulo, const QString& sub = {}, const QString& estado = {});
  QWidget* seccion(const QString& titulo, const QString& sub = {}, const QString& orden = {},
                   std::function<void()> f = {});
  void cifras(const QVector<Cifra>& c, int minimo = 148);
  void lista(const QString& titulo, const QVector<Cifra>& c);  // dos columnas: nombre y valor
  Grafica* grafica(const json& g, const json& tablas, bool ancha = false, int alto = 300);
  void tabla(const json& t, bool ancha = false, int filas = 14);
  void avisos(const json& a);
  void texto(const QString& html);
  void agrega(QWidget* w);
  void vacio(const QString& icono, const QString& titulo, const QString& texto, const QString& orden = {},
             std::function<void()> f = {}, QWidget* extra = nullptr);
  void frase(const QString& html);  // lo que hay que saber, en una o dos oraciones
  void fin();
  QVector<Grafica*> graficas() const { return gr_; }
  std::function<void(int)> amplia;  // qué hacer al ver en grande la figura i; si no hay, abre una ventana

 private:
  QWidget* cuerpo_;
  QVBoxLayout* v_;
  Rejilla* r_ = nullptr;
  QVector<Grafica*> gr_;
  Rejilla* rejilla(int min, int max);
};
// La tarjeta de una figura: título, copiar, animar, ver en grande. Con alto 0 llena el sitio que haya.
std::pair<QFrame*, Grafica*> carta(const json& g, const json& tablas, int alto, std::function<void()> amplia);
// Tabla de un resultado, de solo lectura, con sus botones de copiar y guardar.
QWidget* tabla_resultado(const json& t, int filas = 14);  // con 0 filas ocupa todo el alto
QString texto_tabla(const json& t);  // con tabuladores, para pegar en Excel
void guarda_csv(QWidget* p, const json& t);
QVector<Cifra> cifras_de(const json& r, const std::vector<std::string>& ids, int n = 4);
}  // namespace ys
