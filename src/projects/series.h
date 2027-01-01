// YakuSheds · Las series del proyecto, puestas como las pide cada método.
#pragma once
#include "proyecto.h"
namespace ys {
std::string clase_serie(const json& serie);           // lluvia, etp, caudal, tmax, tmin, tmed, maximos, qmax, otra
bool es_anual(const json& serie);                     // un valor por año: lluvias máximas (maximos) o caudales máximos (qmax)
bool es_generada(const json& serie);                  // caudal simulado, no medido
int busca_serie(const json& proyecto, const std::string& clase, bool generadas = false);  // la primera, o -1
json alinea(const json& base, const json& serie);     // los valores de una serie en los días de otra; null donde falta
// Lo que hace falta para modelar: inicio, lluvia, y lo que haya de etp, tmin, tmax, tmed, caudal y lat. Null sin lluvia.
json datos_de_modelo(const Proyecto& p, int lluvia = -1);
// Cambia un dato y deja escrito qué había, por qué se cambió y quién. fecha: AAAAMMDD, o el año en las series de máximos
void corrige_dato(Proyecto& p, int serie, int fecha, const json& valor, const std::string& motivo, const std::string& autor);
// Campos del método que salen de las series. activa: la serie que se está viendo, para los métodos que sirven a cualquiera.
json llena_de_series(const Proyecto& p, const std::string& metodo, int activa = -1);
json tabla_correcciones(const json& serie);  // lo corregido en una serie, con su motivo, para verlo y para el informe
json tabla_puntos(const json& puntos);       // los puntos de interés delimitados en lote
}  // namespace ys
