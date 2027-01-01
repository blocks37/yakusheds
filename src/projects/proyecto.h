// YakuSheds · Proyecto: un archivo .yks en texto (JSON) con el terreno, la cuenca, las series y los resultados.
#pragma once
#include <filesystem>
#include "../core/registro.h"
namespace ys {
// Un dato que pasa de un método a otro: quién lo produce y qué campo lo recibe.
struct DatoComun {
  std::string id, nombre;
  std::vector<std::pair<std::string, std::string>> destinos;
};  // {método, campo}
const std::vector<DatoComun>& datos_comunes();
std::string dato_de_campo(const std::string& metodo, const std::string& campo);  // id del dato común, o vacío
// Qué puede aportar un resultado al proyecto: {dato, etiqueta, valor}
struct Aporte {
  std::string dato, etiqueta;
  json valor;
};
std::vector<Aporte> aportes(const json& resultado);

class Proyecto {
 public:
  json j;
  std::string ruta;
  bool cambiado = false;
  static Proyecto nuevo(const std::string& nombre);
  static Proyecto abre(const std::string& ruta);
  void guarda(const std::string& ruta);
  std::string terreno() const;  // ruta absoluta del terreno, o vacío
  void pon_terreno(const std::string& ruta, const json& ficha);
  // Varias cuencas por proyecto. La activa llena los datos comunes y es la que usan los métodos y el informe.
  std::string agrega_cuenca(const json& cuenca, double x, double y, double umbral, const std::string& nombre = "");
  void cambia_cuenca(const std::string& id, const json& cuenca, double umbral);  // mismo punto, otra red
  void activa_cuenca(const std::string& id);                                     // vacío: ninguna
  void quita_cuenca(const std::string& id);
  json* cuenca(const std::string& id);
  std::string activa() const { return j.value("activa", ""); }
  void pon_comun(const std::string& dato, const json& v, const std::string& origen, const std::string& nota);
  json comun(const std::string& dato) const;      // {v, origen, nota} o null
  json rellena(const std::string& metodo) const;  // campos del método que ya están en el proyecto
  std::string agrega(const json& entradas, const json& resultado,
                     const std::string& nota = "");  // devuelve el id del resultado
  void cambia(const std::string& id, const json& entradas, const json& resultado);  // calcular otra vez el mismo
  void quita(const std::string& id);
  const json* resultado(const std::string& id) const;
  std::string estado(const json& guardado) const;  // el del cálculo, o "desactualizado" si cambió un dato común que usó
  void quita_serie(int i);
  void agrega_serie(const std::string& nombre, const std::string& unidad, int inicio, const Vec& v);
  void anota(const std::string& texto);  // historial
  // Deshacer y rehacer: guarda copias del contenido
  void recuerda();
  void olvida() { antes_.clear(), despues_.clear(); }  // tras cambiar el sistema de coordenadas no se puede volver atrás
  bool deshace();
  bool rehace();
  bool puede_deshacer() const { return !antes_.empty(); }
  bool puede_rehacer() const { return !despues_.empty(); }

 private:
  void vuelca(const json& cuenca);
  // Un paso de deshacer guarda cada parte del proyecto por separado. La que no cambió se comparte con el paso anterior
  using Parte = std::shared_ptr<const std::vector<std::uint8_t>>;
  using Foto = std::vector<std::pair<std::string, Parte>>;
  std::vector<Foto> antes_, despues_;
  Foto toma() const;
  void vuelve(const Foto& f);
};
std::string ahora();                                    // fecha y hora local, ISO 8601
std::filesystem::path camino(const std::string& utf8);  // rutas con tildes también en Windows
}  // namespace ys
