// YakuSheds · Radiación y evapotranspiración de referencia (FAO-56).
#pragma once
#include "../core/numerico.h"
namespace ys {
double presion_saturacion(double T);  // kPa
struct Sol {
  double ra, horas;
};  // MJ/m²/día y horas de sol posibles
Sol radiacion_extraterrestre(double lat, int J);
struct DiaClima {
  double lat;
  int J;
  double z, tmax, tmin, ea, u2, rs;
};  // ea en kPa, rs en MJ/m²/día
double radiacion_neta(const DiaClima& d);
double eto_penman(const DiaClima& d, double rn, double g = 0);
double eto_hargreaves(double ra, double tmax, double tmin);
double eto_priestley(const DiaClima& d, double rn);
double eto_turc(double t, double hr, double rs);
Vec etp_thornthwaite(double lat, const Vec& t12);  // mm por mes
}  // namespace ys
