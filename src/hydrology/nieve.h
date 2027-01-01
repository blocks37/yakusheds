// YakuSheds · Nieve por franjas de altitud, común a los métodos de nieve y a los modelos lluvia-caudal.
#pragma once
#include "../core/numerico.h"
namespace ys {
struct Franja {
  double z, a;  // altitud media (m) y área (cualquier unidad)
};
struct ParNieve {
  bool cemaneige = false;
  double t_nieve = 1, t_fusion = 0, factor = 4, recongela = .05;  // grados-día
  double inercia = .25, k = 4;                                    // CemaNeige: CTG y Kf
  double grad_t = -6.5, grad_p = 4;                               // °C por 1000 m; % por 100 m
};
struct SalidaNieve {
  Vec agua, manto, cubierta;  // agua que llega al suelo, nieve en el suelo (mm) y parte cubierta
  std::vector<Vec> por_franja;
  double nevada = 0, fusion = 0, lluvia = 0;
};
SalidaNieve nieve(const Vec& P, const Vec& T, double z_ref, const std::vector<Franja>& f, const ParNieve& p);
}  // namespace ys
