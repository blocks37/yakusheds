// YakuSheds · Formulario de un método. Se arma solo desde la ficha del motor.
#pragma once
#include <QAbstractTableModel>
#include <QWidget>
#include "../core/tipos.h"
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QTableView;
class QToolButton;
class QVBoxLayout;
class QGridLayout;
namespace ys {
// Tabla editable de números. Acepta pegar desde Excel.
class ModeloTabla : public QAbstractTableModel {
  Q_OBJECT
 public:
  ModeloTabla(const json& columnas, QObject* p) : QAbstractTableModel(p), c_(columnas) {}
  int rowCount(const QModelIndex& = {}) const override { return (int)f_.size() + 1; }
  int columnCount(const QModelIndex& = {}) const override { return (int)c_.size(); }
  QVariant data(const QModelIndex& i, int r) const override;
  QVariant headerData(int s, Qt::Orientation o, int r) const override;
  bool setData(const QModelIndex& i, const QVariant& v, int r) override;
  Qt::ItemFlags flags(const QModelIndex&) const override {
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable;
  }
  void pon(const json& filas);
  json filas() const;
  void pega(const QString& t, QModelIndex d);
  void borra(const QModelIndexList& l);
  void quita_filas(QList<int> f);
 signals:
  void cambio();

 private:
  json c_;
  std::vector<Vec> f_;
};
class Formulario : public QWidget {
  Q_OBJECT
 public:
  Formulario(const json& ficha, QWidget* p = nullptr);
  void pon(const json& datos);  // cada dato puede ser un valor o {v, origen, nota}
  json datos() const;           // listo para el motor; lanza Error si un número no se entiende
  void marca_falla(const QString& campo, const QString& mensaje);
  void limpia_fallas();
  void retema();                // al cambiar de tema
  QString campo_tabla() const;  // primer campo de tabla o lista visible
 signals:
  void cambio();
  void pide_archivo(const QString& campo);
  void pide_serie(const QString& campo);

 private:
  struct C {
    json e;
    QWidget* caja = nullptr;
    bool ve = true;
    QLabel* rotulo = nullptr;
    QWidget* editor = nullptr;
    QToolButton* origen = nullptr;
    QLabel* falla = nullptr;
    QLabel* nota = nullptr;
    ModeloTabla* modelo = nullptr;
    QString o, n;
  };
  std::vector<C> c_;
  std::vector<QWidget*> g_;  // los grupos, para esconder el que se quede sin nada a la vista
  bool cargando_ = false;
  void visibles();
  C* busca(const QString& id);
  void pon_origen(C& c, const QString& o, const QString& nota);
  void cuenta(C& c);
  void avisa();
};
double lee_numero(const QString& t, bool* bien);  // admite coma o punto decimal
}  // namespace ys
