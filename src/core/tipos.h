// YakuSheds · Tipos comunes del motor.
// Autor: Juan Pablo Sebastián Chavarría Castillo
#pragma once
#include <cmath>
#include <cstdint>
#include <deque>
#include <functional>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace ys {
using json = nlohmann::ordered_json;
using Vec = std::vector<double>;
constexpr double NaN = std::numeric_limits<double>::quiet_NaN();
constexpr double INF = std::numeric_limits<double>::infinity();
inline const char* VERSION = "0.7.0";

// Error que se muestra al usuario. `campo` dice qué dato lo causó.
struct Error : std::runtime_error {
  std::string codigo, campo;
  Error(std::string c, std::string m, std::string f = "")
      : std::runtime_error(m), codigo(std::move(c)), campo(std::move(f)) {}
};

enum class Tipo { Numero, Entero, Opcion, Lista, Tabla, Texto };
struct Opcion {
  std::string id, nombre;
};
struct Columna {
  std::string id, nombre, unidad;
};

// Dato de entrada de un método: de aquí salen la validación, el formulario y el manual.
struct Entrada {
  std::string id, nombre, unidad;
  Tipo tipo = Tipo::Numero;
  double min = -INF, max = INF;
  json ejemplo;                   // valor de ejemplo; nunca se usa como valor de fábrica
  std::vector<Opcion> opciones;   // para Tipo::Opcion
  std::vector<Columna> columnas;  // para Tipo::Tabla
  bool sensible = false;          // manda en el resultado: exige origen
  bool opcional = false;
  bool habitual = false;  // el ejemplo es el valor de costumbre: el formulario lo trae puesto y se puede cambiar
  std::string cuando;     // "metodo=ajuste": solo se pide si otra entrada tiene ese valor
  std::string ayuda;
  Entrada& rango(double a, double b) {
    min = a;
    max = b;
    return *this;
  }
  Entrada& exige_origen() {
    sensible = true;
    return *this;
  }
  Entrada& si(std::string c) {
    cuando = std::move(c);
    return *this;
  }
  Entrada& nota(std::string a) {
    ayuda = std::move(a);
    return *this;
  }
  Entrada& usual() {
    habitual = true;
    return *this;
  }
  Entrada& puede_faltar() {
    opcional = true;
    return *this;
  }
};
inline Entrada numero(std::string id, std::string nombre, std::string unidad, double ej, double a, double b) {
  Entrada e;
  e.id = id;
  e.nombre = nombre;
  e.unidad = unidad;
  e.ejemplo = ej;
  e.min = a;
  e.max = b;
  return e;
}
inline Entrada entero(std::string id, std::string nombre, std::string unidad, int ej, double a, double b) {
  Entrada e = numero(id, nombre, unidad, ej, a, b);
  e.tipo = Tipo::Entero;
  e.ejemplo = ej;
  return e;
}
inline Entrada opcion(std::string id, std::string nombre, std::vector<Opcion> o, std::string ej = "") {
  Entrada e;
  e.id = id;
  e.nombre = nombre;
  e.tipo = Tipo::Opcion;
  e.ejemplo = ej.empty() ? o[0].id : ej;
  e.opciones = std::move(o);
  return e;
}
inline Entrada lista(std::string id, std::string nombre, std::string unidad, Vec ej, double a = -INF, double b = INF) {
  Entrada e;
  e.id = id;
  e.nombre = nombre;
  e.unidad = unidad;
  e.tipo = Tipo::Lista;
  if (!ej.empty()) e.ejemplo = ej;
  e.min = a;
  e.max = b;
  return e;
}
inline Entrada tabla(std::string id, std::string nombre, std::vector<Columna> c, std::vector<Vec> ej) {
  Entrada e;
  e.id = id;
  e.nombre = nombre;
  e.tipo = Tipo::Tabla;
  e.columnas = std::move(c);
  if (!ej.empty()) e.ejemplo = ej;
  return e;
}

inline Entrada texto(std::string id, std::string nombre, std::string ej) {  // una ecuación o un modelo escrito por el usuario
  Entrada e;
  e.id = id;
  e.nombre = nombre;
  e.tipo = Tipo::Texto;
  e.ejemplo = ej;
  return e;
}
struct Fuente {
  std::string texto, doi;
};
struct Ficha {
  std::string id, nombre, modulo, grupo, proposito, ecuacion;
  std::vector<Entrada> entradas;
  std::vector<std::string> supuestos, limites;
  std::vector<Fuente> fuentes;
  std::string version = "1.0";
};

struct Valor {
  std::string id, nombre, unidad;
  double v;
};
struct TablaR {
  std::string id, nombre;
  std::vector<Columna> columnas;
  std::vector<Vec> filas;
  std::vector<std::string> rotulos;
};
struct Aviso {
  std::string nivel, texto, campo;
};  // nivel: "grave", "aviso", "nota"
struct Paso {
  std::string que, formula, sustitucion;
};
// Gráfico sugerido: qué columnas de qué tabla se dibujan. La ventana y el informe lo pintan; aquí no hay dibujo.
struct SerieG {
  std::string columna, tipo;
  bool eje_invertido = false;
};  // tipo: "linea", "puntos", "barras", "banda_inf", "banda_sup"
struct Grafico {
  std::string titulo, tabla, x, escala_x = "lineal";
  std::vector<SerieG> series;
  struct Marca {  // un punto o una línea que conviene señalar; NaN en x o en y deja solo la otra línea
    double x, y;
    std::string texto;
  };
  std::vector<Marca> marcas{};
  std::vector<std::string> caja{};  // renglones para un recuadro dentro de la figura
  std::string eje_y{};
};  // escala_x: "lineal", "log", "gumbel", "clases", "fecha", "rosa", "loglog" (los dos ejes) o "semilog" (solo el vertical)
struct Resultado {
  std::vector<Valor> valores;
  std::deque<TablaR> tablas;  // deque: guardar una referencia a una tabla sigue siendo válido al añadir otra
  std::vector<Aviso> avisos;
  std::vector<Paso> pasos;
  std::vector<Grafico> graficos;
  std::string principal;  // id del valor que resume el resultado; vacío: el primero
  void da(std::string id, std::string n, std::string u, double v) { valores.push_back({id, n, u, v}); }
  void avisa(std::string nivel, std::string t, std::string campo = "") { avisos.push_back({nivel, t, campo}); }
  void paso(std::string q, std::string f, std::string s = "") { pasos.push_back({q, f, s}); }
  TablaR& tabla(std::string id, std::string n, std::vector<Columna> c) {
    tablas.push_back({id, n, c, {}, {}});
    return tablas.back();
  }
};

// Avance, cancelación y semilla de un cálculo largo.
struct Contexto {
  std::function<bool(double)> avance;  // devuelve false para cancelar
  std::uint64_t semilla = 20260101;
  void informa(double f) const {
    if (avance && !avance(f)) throw Error("cancelado", "El cálculo se canceló.");
  }
};

// Entradas ya validadas.
class Datos {
 public:
  json j;
  double num(const std::string& k) const { return j.at(k).get<double>(); }
  double num(const std::string& k, double si_falta) const { return tiene(k) ? num(k) : si_falta; }
  int ent(const std::string& k) const { return (int)std::lround(num(k)); }
  std::string op(const std::string& k) const { return j.at(k).get<std::string>(); }
  bool tiene(const std::string& k) const { return j.contains(k) && !j.at(k).is_null(); }
  Vec lista(const std::string& k) const;
  std::vector<Vec> tabla(const std::string& k) const;
  Vec col(const std::string& k, int c) const;
};

std::string cifra(double v, int sig = 5);  // número para texto, con cifras significativas
std::string sha256(const std::string& s);
}  // namespace ys
