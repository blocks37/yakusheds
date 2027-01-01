// YakuSheds · Reparto de la lluvia de diseño en el tiempo.
#pragma once
#include "../core/numerico.h"
namespace ys {
// forma: "bloques", "scs_i", "scs_ia", "scs_ii", "scs_iii". P en mm, D en horas, dt en minutos. Devuelve mm por
// intervalo.
Vec hietograma(const std::string& forma, double P, double D, double dt, double n = 0.25, const Vec& curva_t = {}, const Vec& curva_p = {});  // "huff_1" a "huff_4", "propia"
}  // namespace ys
