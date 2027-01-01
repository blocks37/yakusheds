# YakuSheds

Programa gratuito y de código libre para hacer estudios hidrológicos de cuencas en Windows. Delimita la cuenca, analiza lluvias y caudales, calcula crecidas, calibra modelos y arma las láminas y el informe. Funciona sin internet.

**[Página web](https://blocks37.github.io/yakusheds/)** · **[Descargar](https://github.com/blocks37/yakusheds/releases/latest)** · **[Tutorial](https://blocks37.github.io/yakusheds/manual/tutorial-antapucro.html)** · **[Manual](https://blocks37.github.io/yakusheds/manual/manual-de-usuario.html)**

![La cuenca del río Lurín en la estación Antapucro](docs/imagenes/web-cuenca.webp)

*English: free and open-source watershed hydrology software for Windows: basin delineation, design floods, rainfall-runoff calibration, maps and reports. Interface and manuals in Spanish.*

## Qué hace

- **Cuenca.** Un clic en el río y salen el límite, la red, la morfología, el tiempo de concentración y 24 mapas temáticos, también en 3D.
- **Series.** Lee CSV y Excel, reconoce cada columna y avisa de huecos, saltos y tendencias.
- **Crecidas.** De los máximos de lluvia al hidrograma: doce distribuciones, IDF, tormenta, número de curva y tránsito.
- **Caudales.** Siete modelos diarios calibrados y comprobados con años distintos. También sin estación de aforo.
- **157 métodos** de hidrología, meteorología, estadística, agua subterránea y modelación. Cada uno con su ecuación, sus límites y su fuente.
- **Láminas a escala e informe** en PDF, Word, Excel y web, con las cuentas paso a paso.
- **Python:** los mismos cálculos desde un script.

![Crecidas de diseño](docs/imagenes/hidrogramas.webp)

## Cuánto confiar

Se probó con caudales medidos en un solo río, el Lurín. HBV da un KGE de 0.70 en años que no usó para calibrarse; otros modelos fallan ahí y el programa lo dice. 141 métodos coinciden con una segunda implementación, pero falta cotejar varias ecuaciones con su publicación original. Está todo en [Validación](docs/manuales/validacion.md) y [Calibración con aforos](docs/manuales/calibracion-lurin.md).

El programa se entrega sin garantía. Quien firma un estudio responde por él.

## Documentación

| Para | Leer |
|---|---|
| Aprender con un caso real | [Tutorial del río Lurín](docs/manuales/tutorial-antapucro.md) |
| Saber qué hace cada botón | [Manual de la interfaz](docs/manuales/manual-de-usuario.md) |
| Instalarlo | [Instalación](docs/manuales/instalacion.md) |
| Saber qué ecuación usa | [Guía científica](docs/manuales/guia-cientifica.md) |
| Saber qué falta comprobar | [Validación](docs/manuales/validacion.md) |
| Usarlo desde Python | [Python](docs/manuales/python.md) |
| Cambiarlo o agregar un método | [Mantenimiento](docs/manuales/manual-de-mantenimiento.md) |
| Compilarlo | [Compilación](docs/manuales/compilacion.md) |

## Compilar

C++20, Qt 6 y GDAL. En Ubuntu 24.04:

```
sudo apt install build-essential cmake ninja-build qt6-base-dev libqt6svg6-dev libgdal-dev nlohmann-json3-dev doctest-dev libboost-math-dev
cmake -S . -B build -G Ninja && cmake --build build && ctest --test-dir build
build/src/ui/YakuSheds
```

El instalador de Windows se arma desde Ubuntu: vea [Compilación](docs/manuales/compilacion.md).

## Ayudar

Lo que más falta hace es **probarlo en otras cuencas con caudal medido** y **cotejar las ecuaciones con sus publicaciones**. Empiece por [CONTRIBUTING.md](CONTRIBUTING.md).

## Licencia

Código: [Apache 2.0](LICENSE). Puede usarlo, cambiarlo, repartirlo y venderlo si conserva los avisos de autoría.

Los datos de ejemplo tienen sus propias licencias (SRTM sin restricciones, CAMELS-PE 2.0 con CC BY 4.0, PISCOp 3.0 con GPL 3.0, límites del INEI). Están en [datos/LEAME.txt](datos/LEAME.txt).

Autor: Juan Pablo Sebastián Chavarría Castillo, Lima, Perú. *Yaku* es «agua» en quechua.
