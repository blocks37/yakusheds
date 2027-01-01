// YakuSheds · Página de un método: qué hace antes de calcular, y después sus valores, figuras y tablas.
#pragma once
#include <QWidget>
#include "../core/tipos.h"
class QAbstractTableModel;
class QLabel;
namespace ys {
class Hojas;
class VistaResultado : public QWidget {
  Q_OBJECT
 public:
  explicit VistaResultado(QWidget* p = nullptr);
  void pon(const json& resultado, const json& ficha = nullptr, const QString& subtitulo = {});
  void pon_estado(const QString& estado, const QString& texto = {});
  void vacia(const json& ficha);
  const json& resultado() const { return r_; }
  Hojas* hojas() { return h_; }
  QString estado() const { return e_; }
  bool copia();
  void menu_aportes(QPoint global);
 signals:
  void usar(const QString& dato, const QString& etiqueta, const json& valor);
  void ejemplo();  // calcular con los datos de ejemplo

 private:
  Hojas* h_;
  QLabel* estado_;
  json r_;
  QString e_;
};
QAbstractTableModel* modelo_salida(const json& tabla, QObject* p);  // de solo lectura
}  // namespace ys
