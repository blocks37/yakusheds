/* YakuSheds · Interfaz C del motor.
 * Todo entra y sale como texto JSON en UTF-8. La usan Python, la línea de órdenes y cualquier otro programa.
 * Cada texto devuelto se libera con ys_libera().
 * Respuesta: {"ok": true, "resultado": ...} o {"ok": false, "error": {"codigo", "mensaje", "campo"}}. */
#ifndef YAKUSHEDS_H
#define YAKUSHEDS_H
#if defined(_WIN32) && defined(YS_CONSTRUYE)
#define YS_API __declspec(dllexport)
#elif defined(_WIN32) && defined(YS_DLL)
#define YS_API __declspec(dllimport)
#elif defined(__GNUC__)
#define YS_API __attribute__((visibility("default")))
#else
#define YS_API
#endif
#ifdef __cplusplus
extern "C" {
#endif
typedef int (*ys_avance)(double fraccion, void* dato); /* devuelve 0 para cancelar */
YS_API char* ys_version(void);                          /* versión del motor, de GDAL y si trae SIG */
YS_API char* ys_metodos(void);                          /* id, nombre, módulo y grupo de cada método */
YS_API char* ys_ficha(const char* id);                  /* entradas, unidades, intervalos, ecuación, límites y fuentes */
YS_API char* ys_ejemplo(const char* id);                /* datos de ejemplo listos para ys_calcular */
YS_API char* ys_calcular(const char* id, const char* datos, unsigned long long semilla, ys_avance avance, void* dato);
/* Incertidumbre de cualquier método: {"metodo", "datos", "salida"?, "analisis": "monte_carlo"|"morris"|"sobol", "n"?, "limite"?, "variables": [{"id", "dist", "a", "b", "c"?}]} */
YS_API char* ys_incertidumbre(const char* pedido, unsigned long long semilla, ys_avance avance, void* dato);
/* Cuenca: {"terreno", "x", "y", "radio"?, "umbral_km2"?, "celda"?, "propuesta"?, "exporta": [rutas]?}. Las coordenadas van en el sistema del terreno; con "grados": true, x es longitud e y latitud. */
YS_API char* ys_cuenca(const char* pedido, ys_avance avance, void* dato);
YS_API void ys_carpeta_datos(const char* carpeta);      /* carpeta con proj.db */
YS_API void ys_libera(char* texto);
#ifdef __cplusplus
}
#endif
#endif
