// YakuSheds · Cuánto puede variar el resultado de cualquier método del registro, y qué dato lo causa.
#pragma once
#include "../core/registro.h"
namespace ys {
// pedido: {metodo, datos, salida (id del valor), n, analisis: "monte_carlo" | "morris" | "sobol", limite (opcional),
//          variables: [{id, dist: "normal" | "lognormal" | "uniforme" | "triangular", a, b, c}]}
// normal y lognormal: a = media, b = desviación; uniforme: a = menor, b = mayor; triangular: a = menor, b = más probable, c = mayor.
// Devuelve lo mismo que un método: valores, tablas, gráficos, avisos y pasos.
json incertidumbre(const json& pedido, const Contexto& ctx = {});
}  // namespace ys
