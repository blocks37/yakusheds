// YakuSheds · Cinta de órdenes: hojas con grupos de botones. Se encoge sola cuando la ventana es angosta.
#pragma once
#include <QPushButton>
#include <QToolButton>
#include <QVector>
#include <QWidget>
#include <functional>
class QButtonGroup;
class QHBoxLayout;
class QLabel;
class QMenu;
class QStackedWidget;
class QVBoxLayout;
namespace ys {
// Botón que recuerda qué icono lleva, para volver a pintarlo al cambiar de tema
class Orden : public QToolButton {
 public:
  Orden(const QString& icono, const QString& texto, const QString& ayuda, bool grande);
  void retema();
  void corto(bool si);  // solo el icono
  QSize sizeHint() const override;
  QSize minimumSizeHint() const override { return sizeHint(); }

 protected:
  void paintEvent(QPaintEvent*) override;

 private:
  QString ic_, tx_;
  bool g_, corto_ = false;
  QStringList renglones() const;
};
class Cinta : public QWidget {
  Q_OBJECT
 public:
  explicit Cinta(QWidget* p = nullptr);
  void pon_archivo(QMenu* m);
  int hoja(const QString& nombre);
  void grupo(const QString& nombre);
  Orden* grande(const QString& icono, const QString& texto, const QString& ayuda, std::function<void()> f, bool marca = false);
  Orden* chico(const QString& icono, const QString& texto, const QString& ayuda, std::function<void()> f, bool marca = false);
  void menu(Orden* o, QMenu* m);
  void elige(int hoja);  // sin avisar
  int actual() const;
  void retema();
  void pliega(bool si);
  bool plegada() const { return plegada_; }
 signals:
  void cambia(int hoja);

 protected:
  void resizeEvent(QResizeEvent*) override;
  bool eventFilter(QObject* o, QEvent* e) override;

 private:
  struct Grupo {
    QWidget* w;
    QHBoxLayout* h;
    QVBoxLayout* col = nullptr;
    int n = 0;
    QVector<Orden*> chicos;
  };
  struct Hoja {
    QWidget* w;
    QHBoxLayout* h;
    QVector<Grupo> g;
  };
  QVector<Hoja> h_;
  QPushButton* arch_;
  QButtonGroup* pest_;
  QHBoxLayout* fila_;
  QStackedWidget* pila_;
  QToolButton* plegar_;
  QVector<Orden*> todas_;
  bool plegada_ = false;
  void ajusta();
};
// Pestaña de canto, con el texto girado, para los paneles de la derecha
class Canto : public QToolButton {
 public:
  Canto(const QString& icono, const QString& texto, QWidget* p = nullptr);
  void pon(const QString& icono, const QString& texto);
  void cuenta(int n);
  void retema();
  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;

 protected:
  void paintEvent(QPaintEvent*) override;

 private:
  QString ic_, tx_;
  int n_ = 0;
};
// Interruptor de dos o más vistas, como «Planta | 3D | Morfología»
class Segmentos : public QWidget {
  Q_OBJECT
 public:
  explicit Segmentos(const QStringList& t, QWidget* p = nullptr);
  void elige(int i);
  int actual() const;
 signals:
  void cambia(int i);

 private:
  QButtonGroup* g_;
};
}  // namespace ys
