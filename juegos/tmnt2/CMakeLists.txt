# TMNT2 (Turtles in Time): los programas del juego sobre los núcleos comunes del repo.
#
#   cmake -S juegos/tmnt2 -B build/tmnt2 -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DTMNT2_ROMS=RUTA/roms/tmnt2
#   cmake --build build/tmnt2
#
# Sin TMNT2_ROMS se compilan tmnt2check, tmnt2run y los dos programas para jugar con el intérprete: tmnt2 (la ventana común a
# todos los juegos, si se encuentra SDL3; SDL3_DIR dice dónde) y, en Windows, tmnt2play (la ventana anterior). Con TMNT2_ROMS (la
# carpeta del set padre), tmnt2recomp genera el C del 68000 de tu set durante el build y esos programas lo usan. El código
# generado no se versiona y queda en la carpeta del build.
cmake_minimum_required(VERSION 3.20)
project(tmnt2 C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT MSVC)
  add_compile_options(-Wall -Wextra)
endif()
if(WIN32)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

get_filename_component(RAIZ "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(NUCLEOS "${RAIZ}/nucleos")

add_library(tmnt2_core STATIC
  src/tmnt2_bus.c
  src/tmnt2_estado.c
  src/tmnt2_frontal.c
  src/tmnt2_io.c
  src/tmnt2_load.c
  src/tmnt2_oraculo.c
  src/tmnt2_placa.c
  src/tmnt2_prot.c
  src/tmnt2_sonido.c
  src/tmnt2_video.c
  ${NUCLEOS}/er5911/eeprom_er5911.c
  ${NUCLEOS}/k053260/k260.c
  ${NUCLEOS}/m68k/m68k.c
  ${NUCLEOS}/m68k/m68k_dis.c
  ${NUCLEOS}/sha1/sha1.c
  ${NUCLEOS}/ym2151/opm.c
  ${NUCLEOS}/z80/z80.c)
target_include_directories(tmnt2_core PUBLIC
  src
  ${NUCLEOS}/er5911
  ${NUCLEOS}/k053260
  ${NUCLEOS}/m68k
  ${NUCLEOS}/sha1
  ${NUCLEOS}/ym2151
  ${NUCLEOS}/z80)
if(UNIX)
  target_link_libraries(tmnt2_core PUBLIC m)
endif()

add_executable(tmnt2check tools/tmnt2check.c)
target_link_libraries(tmnt2check PRIVATE tmnt2_core)

add_executable(tmnt2recomp tools/tmnt2recomp.c)
target_link_libraries(tmnt2recomp PRIVATE tmnt2_core)

add_executable(tmnt2run tools/tmnt2run.c)
target_link_libraries(tmnt2run PRIVATE tmnt2_core)
set(PROGRAMAS tmnt2run)

# El juego con la ventana común (frontal, sobre SDL3): driver.c es lo único que TMNT2 pone
include("${RAIZ}/frontal/frontal.cmake")
if(TARGET arcade_frontal)
  arcade_juego(tmnt2 driver.c)
  target_link_libraries(tmnt2 PRIVATE tmnt2_core)
  list(APPEND PROGRAMAS tmnt2)
endif()

# La ventana anterior, solo Windows: se quita cuando Sunset Riders pase también a la común
if(WIN32)
  add_executable(tmnt2play tools/tmnt2play.c)
  target_link_libraries(tmnt2play PRIVATE tmnt2_core gdi32 user32 winmm)
  list(APPEND PROGRAMAS tmnt2play)
endif()

set(TMNT2_ROMS "" CACHE PATH "Carpeta del set padre tmnt2, para generar el código recompilado")
set(TMNT2_SET "tmnt2" CACHE STRING "Set del que se genera el código recompilado")
set(TMNT2_TRAZAS_DIR "${CMAKE_BINARY_DIR}/trazas" CACHE PATH "Trazas (*.trace, de tmnt2run --trace) que se suman al descubrimiento")

if(TMNT2_ROMS)
  if(NOT IS_DIRECTORY "${TMNT2_ROMS}")
    message(FATAL_ERROR "TMNT2_ROMS no es una carpeta: ${TMNT2_ROMS}")
  endif()
  set(GEN_DIR "${CMAKE_BINARY_DIR}/gen")
  set(GEN_SRC "${GEN_DIR}/dispatch.c")
  # Mismo número que NCODE_FILES en tools/tmnt2recomp.c
  foreach(nn RANGE 0 31)
    if(nn LESS 10)
      list(APPEND GEN_SRC "${GEN_DIR}/code_0${nn}.c")
    else()
      list(APPEND GEN_SRC "${GEN_DIR}/code_${nn}.c")
    endif()
  endforeach()

  file(GLOB TRAZAS "${TMNT2_TRAZAS_DIR}/*.trace")
  set(TRAZAS_ARGS)
  foreach(t ${TRAZAS})
    list(APPEND TRAZAS_ARGS --trace "${t}")
  endforeach()

  add_custom_command(
    OUTPUT ${GEN_SRC} "${GEN_DIR}/tmnt2_gen.h"
    COMMAND tmnt2recomp "${TMNT2_ROMS}" --set "${TMNT2_SET}" -o "${GEN_DIR}" ${TRAZAS_ARGS}
    DEPENDS tmnt2recomp ${TRAZAS}
    COMMENT "tmnt2recomp: generando el código de ${TMNT2_SET} desde ${TMNT2_ROMS}"
    VERBATIM)

  add_library(tmnt2_recompilado STATIC src/tmnt2_recomp.c ${GEN_SRC})
  target_include_directories(tmnt2_recompilado PUBLIC "${GEN_DIR}")
  target_link_libraries(tmnt2_recompilado PUBLIC tmnt2_core)
  # El código generado, optimizado aunque el build sea Debug; los avisos de etiquetas y funciones sin usar son esperables
  set_source_files_properties(${GEN_SRC} PROPERTIES COMPILE_OPTIONS
    "-O1;-Wno-unused-label;-Wno-unused-function;-Wno-unused-variable;-Wno-unused-parameter")

  foreach(p ${PROGRAMAS})
    target_compile_definitions(${p} PRIVATE TMNT2_CON_RECOMP TMNT2_SET_RECOMP="${TMNT2_SET}")
    target_link_libraries(${p} PRIVATE tmnt2_recompilado)
  endforeach()
endif()
