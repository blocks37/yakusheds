# Manual de mantenimiento

Para quien va a cambiar YakuSheds. Supone que programa en Python y que está empezando con C++.

## La idea en una página

Todo cálculo es una función en C++ que recibe datos ya revisados y devuelve un resultado. Junto a la función va su **ficha**: qué datos pide, en qué unidades, en qué intervalo, de qué publicación sale y cuáles son sus límites.

De la ficha salen solos:

- la revisión de los datos,
- el formulario de la ventana,
- la ayuda de Python,
- la guía científica,
- la parte del informe que dice datos y fuentes.

Por eso **agregar un método no obliga a tocar la ventana**.

## Dónde está cada cosa

| Carpeta | Qué contiene | ¿Usa Qt? |
|---|---|---|
| `src/core` | Tipos, registro de métodos, validación, rutinas numéricas. `expresion`: lee las fórmulas que escribe el usuario | No |
| `src/statistics`, `meteorology`, `hydrology`, `groundwater`, `modeling` | Los métodos, varios archivos por carpeta: `hydrology/campo` son los aforos y cauces, `meteorology/lluvias` y `escenarios` las tormentas y el clima futuro, `statistics/datos` la estadística de la 0.5 y `modeling/propios` las ecuaciones del usuario | No |
| `src/geospatial` | `terreno`: abrir, D8, cuenca, capas. `productos`: morfología, mapas temáticos, estaciones. `limites`: INEI y NetCDF. `libro`: lee Excel | No, usa GDAL |
| `src/data` | CSV, calendario y `reconoce`: qué es cada columna de un archivo | No |
| `src/projects` | `proyecto`: archivo `.yks` y datos que pasan de un método a otro. `estudio`: las crecidas y los caudales que se calculan de una vez, con aforos o sin ellos. `series`: pone las series del proyecto como las pide cada método | No |
| `src/api` | Biblioteca C que usa Python | No |
| `src/cli` | Línea de órdenes y servicio para asistentes (`mcp`) | No |
| `src/visualization` | Mapa, láminas, 3D, gráficos, ecuaciones, colores, iconos | Sí |
| `src/reports` | `informe`: PDF, HTML y ODT. `oficina`: Word y Excel. `zip`: el archivo comprimido que usan los dos y el paquete | Sí |
| `src/ui` | Ventana y formularios | Sí |
| `python` | Módulo de Python | |
| `pruebas` | Pruebas y casos, con sus dos terrenos en `pruebas/datos` | |
| `datos` | Ejemplo del río Lurín y límites del INEI. `LEAME.txt` dice de dónde sale cada uno | |
| `docs` | Página web y manuales | |
| `instalador` | Instalador y compilación para Windows | |

**Regla que no se rompe:** en `ui`, `visualization` y `reports` no hay ecuaciones hidrológicas. Si necesita una cuenta nueva, es un método.

## C++ para quien viene de Python

| Python | Aquí |
|---|---|
| `x = 3.5` | `double x = 3.5;` |
| `lista = [1.0, 2.0]` | `Vec lista{1.0, 2.0};` |
| `lista.append(v)` | `lista.push_back(v);` |
| `len(lista)` | `lista.size()` |
| `for v in lista:` | `for (double v : lista)` |
| `x ** 0.3` | `std::pow(x, 0.3)` |
| `float("nan")`, `math.isnan(x)` | `NaN`, `std::isnan(x)` |
| `lambda t: a * t` | `[&](double t) { return a * t; }` |
| `raise ValueError("…")` | `throw Error("dato", "…", "campo");` |
| `f"{x:.5g}"` | `cifra(x)` |
| `scipy.optimize.brentq` | `raiz(f, a, b)` |
| `scipy.optimize.minimize` (Nelder-Mead) | `simplex(f, x0, paso)` |
| `np.interp` | `interpola(x, xs, ys)` |
| `scipy.stats.norm.ppf` | `normal_q(p)` |

Tres tropiezos frecuentes:

1. `1 / 3` es 0 en C++, porque son enteros. Escriba `1.0 / 3`.
2. Cada instrucción termina en `;`.
3. Después de cambiar un archivo hay que compilar otra vez: `cmake --build build`.

## Agregar un método, paso a paso

Se usa como ejemplo real `hid.fuller`, que pasa del caudal medio de un día al instantáneo. Puede ver el resultado en `src/hydrology/metodos.cpp`.

### 1. Leer la fuente

Consiga la publicación original. Anote la ecuación, las unidades y las cuencas con que se dedujo. Si solo tiene una copia de segunda mano, no siga.

### 2. Escribir la prueba primero

En `pruebas/referencia/genera.py`, programe el método otra vez, en Python y sin mirar el C++:

```python
caso("hid.fuller", dict(caudal_dia=46.1, area=375.354),
     dict(q=46.1 * (1 + 2.66 * 375.354**-.3)))
```

Si el libro trae un ejemplo resuelto, póngalo en `publicados.py` con el valor impreso y su tolerancia. Genere los casos:

```
python pruebas/referencia/genera.py
python pruebas/referencia/publicados.py
```

### 3. Escribir la función

En el `metodos.cpp` que corresponda:

```cpp
static Resultado fuller(const Datos& d, Contexto&) {
  Resultado r;
  double qd = d.num("caudal_dia"), A = d.num("area");
  double k = 1 + 2.66 / std::pow(A, 0.3);
  r.da("q", "Caudal máximo instantáneo", "m³/s", qd * k);
  r.da("razon", "Instantáneo entre medio del día", "", k);
  if (A < 10) r.avisa("aviso", "En cuencas de menos de 10 km² la razón crece mucho y la fórmula exagera.", "area");
  r.paso("Fuller", "Q = Qd·(1 + 2.66/A^0.3)", "Q = " + cifra(qd * k) + " m³/s");
  return r;
}
```

- `d.num`, `d.ent`, `d.op`, `d.lista` y `d.tabla` leen los datos. Ya llegan revisados.
- `r.da(id, nombre, unidad, valor)` agrega un resultado.
- `r.avisa(nivel, texto, campo)` avisa. Niveles: `nota`, `aviso` y `grave`. Un aviso `grave` marca el resultado como **No adoptar**.
- `r.paso(qué, fórmula, sustitución)` llena la pestaña Paso a paso. La sustitución lleva los números; la ventana la dibuja como ecuación.
- `r.tabla(...)` crea una tabla y `r.graficos.push_back(...)` dice qué columnas dibujar.

### 4. Inscribirlo con su ficha

Al final del mismo archivo, dentro de `inscribe_hydrology`:

```cpp
R.inscribe({"hid.fuller", "Caudal instantáneo desde el medio de un día: Fuller", M, "Caudal máximo",
            "Pasa del caudal máximo medio de un día al instantáneo cuando solo hay aforos diarios.",
            "Q = Qd·(1 + 2.66/A^0.3)",
            {numero("caudal_dia", "Caudal máximo medio de un día", "m³/s", 46.1, 0, 100000), AREA},
            {"La cuenca se parece a las de Estados Unidos con que se dedujo."},
            {"Es una fórmula de 1914 sin calibrar en el Perú: compárela con registros horarios si los hay."},
            {{"Fuller, W. E. (1914). Flood flows. Trans. ASCE, 77, 564-617.", ""}, CHOW}},
           fuller);
```

El orden es: identificador, nombre, módulo, grupo, para qué sirve, ecuación, datos, supuestos, límites y fuentes. En `numero`, los últimos tres valores son el ejemplo, el mínimo y el máximo.

El formulario sale vacío: el ejemplo solo se pone si el usuario lo pide. Si el ejemplo es el valor de costumbre, como λ = 0.2, agregue `.usual()` y saldrá puesto. Si el dato manda en el resultado, agregue `.exige_origen()`. No se pueden usar los dos a la vez.

Además de `numero`, hay `lista`, `tabla`, `opcion` y `texto`. Con `texto` el usuario escribe ecuaciones, que se leen con `Expresion`.

El método aparece solo en la hoja **Métodos** y en el buscador. Si además quiere un botón en la cinta, agregue su identificador a la lista que le toque en `Ventana::arma_cinta`, en `src/ui/ventana_cinta.cpp`.

### 5. Compilar y probar

```
cmake --build build
ctest --test-dir build --output-on-failure
```

Una prueba revisa que toda ficha esté completa, que su ejemplo corra y que el método tenga al menos un caso de referencia. Si falta algo, lo dice.

### 6. Enlazarlo con los demás

Si recibe un dato que ya da otro método, como el área, agregue el par en `datos_comunes()`, en `src/projects/proyecto.cpp`:

```cpp
{"hid.fuller", "area"},
```

### 7. Que se llene con las series

Si el método usa lluvia, ETP, temperatura o caudal, agréguelo en `llena_de_series()`, en `src/projects/series.cpp`. Una prueba corre cada método con lo que esa función le da.

### 8. Actualizar la documentación

```
python docs/herramientas/construye.py
```

La guía científica se rehace sola desde las fichas. Agregue una línea en `CAMBIOS.md`.

## Los siete requisitos de un método

Un método no se publica si le falta uno:

1. Se leyó la fuente original.
2. Declara unidades e intervalo de cada dato.
3. Revisa los datos y no pone valor de fábrica a los que mandan en el resultado.
4. Vive en un solo sitio, con identificador y versión.
5. Se comparó con una segunda implementación y, si existe, con un ejemplo publicado.
6. La tolerancia se escribió antes de comparar.
7. Sus límites producen avisos, no solo están en el manual.

Los métodos de esta versión cumplen del 2 al 7. El primero está pendiente: se programaron sin tener a la vista todas las publicaciones. Es la primera tarea de mantenimiento. Lleve la cuenta en [Validación](validacion.md).

## Cambiar un método que ya existe

- Si el resultado cambia, suba su versión: es el último campo de la ficha (`"1.1"`). Los informes viejos seguirán diciendo con qué versión se hicieron.
- No cambie el identificador de un método, de un dato ni de un resultado: los proyectos guardados los usan.
- Si corrige un error, agregue primero un caso que falle y después arréglelo.

## Pruebas

| Orden | Qué revisa |
|---|---|
| `build/pruebas` | Motor, proyecto, CSV. Compara con los casos de `pruebas/casos` |
| `build/pruebas-terreno` | Terreno: figuras de solución conocida y dos cuencas de Lima |
| `pytest pruebas/prueba_python.py` | Los mismos casos desde Python |
| `YakuSheds --prueba carpeta` | Recorrido por la ventana, con capturas |
| `ctest --test-dir build` | Las tres primeras juntas |

Cuando falla un caso, el mensaje dice el archivo, el número del caso, el método y los dos valores. Decida cuál está mal **mirando la fuente**. No cambie la tolerancia para que pase.

## Cambiar la ventana

- **Colores y letra:** `src/visualization/tema.cpp`. Hay dos paletas: `CLARO` y `NOCHE`.
- **Iconos:** `src/visualization/iconos_color.inc` los de color, en una cuadrícula de 24 × 24, e `iconos.inc` los de un trazo, en una de 20 × 20.
- **Logo:** `recursos/marca`. Son archivos SVG. El icono de Windows es `recursos/yakusheds.ico`.
- **Cinta:** `src/ui/ventana_cinta.cpp`. Cada hoja son grupos de botones grandes y chicos.
- **Mapa, cuencas y mapas temáticos:** `src/ui/ventana_mapa.cpp`. **Estaciones, límites y sistema de coordenadas:** `ventana_estaciones.cpp`. **Series y estudios:** `ventana_datos.cpp`. **Excel e incertidumbre:** `ventana_salidas.cpp`. **Puntos en lote, hojas por subcuenca, corregir un dato, paquete y enlaces oficiales:** `ventana_mas.cpp`.
- **Figuras, paso a paso, fuentes, guía y cuadros de ejemplo:** `src/ui/hojas.cpp`.
- **Láminas:** la página está en `src/ui/laminas.cpp` y el dibujo en `src/visualization/lamina.cpp`.
- **Formulario:** `src/ui/formulario.cpp`. Se arma desde la ficha; casi nunca hay que tocarlo.

Los cálculos corren fuera de la ventana con `tareas_->lanza(...)`. No llame al motor directamente desde un botón si puede tardar más de un instante.

## El archivo de proyecto

Un `.yks` es texto JSON. Puede abrirlo con cualquier editor.

| Clave | Contenido |
|---|---|
| `terreno` | Ruta del terreno, absoluta y relativa. El terreno no se copia dentro |
| `cuencas`, `activa` | Cada cuenca con su salida, sus medidas y su morfología, y cuál está en uso |
| `cuenca` | Copia de la que está en uso |
| `comunes` | Datos que comparten los métodos, con origen y nota |
| `series` | Series diarias y máximos anuales. Cada una guarda sus `correcciones` con el valor de antes y el motivo |
| `estudios` | Crecidas y caudales calculados de una vez |
| `estaciones`, `capas`, `puntos` | Estaciones con su valor, capas propias y puntos de interés |
| `membrete` | Empresa, logo y responsables del cajetín |
| `resultados` | Cada resultado con sus datos, su traza y su huella |
| `registro` | Historial |

Se escribe en un archivo temporal y después se reemplaza. Un corte de luz no daña el proyecto anterior.

Si cambia el formato, suba `version` en `Proyecto::nuevo` y escriba en `Proyecto::abre` cómo leer la anterior.

> Se usa JSON porque se puede leer y reparar a mano. Si algún día un proyecto pesa cientos de MB, conviene pasar a SQLite.

## Publicar una versión

1. Cambie el número en `CMakeLists.txt`, `src/core/tipos.h`, `python/pyproject.toml`, `python/yakusheds/__init__.py`, `recursos/yakusheds.rc`, `instalador/yakusheds.nsi`, `docs/index.html` y en los manuales que nombran el instalador.
2. Escriba los cambios en `CAMBIOS.md`.
3. Corra `ctest`. Todo debe pasar.
4. Rehaga los manuales: `python docs/herramientas/construye.py`.
5. Construya el instalador: `instalador/cruzada/construye.sh`.
6. Instálelo en un Windows limpio y corra `YakuSheds --prueba`.
7. Escriba el peso y la huella en la página web: `python instalador/publica.py instalador.exe datos.zip`.
8. Marque la versión y súbala: `git tag v0.7.0`, `git push --follow-tags`.
9. Suba el instalador y los datos del tutorial a la rama `descargas`, que solo tiene esos archivos, y cambie el nombre en los enlaces de `docs/index.html`. También puede usar **Releases, Draft a new release**; en ese caso los enlaces llevan `releases/download/` y la marca.

## La página web

La sirve GitHub Pages desde la carpeta `docs` de la rama `main`. Se enciende en el repositorio, en **Settings, Pages**: *Deploy from a branch*, `main`, `/docs`. Cada `git push` la actualiza en un par de minutos.

| Qué cambiar | Dónde |
|---|---|
| Textos, enlaces y orden de la portada | `docs/index.html`. Cada sección tiene su comentario o su `id` |
| PayPal y los QR de Yape y Plin | Las primeras líneas de `docs/estilo/portada.js`. Lo que quede vacío no sale |
| El contador de visitas | Las últimas líneas de `docs/estilo/portada.js`. El número lo guarda un servicio externo, Abacus |
| Colores, tamaños y pantallas chicas | `docs/estilo/portada.css`, con una parte por sección. Las letras y los colores de los manuales, en `tipos.css` y `manual.css` |
| Menú, avance lateral y entradas al bajar | `docs/estilo/portada.js` |
| Módulos, etapas, resultados y visor de capturas | `docs/estilo/secciones.js` |
| Explorador de métodos | `docs/estilo/explorador.js`. Sus datos, `metodos.js` y `fichas.js`, los escribe `construye.py` desde el programa |
| Gráficas | `docs/estilo/graficas.js`. Sus números, `datos.js`, los escribe `docs/herramientas/portada.py` con el Excel que exporta el programa |
| Manuales | Los `.md` de `docs/manuales`. Después corra `construye.py`, que rehace `docs/manual` y avisa de enlaces rotos, también en la portada |
| Imágenes | `docs/imagenes`, y `docs/imagenes/portada` para la portada. Son capturas del programa en WebP. Si cambia la ventana, reemplácelas con el mismo nombre y tamaño |

Las capas que se separan en la primera pantalla (`capa-terreno`, `capa-rios`, `capa-limite` y `capa-relieve`) son la misma captura con una sola capa encendida. Su lugar sobre la ventana está en porcentajes, en la parte 4 de `portada.css`. La red de ríos sale de `docs/estilo/lurin.js`, sacada del terreno del ejemplo.

Para verla en su computadora antes de subirla: `python -m http.server -d docs` y abra `http://localhost:8000`.

## Trabajar con Git

Lo mínimo:

```
git status                       qué cambió
git switch -c metodo-kostiakov   trabajar aparte
git add -A
git commit -m "Agrega Kostiakov"
git push -u origin metodo-kostiakov
```

GitHub ofrece entonces abrir una propuesta (*pull request*). El archivo `.github/workflows/pruebas.yml` compila y prueba cada cambio en Linux. Todavía no se ha ejecutado: la primera vez revise que termine bien.

Cómo recibir cambios de otras personas está en `CONTRIBUTING.md`.

## Rutina

| Cada cuánto | Qué hacer |
|---|---|
| Ahora, una vez | Cotejar cada ecuación de la guía científica con su publicación |
| Con cada cambio | `ctest` |
| Cada mes | Copia de seguridad del repositorio |
| Cada seis meses | Revisar versiones nuevas de Qt, GDAL y PROJ. Actualizar solo si arreglan algo que le afecta, y repetir todas las pruebas |
| Cuando cambie una norma | Revisar los métodos que la citan |

## Licencias

- **El código** es Apache 2.0: se puede usar, cambiar, repartir y vender, conservando `LICENSE` y `NOTICE`. Quien envía un cambio lo entrega con esa misma licencia.
- **Datos.** No son Apache 2.0. Las citas completas están en `datos/LEAME.txt`.

| Dato | Licencia |
|---|---|
| Terreno del Lurín, SRTMGL1 | Sin restricciones |
| Series diarias, CAMELS-PE 2.0 | CC BY 4.0: se cita la fuente |
| Máximos anuales de lluvia, PISCOp 3.0 | GPL 3.0 o posterior: quien reparta ese archivo mantiene esa licencia. No alcanza al programa |
| Límites políticos, INEI | Se cita la fuente. Falta que el INEI confirme por escrito que se pueden redistribuir |
| Terrenos de prueba, Copernicus GLO-30 | Con su aviso. No van en el instalador |

- No agregue bibliotecas con licencia GPL ni datos de «solo uso no comercial»: cambiarían lo que otros pueden hacer con el programa.
- Qt se usa con licencia LGPL. Debe entregarse como DLL separadas y con su licencia, como hace el instalador. No enlace Qt de forma estática. No use Qt Charts: su licencia es GPL o comercial.
- Las demás bibliotecas son MIT, BSD, Boost o dominio público. Los textos están en `licencias`.
- La tipografía de la web y de los manuales es Archivo, de Omnibus-Type, con licencia OFL.
- No copie código, textos ni iconos de otros programas. Programe desde las publicaciones.

## Problemas conocidos

- Los tipos de tormenta SCS se transcribieron de tablas publicadas y solo se comprobó que sean continuos y sumen 1. Coteje los números con el libro antes de usarlos en un estudio.
- El mapa se dibuja con el procesador, en varios hilos. Un terreno de 7200 × 7200 celdas llegó a 2.5 GB de memoria en la prueba de la 0.4. El ejemplo del Lurín usa unos 335 MB.
- HBV, el modelo de tanques y TOPMODEL solo se compararon con una segunda implementación propia.
- **Referencias colgadas.** No recorra con `for` algo que devuelve una función, como `r.value("origenes", json::object()).items()`: guárdelo antes en una variable. Fue el error más repetido al hacer la 0.5. Lo mismo al agregar una clave a un `json`: mueve las demás.
- **La rueda del ratón** no cambia listas ni números: la clase `Aplicacion`, en `src/ui/main.cpp`, la pasa al panel. Ahí mismo se atrapan los fallos no previstos, para que no cierren la ventana. Uno así sigue siendo un error: corríjalo.
- El PDSI autocalibrado se acerca a la versión de referencia, pero no coincide cifra a cifra.
- Lo que falta comprobar está en [Validación](validacion.md).
