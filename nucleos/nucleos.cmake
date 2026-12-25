# Lo que comparte el build de los juegos: los núcleos por su nombre y el código recompilado de la CPU principal. Lo incluye el .cmake de
# cada placa (placas/*/*.cmake) o el CMakeLists.txt de un juego con placa propia:
#
#   include("${RAIZ}/nucleos/nucleos.cmake")
#   arcade_nucleos(mijuego_core crc32 m68k png sha1 z80)
#   arcade_recompilador(mijuegorecomp mijuego_core tools/mijuegorecomp.c)
#   arcade_recompilado(mijuego_recompilado RECOMPILADOR mijuegorecomp NUCLEO mijuego_core ...)
include_guard(GLOBAL)

# Agrega núcleos a una biblioteca o a un programa: de cada carpeta nucleos/<nombre>, sus .c (menos las pruebas, test_*.c) y su
# carpeta para los #include, también para quien enlace con él. Un núcleo nuevo es una carpeta nueva: aquí no hay lista que tocar
function(arcade_nucleos objetivo)
  foreach(nombre ${ARGN})
    set(carpeta "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/${nombre}")
    if(NOT IS_DIRECTORY "${carpeta}")
      message(FATAL_ERROR "arcade_nucleos(${objetivo}): no existe el núcleo ${carpeta}")
    endif()
    file(GLOB fuentes CONFIGURE_DEPENDS "${carpeta}/*.c")
    list(FILTER fuentes EXCLUDE REGEX "/test_[^/]*$")
    target_sources(${objetivo} PRIVATE ${fuentes})
    target_include_directories(${objetivo} PUBLIC "${carpeta}")
  endforeach()
endfunction()

# El recompilador de una placa: el generador común (nucleos/m68k_gen, o el que se diga detrás) con `fuente`, donde está su
# M68kGenPlaca o su Z80GenPlaca, y la biblioteca de la placa, que carga las ROM
function(arcade_recompilador nombre nucleo fuente)
  set(generador m68k_gen ${ARGN})
  list(GET generador -1 generador)
  add_executable(${nombre} "${fuente}")
  arcade_nucleos(${nombre} ${generador})
  target_link_libraries(${nombre} PRIVATE ${nucleo})
endfunction()

# El código recompilado de un set, generado durante el build desde las ROM del usuario: la biblioteca `biblioteca`, con el
# despachador de la placa y lo generado. No se versiona; queda en la carpeta del build.
#
#   RECOMPILADOR  el programa que lo genera (arcade_recompilador)
#   NUCLEO        la biblioteca de la placa
#   DESPACHADOR   el .c que corre lo generado (ARCADE_DESPACHADOR, de placas/comun/comun.cmake)
#   PREFIJO       el del M68kGenPlaca o el Z80GenPlaca: el recompilador escribe <prefijo>_gen.h
#   ROMS, SET     la carpeta del set padre y el set que se genera
#   GEN_DIR       dónde queda lo generado
#   PROGRAMAS     los que lo usan: se enlazan con la biblioteca
#   DEFINICIONES  las macros con las que esos programas saben que lo tienen
#
# El recompilador enlaza la biblioteca de la placa, así que vuelve a correr con cualquier cambio en ella; como no reescribe lo
# que sale igual, Ninja solo recompila los archivos generados que cambiaron. Las trazas (*.trace) que haya en ARCADE_TRAZAS_DIR se
# suman al descubrimiento; una nueva se toma en el siguiente build.
function(arcade_recompilado biblioteca)
  set(obligatorios RECOMPILADOR NUCLEO DESPACHADOR PREFIJO ROMS SET GEN_DIR)
  cmake_parse_arguments(PARSE_ARGV 1 R "" "${obligatorios}" "PROGRAMAS;DEFINICIONES")
  foreach(o ${obligatorios})
    if("${R_${o}}" STREQUAL "")
      message(FATAL_ERROR "arcade_recompilado(${biblioteca}): falta ${o}")
    endif()
  endforeach()
  if(R_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "arcade_recompilado(${biblioteca}): argumentos de más: ${R_UNPARSED_ARGUMENTS}")
  endif()
  if(NOT IS_DIRECTORY "${R_ROMS}")
    message(FATAL_ERROR "No existe la carpeta de ROMs del set padre: ${R_ROMS}")
  endif()

  # Cuántos code_NN.c escribe el generador lo dice la cabecera común
  set(cabecera "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/gen/gen.h")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${cabecera}")
  file(STRINGS "${cabecera}" linea REGEX "^#define GEN_ARCHIVOS +[0-9]+$")
  if(NOT linea MATCHES " ([0-9]+)$")
    message(FATAL_ERROR "No se encontró GEN_ARCHIVOS en ${cabecera}")
  endif()
  math(EXPR ultimo "${CMAKE_MATCH_1} - 1")
  set(generado "${R_GEN_DIR}/dispatch.c")
  foreach(i RANGE 0 ${ultimo})
    if(i LESS 10)
      set(i "0${i}")
    endif()
    list(APPEND generado "${R_GEN_DIR}/code_${i}.c")
  endforeach()

  set(ARCADE_TRAZAS_DIR "${CMAKE_BINARY_DIR}/trazas" CACHE PATH "Trazas (*.trace, del programa sin ventana con --trace)")
  file(GLOB trazas CONFIGURE_DEPENDS "${ARCADE_TRAZAS_DIR}/*.trace")
  set(opciones_trazas)
  foreach(t ${trazas})
    list(APPEND opciones_trazas --trace "${t}")
  endforeach()

  add_custom_command(
    OUTPUT ${generado} "${R_GEN_DIR}/${R_PREFIJO}_gen.h"
    COMMAND ${R_RECOMPILADOR} "${R_ROMS}" --set "${R_SET}" -o "${R_GEN_DIR}" ${opciones_trazas}
    DEPENDS ${R_RECOMPILADOR} ${trazas}
    COMMENT "${R_RECOMPILADOR}: generando el código de ${R_SET}"
    VERBATIM)

  add_library(${biblioteca} STATIC "${R_DESPACHADOR}" ${generado})
  target_include_directories(${biblioteca} PUBLIC "${R_GEN_DIR}")
  target_link_libraries(${biblioteca} PUBLIC ${R_NUCLEO})
  # El código generado, optimizado aunque el build sea Debug; los avisos de etiquetas y funciones sin usar son esperables
  set_source_files_properties(${generado} PROPERTIES COMPILE_OPTIONS
    "-O1;-Wno-unused-label;-Wno-unused-function;-Wno-unused-variable;-Wno-unused-parameter")

  foreach(p ${R_PROGRAMAS})
    target_compile_definitions(${p} PRIVATE ${R_DEFINICIONES})
    target_link_libraries(${p} PRIVATE ${biblioteca})
  endforeach()
endfunction()
