// YakuSheds · Calendario: fechas como número AAAAMMDD y como día corrido.
#pragma once
namespace ys {
struct Fecha {
  int a, m, d;
};
inline long dia_corrido(int a, int m, int d) {  // días desde 1970-01-01 (algoritmo de H. Hinnant)
  a -= m <= 2;
  const long e = (a >= 0 ? a : a - 399) / 400;
  const unsigned y = (unsigned)(a - e * 400), n = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1,
                 c = y * 365 + y / 4 - y / 100 + n;
  return e * 146097 + (long)c - 719468;
}
inline Fecha fecha(long z) {
  z += 719468;
  const long e = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned c = (unsigned)(z - e * 146097), y = (c - c / 1460 + c / 36524 - c / 146096) / 365,
                 n = c - (365 * y + y / 4 - y / 100), p = (5 * n + 2) / 153;
  const int d = n - (153 * p + 2) / 5 + 1, m = p < 10 ? p + 3 : p - 9;
  return {(int)(y + e * 400) + (m <= 2), m, d};
}
inline bool fecha_valida(int f) {
  int a = f / 10000, m = f / 100 % 100, d = f % 100;
  if (a < 1500 || a > 2300 || m < 1 || m > 12 || d < 1 || d > 31) return false;
  Fecha q = fecha(dia_corrido(a, m, d));
  return q.a == a && q.m == m && q.d == d;
}
inline int dias_mes(int a, int m) {
  return (int)(dia_corrido(m == 12 ? a + 1 : a, m == 12 ? 1 : m + 1, 1) - dia_corrido(a, m, 1));
}
}  // namespace ys
