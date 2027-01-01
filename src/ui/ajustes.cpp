#include "ajustes.h"
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QLayout>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QToolButton>
#include "../visualization/tema.h"
namespace ys {
static QString carpeta() {
  QString c = QSettings().value("carpeta").toString();
  return !c.isEmpty() && QDir(c).exists() ? c : QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}
static QString recuerda(const QString& f) {
  if (!f.isEmpty()) QSettings().setValue("carpeta", QFileInfo(f).isDir() ? f : QFileInfo(f).absolutePath());
  return f;
}
QString abre_archivo(QWidget* p, const QString& t, const QString& f) {
  return recuerda(QFileDialog::getOpenFileName(p, t, carpeta(), f));
}
QStringList abre_archivos_de(QWidget* p, const QString& t, const QString& f) {
  const QStringList l = QFileDialog::getOpenFileNames(p, t, carpeta(), f);
  if (!l.isEmpty()) recuerda(l[0]);
  return l;
}
QString guarda_como(QWidget* p, const QString& t, const QString& n, const QString& f) {
  QString q = n;
  q.replace(QRegularExpression("[\\\\/:*?\"<>|]"), " ");
  return recuerda(QFileDialog::getSaveFileName(p, t, carpeta() + "/" + q, f));
}
QString elige_carpeta(QWidget* p, const QString& t) {
  return recuerda(QFileDialog::getExistingDirectory(p, t, carpeta()));
}
QIcon icono_de(const QString& i) {
  if (i.endsWith('*')) return icono(i.chopped(1), tema_oscuro() ? colores().sobre : QColor("#0d3b44"));
  if (i.endsWith('!')) return icono(i.chopped(1), colores().tinta);
  return icono_color(i);
}
QAction* accion(QObject* p, const QString& ic, const QString& t, std::function<void()> f, const QKeySequence& k) {
  auto* a = new QAction(t, p);
  if (!ic.isEmpty()) {
    a->setIcon(icono_de(ic));
    a->setProperty("icono", ic);
  }
  if (!k.isEmpty()) a->setShortcut(k);
  QObject::connect(a, &QAction::triggered, p, [f] { f(); });
  return a;
}
QPushButton* boton(QWidget* p, const QString& ic, const QString& t, std::function<void()> f, bool pr) {
  auto* b = new QPushButton(ic.isEmpty() ? t : " " + t, p);
  if (!ic.isEmpty()) {
    const QString q = pr ? ic + "*" : ic;
    b->setIcon(icono_de(q));
    b->setProperty("icono", q);
  }
  if (pr) b->setObjectName("principal");
  if (f) QObject::connect(b, &QPushButton::clicked, b, [f] { f(); });
  return b;
}
QToolButton* herramienta(QWidget* p, const QString& ic, const QString& t, const QString& a, std::function<void()> f) {
  auto* b = new QToolButton(p);
  b->setIcon(icono_de(ic));
  b->setProperty("icono", ic);
  b->setIconSize({18, 18});
  if (!t.isEmpty()) {
    b->setText(t);
    b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  }
  b->setToolTip(a);
  b->setAccessibleName(a.isEmpty() ? t : a);
  if (f) QObject::connect(b, &QToolButton::clicked, b, [f] { f(); });
  return b;
}
QLabel* seccion(const QString& t) {
  auto* l = new QLabel(t);
  l->setObjectName("seccion");
  return l;
}
QLabel* menor(const QString& t) {
  auto* l = new QLabel(t);
  l->setObjectName("menor");
  l->setWordWrap(true);
  return l;
}
QString sin_tildes(QString s) {
  s = s.normalized(QString::NormalizationForm_D).toLower();
  s.remove(QRegularExpression("\\p{Mn}"));
  return s;
}
void vacia_caja(QLayout* l) {
  while (auto* i = l->takeAt(0)) {
    if (i->widget()) {
      i->widget()->hide();
      i->widget()->deleteLater();
    }
    if (i->layout()) vacia_caja(i->layout());
    delete i;
  }
}
}  // namespace ys
