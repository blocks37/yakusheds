#include "tareas.h"
#ifdef __GLIBC__
#include <malloc.h>
#endif
#include <QElapsedTimer>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QThreadPool>
#include <QToolButton>
#include "../visualization/tema.h"
namespace ys {
Tareas::Tareas(QWidget* p) : QWidget(p) {
  auto* h = new QHBoxLayout(this);
  h->setContentsMargins(0, 0, 4, 0);
  h->setSpacing(8);
  l_ = new QLabel;
  b_ = new QProgressBar;
  b_->setRange(0, 100);
  b_->setTextVisible(false);
  b_->setFixedSize(130, 8);
  x_ = new QToolButton;
  x_->setIcon(icono("cruz"));
  x_->setProperty("icono", "cruz");
  x_->setToolTip("Detener");
  x_->setAccessibleName("Detener el cálculo");
  connect(x_, &QToolButton::clicked, this, &Tareas::cancela_todo);
  h->addWidget(l_);
  h->addWidget(b_);
  h->addWidget(x_);
  muestra();
}
Tareas::~Tareas() {
  cancela_todo();
  QThreadPool::globalInstance()->waitForDone(8000);
}
void Tareas::cancela(int id) {
  if (t_.contains(id)) *t_[id].paro = true;
}
void Tareas::cancela_todo() {
  for (auto& t : t_) *t.paro = true;
}
void Tareas::muestra() {
  const bool hay = !t_.isEmpty();
  l_->setVisible(hay);
  b_->setVisible(hay);
  x_->setVisible(hay);
  if (!hay) {
    emit avance({}, 0);
    return;
  }
  const T& t = t_.last();
  l_->setText(t.nombre + (t_.size() > 1 ? QString(" y %1 más").arg(t_.size() - 1) : ""));
  b_->setValue((int)(100 * t.a));
  emit avance(t.nombre, t.a);
}
int Tareas::lanza(const QString& n, std::function<void(Contexto&)> f, std::function<void()> listo,
                  std::function<void(const Error&)> falla) {
  const int id = ++n_;
  auto paro = std::make_shared<std::atomic<bool>>(false);
  t_[id] = {n, 0, paro};
  muestra();
  emit cambio(activas());
  auto reloj = std::make_shared<QElapsedTimer>();
  reloj->start();
  QThreadPool::globalInstance()->start([=, this] {
    Contexto c;
    auto ult = std::make_shared<std::atomic<int>>(-1);
    c.avance = [=, this](double q) {
      int k = (int)(100 * q);
      if (ult->exchange(k) != k)
        QMetaObject::invokeMethod(
            this,
            [=, this] {
              if (!t_.contains(id)) return;
              t_[id].a = q;
              if (t_.lastKey() == id) muestra();
            },
            Qt::QueuedConnection);
      return !paro->load();
    };
    std::shared_ptr<Error> err;
    try {
      f(c);
    } catch (const Error& e) {
      err = std::make_shared<Error>(e);
    } catch (const std::bad_alloc&) {
      err = std::make_shared<Error>("memoria", "No hay memoria para este cálculo.");
    } catch (const std::exception& e) {
      err = std::make_shared<Error>("interno", std::string("Fallo del cálculo: ") + e.what());
    }
    QMetaObject::invokeMethod(
        this,
        [=, this] {
          t_.remove(id);
          const double s = reloj->elapsed() / 1000.0;
          const bool cancelado = err && err->codigo == "cancelado";
          emit termino(n, s, !err ? "listo" : cancelado ? "cancelado" : "error");
          if (err)
            falla(*err);
          else
            listo();
          muestra();
#ifdef __GLIBC__
          malloc_trim(0);  // devuelve al sistema lo que usó el cálculo; Windows ya lo hace solo
#endif
          emit cambio(activas());
        },
        Qt::QueuedConnection);
  });
  return id;
}
}  // namespace ys
