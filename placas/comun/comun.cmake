# El chasis que comparten las placas con un 68000 o un Z80 como CPU principal (placas/comun): el cargador de ROM por regiones, el volcado del oráculo, el
# estado guardado, el planificador y el programa que corre el juego sin ventana. Lo incluye el .cmake de cada placa o el CMakeLists.txt de un
# juego con placa propia, después de nucleos/nucleos.cmake:
#
#   include("${RAIZ}/placas/comun/comun.cmake")
#   arcade_chasis(mijuego_core)
#   arcade_run(mijuegorun mijuego_core tools/mijuegorun.c)
#
# Un juego con otra CPU (Simpsons) toma solo la descripción de su máquina y de sus sets: arcade_descripcion(mijuego_core).
include_guard(GLOBAL)

# Lo que se le dice a CMake para preparar un juego, igual en todos: es lo que pasa el programa `arcade` (arcade/). La carpeta de
# ROM es la misma que recibe el juego. `set_` es el que se recompila si no se dice otro
function(arcade_opciones set_)
  set(ARCADE_ROMS "" CACHE PATH "Carpeta del set padre, con cada clon en su subcarpeta: con ella se genera el código recompilado")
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
# principal es el 68000; arcade_chasis(mijuego_core Z80) la cambia (src/cpu.h)
function(arcade_chasis objetivo)
  set(carpeta "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src")
  arcade_descripcion(${objetivo})
  if("Z80" IN_LIST ARGN)
    target_compile_definitions(${objetivo} PUBLIC PLACA_CPU_Z80)
    # metrica.h, que es de las dos CPU, está con el 68000
    target_include_directories(${objetivo} PUBLIC "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../nucleos/m68k")
  endif()
  target_sources(${objetivo} PRIVATE "${carpeta}/roms.c" "${carpeta}/oraculo.c" "${carpeta}/estado_placa.c"
    "${carpeta}/planificador.c")
  arcade_nucleos(${objetivo} crc32 estado png sha1)
endfunction()

# El programa que corre el juego sin ventana: el main común (src/run.c), las fuentes donde la placa define su run_placa
# (src/run.h) y la biblioteca de la placa
function(arcade_run nombre nucleo)
  add_executable(${nombre} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/run.c" ${ARGN})
  target_link_libraries(${nombre} PRIVATE ${nucleo})
endfunction()
