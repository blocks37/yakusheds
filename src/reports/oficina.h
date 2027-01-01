// YakuSheds · Escribe documentos de Word y libros de Excel sin depender de Office.
#pragma once
#include <QString>
#include <QVector>
#include "../core/tipos.h"
class QTextDocument;
namespace ys {
void escribe_docx(const QTextDocument& d, const QString& ruta, const QString& titulo, const QString& autor);
struct HojaXlsx {
  QString nombre;
  QStringList cabecera;
  std::vector<std::vector<json>> filas;  // número, texto o null; un texto en la primera columna también vale
  QVector<QString> antes;                // renglones de texto sobre la tabla
};
void escribe_xlsx(const QVector<HojaXlsx>& h, const QString& ruta);
}  // namespace ys
