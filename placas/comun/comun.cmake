# El chasis que comparten las placas con 68000 (placas/comun): el cargador de ROM por regiones, el volcado del oráculo, el
# estado guardado y el programa que corre el juego sin ventana. Lo incluye el .cmake de cada placa o el CMakeLists.txt de un
# juego con placa propia, después de nucleos/nucleos.cmake:
#
#   include("${RAIZ}/placas/comun/comun.cmake")
#   arcade_chasis(mijuego_core)
#   arcade_run(mijuegorun mijuego_core tools/mijuegorun.c)
#
# Un juego con otra CPU (Simpsons) toma solo la descripción de su máquina y de sus sets: arcade_descripcion(mijuego_core).
include_guard(GLOBAL)

# La descripción de un juego (src/arcade_maquina.h), que piden la ventana común y los programas sin ella
function(arcade_descripcion objetivo)
  set(carpeta "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src")
  target_sources(${objetivo} PRIVATE "${carpeta}/arcade_maquina.c")
  target_include_directories(${objetivo} PUBLIC "${carpeta}")
endfunction()

# Agrega el chasis a la biblioteca de una placa, con los núcleos que usa: no hay que repetirlos en su arcade_nucleos
function(arcade_chasis objetivo)
  set(carpeta "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src")
  arcade_descripcion(${objetivo})
  target_sources(${objetivo} PRIVATE "${carpeta}/roms.c" "${carpeta}/oraculo.c" "${carpeta}/estado_placa.c")
  arcade_nucleos(${objetivo} crc32 estado png sha1)
endfunction()

# El programa que corre el juego sin ventana: el main común (src/run.c), las fuentes donde la placa define su run_placa
# (src/run.h) y la biblioteca de la placa
function(arcade_run nombre nucleo)
  add_executable(${nombre} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/run.c" ${ARGN})
  target_link_libraries(${nombre} PRIVATE ${nucleo})
endfunction()
