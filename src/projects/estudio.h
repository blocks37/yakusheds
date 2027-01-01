// YakuSheds · Estudios completos: encadenan métodos del registro desde una serie, sin pedir dato por dato.
// No tienen ecuaciones propias. Cada paso queda con su método, sus datos y sus avisos.
#pragma once
#include "../core/registro.h"
namespace ys {
// datos: area, tc, nc {v, origen, nota}, y la lluvia como {inicio, serie} diaria o {maximos: [[año, mm]]}.
// Opcionales: periodos, distribucion, forma, duracion, dt, lambda, exponente, reduccion, base, longitud, pendiente,
// lectura (fija: se multiplica por 1.13; corrida; no_se; sin ella no se llega al caudal), caudales [[año, m³/s]] medidos para contrastar
// (caudales_de: "dia" si son medias de un día, "pico" si no). Con ellos devuelve nc_calibrado.
json estudio_crecidas(const json& datos, const Contexto& ctx = {});
// datos: area, inicio, lluvia, caudal, y etp o temperatura (tmed, o tmin y tmax) con lat; modelos, objetivo, parte,
// periodo ([desde, hasta] para calibrar, AAAAMMDD; lo demás comprueba), calentamiento, y para la nieve: bandas de altitud.
json estudio_caudales(const json& datos, const Contexto& ctx = {});
// Lluvia (p) y ETP (e) de cada día, sin huecos, desde los mismos datos.
json clima_diario(const json& datos, const Contexto& ctx = {});
// Sin caudal medido. datos: los mismos, sin caudal, y lo que se sepa: saber ("nada", "medio", "meses", "vecinas") con
// q_medio, q_meses, tolerancia o vecinas. Devuelve modo = "generado".
json estudio_sin_aforo(const json& datos, const Contexto& ctx = {});
// datos: inicio, serie, tipo ("lluvia", "caudal", "temperatura")
json estudio_serie(const json& datos, const Contexto& ctx = {});
}  // namespace ys
