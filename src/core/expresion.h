// YakuSheds · Ecuaciones escritas por el usuario. Se leen una vez y se evalúan muchas.
#pragma once
#include <memory>
#include "tipos.h"
namespace ys {
// Números con punto, + - * / ^, comparaciones (< > <= >= == !=), paréntesis y funciones: raiz, exp, ln, log10, abs, sen, cos,
// tan, min, max, piso, techo y si(condición, si se cumple, si no). Los nombres pueden llevar tildes y letras griegas.
class Expresion {
 public:
  explicit Expresion(const std::string& texto);
  const std::vector<std::string>& variables() const { return v_; }  // en el orden en que aparecen
  void ordena(const std::vector<std::string>& nombres);             // qué puesto tiene cada variable en los valores que se darán
  double operator()(const Vec& valores) const { return eval(raiz_, valores.data()); }
  const std::string& texto() const { return t_; }
  struct Nodo {
    int op = 0, a = -1, b = -1, c = -1;  // op: ver expresion.cpp
    double v = 0;
  };
 private:
  double eval(int i, const double* x) const;
  std::string t_;
  std::vector<Nodo> n_;
  std::vector<std::string> v_;
  int raiz_ = 0;
  friend struct Lector;
};
// Un modelo escrito por el usuario, con una instrucción por renglón. Ver mod.propio.
}  // namespace ys
