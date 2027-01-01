// YakuSheds · Registro de métodos: un identificador, una implementación.
#pragma once
#include "tipos.h"
namespace ys {
using Funcion = std::function<Resultado(const Datos&, Contexto&)>;
struct Metodo {
  Ficha ficha;
  Funcion f;
};

class Registro {
 public:
  static Registro& uno();
  void inscribe(Ficha f, Funcion fn);
  const Metodo& busca(const std::string& id) const;
  bool hay(const std::string& id) const;
  const std::vector<Metodo>& todos() const { return m_; }
  // Valida, calcula y devuelve el resultado con su traza.
  json ejecuta(const std::string& id, const json& datos, Contexto ctx = {}) const;
  json ficha(const std::string& id) const;
  json ejemplo(const std::string& id) const;  // datos de ejemplo, con origen
 private:
  std::vector<Metodo> m_;
  std::map<std::string, size_t> i_;
};
json ficha_json(const Ficha&);
json resultado_json(const Resultado&);
Datos valida(const Ficha&, const json& datos, json& origenes, std::vector<Aviso>& avisos);

// Cada módulo inscribe sus métodos aquí.
void inscribe_statistics(Registro&);
void inscribe_meteorology(Registro&);
void inscribe_clima(Registro&);
void inscribe_sequias(Registro&);
void inscribe_extremos(Registro&);
void inscribe_hydrology(Registro&);
void inscribe_procesos(Registro&);
void inscribe_nieve(Registro&);
void inscribe_gestion(Registro&);
void inscribe_groundwater(Registro&);
void inscribe_balance_sub(Registro&);
void inscribe_modeling(Registro&);
void inscribe_mensual(Registro&);
void inscribe_campo(Registro&);       // aforos, cauces, hidrogramas de campo y pérdidas
void inscribe_lluvias(Registro&);     // pluviógrafo, IDF propia, riego y espejos de agua
void inscribe_datos(Registro&);       // histogramas, regresiones, cópulas, pronóstico y series sintéticas
void inscribe_escenarios(Registro&);  // satélite, sesgo, cambio climático, El Niño
void inscribe_propios(Registro&);     // ecuaciones y modelos del usuario, control, años secos y traslado
}  // namespace ys
