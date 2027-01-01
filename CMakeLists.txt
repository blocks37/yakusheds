# YakuSheds · Juan Pablo Sebastián Chavarría Castillo
cmake_minimum_required(VERSION 3.21)
project(YakuSheds VERSION 0.7.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(YS_SIG "Módulo de terreno (necesita GDAL)" ON)
option(YS_VENTANA "Programa con ventana (necesita Qt 6 y YS_SIG)" ON)
option(YS_PRUEBAS "Compilar las pruebas" ON)

find_package(nlohmann_json REQUIRED)
find_path(BOOST_MATH_INCLUDE boost/math/distributions/normal.hpp REQUIRED)

# --- Motor: sin ventana y sin Qt
add_library(motor STATIC
  src/core/registro.cpp src/core/numerico.cpp src/core/expresion.cpp
  src/statistics/distribuciones.cpp src/statistics/metodos.cpp src/statistics/extremos.cpp src/statistics/datos.cpp
  src/meteorology/metodos.cpp src/meteorology/clima.cpp src/meteorology/sequias.cpp src/meteorology/lluvias.cpp src/meteorology/escenarios.cpp src/hydrology/metodos.cpp src/hydrology/procesos.cpp src/hydrology/nieve.cpp src/hydrology/gestion.cpp src/hydrology/campo.cpp
  src/groundwater/metodos.cpp src/groundwater/balance.cpp src/modeling/metodos.cpp src/modeling/mensual.cpp src/modeling/modelos.cpp src/modeling/busca.cpp src/modeling/incertidumbre.cpp src/modeling/propios.cpp
  src/data/csv.cpp src/data/reconoce.cpp src/projects/proyecto.cpp src/projects/estudio.cpp src/projects/series.cpp)
target_include_directories(motor PUBLIC src PRIVATE ${BOOST_MATH_INCLUDE})
target_link_libraries(motor PUBLIC nlohmann_json::nlohmann_json)
if(MSVC)
  target_compile_options(motor PUBLIC /utf-8 /W3)
else()
  target_compile_options(motor PRIVATE -Wall -Wextra -Wno-missing-field-initializers)
endif()

if(YS_SIG)
  find_package(GDAL REQUIRED)
  add_library(terreno STATIC src/geospatial/terreno.cpp src/geospatial/productos.cpp src/geospatial/limites.cpp src/geospatial/libro.cpp)
  target_link_libraries(terreno PUBLIC motor GDAL::GDAL)
endif()

# --- Biblioteca C, línea de órdenes
add_library(yakusheds SHARED src/api/yakusheds.cpp)
set_target_properties(yakusheds PROPERTIES PREFIX "lib")  # el mismo nombre con cualquier compilador
target_compile_definitions(yakusheds PRIVATE YS_CONSTRUYE)
target_include_directories(yakusheds INTERFACE src/api)
target_link_libraries(yakusheds PRIVATE motor)
if(YS_SIG)
  target_compile_definitions(yakusheds PRIVATE YS_SIG)
  target_link_libraries(yakusheds PRIVATE terreno)
endif()
add_executable(yakusheds-cli src/cli/main.cpp src/cli/mcp.cpp)
target_link_libraries(yakusheds-cli PRIVATE yakusheds motor)

# --- Ventana
if(YS_VENTANA AND YS_SIG)
  add_subdirectory(src/ui)
endif()

# --- Pruebas
if(YS_PRUEBAS)
  enable_testing()
  find_package(doctest REQUIRED)
  add_executable(pruebas pruebas/motor.cpp)
  target_link_libraries(pruebas PRIVATE motor doctest::doctest)
  target_compile_definitions(pruebas PRIVATE CASOS="${CMAKE_SOURCE_DIR}/pruebas/casos" DATOS="${CMAKE_SOURCE_DIR}/datos")
  add_test(NAME motor COMMAND pruebas)
  if(YS_SIG)
    add_executable(pruebas-terreno pruebas/terreno.cpp)
    target_link_libraries(pruebas-terreno PRIVATE terreno doctest::doctest)
    target_compile_definitions(pruebas-terreno PRIVATE DATOS="${CMAKE_SOURCE_DIR}/datos")
    add_test(NAME terreno COMMAND pruebas-terreno)
  endif()
  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_FOUND)
    add_test(NAME python COMMAND ${Python3_EXECUTABLE} -m pytest -q ${CMAKE_SOURCE_DIR}/pruebas/prueba_python.py)
    set_tests_properties(python PROPERTIES ENVIRONMENT "YAKUSHEDS_DLL=$<TARGET_FILE_DIR:yakusheds>")
  endif()
endif()
