// YakuSheds · Cálculos en segundo plano. En la barra de estado solo se ve el que está en curso; los terminados se van solos.
#pragma once
#include <QMap>
#include <QWidget>
#include <atomic>
#include <functional>
#include <memory>
#include "../core/tipos.h"
class QLabel;
class QProgressBar;
class QToolButton;
namespace ys {
class Tareas : public QWidget {
  Q_OBJECT
 public:
  explicit Tareas(QWidget* p = nullptr);
  ~Tareas() override;
  // `f` corre en otro hilo; `listo` y `falla`, en el de la ventana
  int lanza(const QString& nombre, std::function<void(Contexto&)> f, std::function<void()> listo,
            std::function<void(const Error&)> falla);
  void cancela(int id);
  void cancela_todo();
  int activas() const { return (int)t_.size(); }
 signals:
  void cambio(int activas);
  void avance(const QString& nombre, double parte);  // nombre vacío: ya no hay nada en curso
  void termino(const QString& nombre, double segundos, const QString& estado);

 private:
  struct T {
    QString nombre;
    double a = 0;
    std::shared_ptr<std::atomic<bool>> paro;
  };
  QMap<int, T> t_;
  int n_ = 0;
  QLabel* l_;
  QProgressBar* b_;
  QToolButton* x_;
  void muestra();
};
}  // namespace ys
