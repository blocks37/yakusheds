// YakuSheds · Qué es cada columna de un archivo: lluvia, ETP, caudal o temperatura.
#pragma once
#include "csv.h"
namespace ys {
struct Reconocida {
  std::string tipo = "otra";    // lluvia, etp, caudal, tmax, tmin, tmed, otra
  bool seguro = false;          // falso: conviene que la persona lo confirme
  std::string porque;           // en palabras, para enseñarlo
  bool lamina = false;          // caudal en mm por día: hay que pasarlo a m³/s con el área
  bool salta = false;           // columnas de control o de otro modelo: no se traen
  std::string nombre, unidad;   // si se saben por el archivo de origen
};
// Mira primero el título de la columna; si no dice nada, el nombre del archivo; y si tampoco, los propios valores.
Reconocida reconoce(const std::string& titulo, const std::string& archivo, const Vec& valores);
std::string sencillo(const std::string& s);  // minúsculas y sin tildes
bool parece_malla(const Vec& lluvia);        // lluvia promediada en un área (PISCO y otras mallas), no de una estación
}  // namespace ys
