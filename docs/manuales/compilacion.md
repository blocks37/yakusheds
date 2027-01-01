# Compilar YakuSheds

Hay dos caminos. El primero es cómodo para programar cada día. El segundo es el que se usó para construir el instalador 0.7.0.

## Camino 1: en Windows, con MSYS2

> Los paquetes se comprobaron en el catálogo de MSYS2. La receta completa todavía no se ha corrido en un Windows real: si algún paso falla, anótelo aquí.

1. Instale MSYS2 desde <https://www.msys2.org> y abra la terminal **UCRT64**.
2. Instale las herramientas:

```
pacman -Syu
pacman -S --needed git mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,qt6-base,qt6-svg,gdal,boost,nlohmann-json,doctest,nsis,python,python-pytest,python-numpy}
```

3. Compile y pruebe:

```
cd /c/ruta/yakusheds
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
build/src/ui/YakuSheds.exe
```

Ejecute el programa desde esa terminal: ahí están las DLL. Para hacer un instalador pequeño use el camino 2, porque el GDAL de MSYS2 trae muchas bibliotecas que YakuSheds no usa.

Puede editar con Visual Studio Code (extensiones C/C++ y CMake Tools) o con Qt Creator.

## Camino 2: instalador para Windows desde Ubuntu 24.04

Sirve en un equipo con Ubuntu o dentro de Windows con WSL (`wsl --install -d Ubuntu-24.04`).

```
sudo apt install build-essential cmake ninja-build git curl tcl sqlite3 nsis wine g++-mingw-w64-x86-64-posix mingw-w64-tools nlohmann-json3-dev doctest-dev libboost-math-dev python3-markdown python3-pil
instalador/cruzada/construye.sh
```

La primera vez compila Qt, SQLite, PROJ, HDF5, netCDF y GDAL. Tarda más de dos horas con dos núcleos. Después solo compila lo que cambió. El instalador queda en `~/yakusheds-cruzada`.

> Los pasos de HDF5, netCDF y Expat se corrieron sueltos y después se pasaron al guion. El guion completo no se ha vuelto a correr desde cero: si alguno falla, anótelo aquí.

## Compilar en Linux para probar

Es lo más rápido para correr las pruebas:

```
sudo apt install build-essential cmake ninja-build qt6-base-dev libqt6svg6-dev libgdal-dev nlohmann-json3-dev doctest-dev libboost-math-dev python3-pytest
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build
```

## Opciones

| Opción | Por omisión | Para qué |
|---|---|---|
| `-DYS_VENTANA=OFF` | ON | Solo el motor, la biblioteca y la línea de órdenes. No pide Qt |
| `-DYS_SIG=OFF` | ON | Sin módulo de terreno. No pide GDAL |
| `-DYS_PRUEBAS=OFF` | ON | Sin pruebas |
