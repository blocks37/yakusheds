// YakuSheds · Lectura de tablas de texto: separador y decimales se reconocen solos.
#pragma once
#include "../core/tipos.h"
namespace ys {
struct TablaTexto {
  std::vector<std::string> cabecera;
  std::vector<std::vector<std::string>> filas;
  char separador = ',';
  char decimal = '.';
};
TablaTexto lee_tabla(const std::string& texto);
double a_numero(const std::string& s, char decimal);  // NaN si está vacío o es NA, -99, -999, -9999, s/d
int a_fecha(const std::string& s);  // AAAAMMDD; 0 si no es fecha. Admite 2020-01-31, 31/01/2020, 20200131 y con hora
struct Serie {
  std::string nombre, unidad;
  int inicio = 0;
  Vec v;
  int huecos = 0;
};
Serie arma_serie(const TablaTexto& t, int col_fecha,
                 int col_valor);  // diaria; los días que faltan quedan como NaN; fecha repetida es error
std::string a_csv(const json& tabla, char separador = ';', char decimal = ',');
}  // namespace ys
