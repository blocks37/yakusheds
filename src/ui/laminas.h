// YakuSheds · Láminas: elegir mapas, llenar el cajetín, ver cómo quedan y guardarlos en PDF o PNG.
#pragma once
#include <QMap>
#include <QWidget>
#include "../geospatial/productos.h"
#include "../visualization/lamina.h"
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QScrollArea;
class QTimer;
class QTreeWidget;
namespace ys {
class Acordeon;
class Laminas : public QWidget {
  Q_OBJECT
 public:
  explicit Laminas(const Mapa& mapa, QWidget* p = nullptr);
  QWidget* panel() { return panel_; }  // va a la derecha: qué láminas, papel, cajetín y ubicación
  void pon(std::shared_ptr<const Cuenca> c, const json& proyecto, const json& par, std::shared_ptr<const Tematico> actual);
  bool guarda(const QString& ruta, const QStringList& ids);  // carpeta: un PNG por lámina; archivo .pdf: todas juntas
  void pide(bool pdf);
  Lamina hoja(const QString& id, const QString& numero) const { return lamina(id, numero); }
  QVector<QPair<QString, QString>> medidas(const json& morfologia) const;
  void cajetin();    // lleva al cajetín
  void ubicacion();  // lleva a los límites políticos
 signals:
  void cambio(const json& membrete);

 protected:
  void resizeEvent(QResizeEvent*) override;
  void showEvent(QShowEvent*) override;
  void wheelEvent(QWheelEvent*) override;

 private:
  const Mapa& mapa_;
  std::shared_ptr<const Cuenca> c_, de_;  // de_: la cuenca de los insertos ya armados
  json p_, par_;
  std::shared_ptr<const Tematico> actual_;
  QMap<QString, std::shared_ptr<const Tematico>> hechos_;
  QVector<Inserto> insertos_;
  QVector<QPolygonF> contorno_;
  QString lugar_;
  QWidget* panel_;
  Acordeon* a_;
  QScrollArea *sp_, *sv_;
  QTreeWidget* l_;
  QLabel *v_, *lugarL_, *logoL_;
  QMap<QString, QLineEdit*> e_;
  QComboBox* papel_;
  QCheckBox *rejilla_, *curvas_;
  QImage logo_;
  QTimer* t_;
  double zoom_ = 1;
  bool llenando_ = false;
  std::shared_ptr<const Tematico> tema(const QString& id);
  Lamina lamina(const QString& id, const QString& numero) const;
  QString nombre(const QString& id) const;
  QStringList elegidas() const;
  json membrete() const;
  void muestra();
  void situa();
  void avisa();
};
}  // namespace ys
