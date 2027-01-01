// YakuSheds · Lee la primera hoja con datos de un libro de Excel (.xlsx). Usa el lector de ZIP y XML de GDAL.
#pragma once
#include "../data/csv.h"
namespace ys {
TablaTexto lee_libro(const std::string& ruta);
}
