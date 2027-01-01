// YakuSheds · Informe del proyecto en PDF, Word, HTML u ODT.
#pragma once
#include <QImage>
#include <QString>
#include "../projects/proyecto.h"
class QTextDocument;
namespace ys {
void vista_informe(const Proyecto& p, const QImage& mapa, QTextDocument* d);  // para verlo antes de guardarlo
// ids vacío: todos los resultados. Lanza Error si no se puede escribir.
void escribe_informe(const Proyecto& p, const QStringList& ids, const QImage& mapa, const QString& ruta);
}  // namespace ys
