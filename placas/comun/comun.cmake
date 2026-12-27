# El chasis que comparten las placas (placas/comun): el cargador de ROM por regiones, el volcado del oráculo, el estado guardado, el
# planificador y el programa que corre el juego sin ventana. La CPU principal es un 68000, un Z80, la CPU Konami o un 6809. Lo incluye el
# .cmake de cada placa o el CMakeLists.txt de un juego con placa propia, después de nucleos/nucleos.cmake:
#
#   include("${RAIZ}/placas/comun/comun.cmake")
#   arcade_chasis(mijuego_core)
#   arcade_run(mijuegorun mijuego_core tools/mijuegorun.c)
include_guard(GLOBAL)

# Lo que se le dice a CMake para preparar un juego, igual en todos: es lo que pasa el programa `arcade` (arcade/). La carpeta de
# ROM es la misma que recibe el juego. `set_` es el que se recompila si no se dice otro
function(arcade_opciones set_)
  set(ARCADE_ROMS "" CACHE PATH "Carpeta del set padre, con cada clon en su subcarpeta, o la que tiene los .zip: con ella se genera el código recompilado")
  set(ARCADE_SET "${set_}" CACHE STRING "Set del que se genera el código recompilado")
  # Un build de antes las tenía con el nombre de cada juego, y sin este aviso se quedaría con el intérprete sin decir nada
  get_cmake_property(viejas CACHE_VARIABLES)
  list(FILTER viejas INCLUDE REGEX "^[A-Z0-9]+_ROMS$")
  list(REMOVE_ITEM viejas ARCADE_ROMS)
  foreach(v ${viejas})
    if(NOT "${${v}}" STREQUAL "")
      message(WARNING "${v} ya no se usa: ahora es ARCADE_ROMS (la carpeta del set padre), igual en todos los juegos")
    endif()
  endforeach()
endfunction()

# El cuadro con el código recompilado, para el DESPACHADOR de arcade_recompilado (nucleos/nucleos.cmake)
set(ARCADE_DESPACHADOR "${CMAKE_CURRENT_LIST_DIR}/src/planificador_recomp.c")

# La descripción de un juego (src/arcade_maquina.h), que piden la ventana común y los programas sin ella
function(arcade_descripcion objetivo)
  set(carpeta "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src")
  target_sources(${objetivo} PRIVATE "${carpeta}/arcade_maquina.c")
  target_include_directories(${objetivo} PUBLIC "${carpeta}")
endfunction()

# Agrega el chasis a la biblioteca de una placa, con los núcleos que usa: no hay que repetirlos en su arcade_nucleos. La CPU
# principal es el 68000; arcade_chasis(mijuego_core Z80), o Konami, o M6809, la cambia (src/cpu.h)
function(arcade_chasis objetivo)
  set(carpeta "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src")
  arcade_descripcion(${objetivo})
  if(ARGN)
    string(TOUPPER "PLACA_CPU_${ARGN}" macro)
    target_compile_definitions(${objetivo} PUBLIC ${macro})
    # metrica.h, que es de todas, está con el 68000
    target_include_directories(${objetivo} PUBLIC "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../nucleos/m68k")
  endif()
  target_sources(${objetivo} PRIVATE "${carpeta}/roms.c" "${carpeta}/oraculo.c" "${carpeta}/estado_placa.c"
    "${carpeta}/planificador.c")
  arcade_nucleos(${objetivo} crc32 estado png sha1 zip)
endfunction()

# Para una placa con varias CPU que comparten memoria o se esperan una a otra: el reparto del tiempo entre ellas (src/reparto.h)
function(arcade_reparto objetivo)
  target_sources(${objetivo} PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/reparto.c")
endfunction()

# El programa que corre el juego sin ventana: el main común (src/run.c), las fuentes donde la placa define su run_placa
# (src/run.h) y la biblioteca de la placa
function(arcade_run nombre nucleo)
  add_executable(${nombre} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/run.c" ${ARGN})
  target_link_libraries(${nombre} PRIVATE ${nucleo})
endfunction()
