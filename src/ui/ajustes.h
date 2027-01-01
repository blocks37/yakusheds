// YakuSheds · Diálogos de archivo que recuerdan la última carpeta, y otras ayudas de la ventana.
#pragma once
#include <QAction>
#include <QIcon>
#include <QString>
#include <functional>
#include "../core/tipos.h"
class QLabel;
class QLayout;
class QPushButton;
class QToolButton;
namespace ys {
inline QString qs(const json& j) { return j.is_string() ? QString::fromStdString(j.get<std::string>()) : QString(); }
inline std::string ss(const QString& s) { return s.toUtf8().toStdString(); }
QString abre_archivo(QWidget* p, const QString& titulo, const QString& filtro);
QStringList abre_archivos_de(QWidget* p, const QString& titulo, const QString& filtro);  // uno o varios
QString guarda_como(QWidget* p, const QString& titulo, const QString& nombre, const QString& filtro);
QString elige_carpeta(QWidget* p, const QString& titulo);
inline const char* F_TERRENO = "Terreno (*.tif *.tiff *.asc *.img *.vrt *.hgt);;Todos los archivos (*)";
inline const char* F_SERIES = "Series (*.csv *.txt *.tsv *.dat *.xlsx *.xlsm);;Todos los archivos (*)";
inline const char* F_TODO = "Todo lo que se puede abrir (*.tif *.tiff *.asc *.img *.vrt *.hgt *.csv *.txt *.tsv *.dat *.xlsx *.xlsm *.shp *.gpkg *.geojson *.kml *.kmz *.yks);;Todos los archivos (*)";
inline const char* F_PROYECTO = "Proyecto de YakuSheds (*.yks)";
inline const char* F_INFORME = "PDF (*.pdf);;Word (*.docx);;Página web (*.html);;OpenDocument (*.odt)";
QIcon icono_de(const QString& cual);  // «nombre», «nombre*» sobre el color de acento, «nombre!» en blanco
QAction* accion(QObject* p, const QString& icono, const QString& texto, std::function<void()> f, const QKeySequence& k = {});
QPushButton* boton(QWidget* p, const QString& icono, const QString& texto, std::function<void()> f, bool principal = false);
QToolButton* herramienta(QWidget* p, const QString& icono, const QString& texto, const QString& ayuda, std::function<void()> f);
QLabel* seccion(const QString& t);
QLabel* menor(const QString& t);
QString sin_tildes(QString s);
void vacia_caja(QLayout* l);
}  // namespace ys
