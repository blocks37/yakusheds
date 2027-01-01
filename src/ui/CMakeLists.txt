set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
find_package(Qt6 REQUIRED COMPONENTS Widgets Svg Network)
add_executable(YakuSheds WIN32
  main.cpp ventana.cpp ventana_cinta.cpp ventana_salidas.cpp ventana_mas.cpp cinta.cpp cinta.h hojas.cpp hojas.h ventana_mapa.cpp ventana_estaciones.cpp ventana_datos.cpp ventana.h ajustes.cpp ajustes.h tablero.cpp tablero.h
  laminas.cpp laminas.h formulario.cpp formulario.h vista_resultado.cpp vista_resultado.h tareas.cpp tareas.h
  ../visualization/tema.cpp ../visualization/formula.cpp ../visualization/formula.h ../visualization/grafica.cpp ../visualization/grafica.h ../visualization/mapa.cpp ../visualization/mapa.h
  ../visualization/pintor.cpp ../visualization/teselas.cpp ../visualization/teselas.h ../visualization/lamina.cpp
  ../visualization/vista3d.cpp ../visualization/vista3d.h
  ../reports/informe.cpp ../reports/oficina.cpp ../reports/zip.h ${CMAKE_SOURCE_DIR}/recursos/recursos.qrc)
target_link_libraries(YakuSheds PRIVATE motor terreno Qt6::Widgets Qt6::Svg Qt6::Network)
target_compile_definitions(YakuSheds PRIVATE YS_FUENTE="${CMAKE_SOURCE_DIR}")
if(NOT MSVC)
  target_compile_options(YakuSheds PRIVATE -Wall -Wextra -Wno-missing-field-initializers)
endif()
if(WIN32)
  target_sources(YakuSheds PRIVATE ${CMAKE_SOURCE_DIR}/recursos/yakusheds.rc)
endif()
