# X-Men (Konami 1992): los programas del juego sobre los núcleos comunes del repo.
#
#   cmake -S juegos/xmen -B build/xmen -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/xmen
#   build/xmen/xmencheck RUTA/roms/xmen --todos
#   build/xmen/xmenrun RUTA/roms/xmen --dump-frames volcado.txt
#   build/xmen/xmen RUTA/roms/xmen            (la ventana común; hace falta SDL 3)
#
# Con el código recompilado (G3), desde tus ROM:
#
#   cmake -S juegos/xmen -B build/xmen -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DXMEN_ROMS=RUTA/roms/xmen
#   cmake --build build/xmen
#   build/xmen/xmenrun RUTA/roms/xmen --mode validate --frames 3000
cmake_minimum_required(VERSION 3.20)
project(xmen C)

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

add_library(xmen_core STATIC
  src/xmen_bus.c
  src/xmen_estado.c
  src/xmen_load.c
  src/xmen_oraculo.c
  src/xmen_placa.c
  src/xmen_sonido.c
  src/xmen_video.c
  ${NUCLEOS}/crc32/crc32.c
  ${NUCLEOS}/er5911/eeprom_er5911.c
  ${NUCLEOS}/estado/estado.c
  ${NUCLEOS}/k052109/k052109.c
  ${NUCLEOS}/k053247/k053247.c
  ${NUCLEOS}/k053251/k053251.c
  ${NUCLEOS}/k054321/k321.c
  ${NUCLEOS}/k054539/k539.c
  ${NUCLEOS}/m68k/m68k.c
  ${NUCLEOS}/m68k/m68k_dis.c
  ${NUCLEOS}/m68k_irq/m68k_irq.c
  ${NUCLEOS}/png/png.c
  ${NUCLEOS}/remuestreo/lofi.c
  ${NUCLEOS}/sha1/sha1.c
  ${NUCLEOS}/ym2151/opm.c
  ${NUCLEOS}/ym2151/opm_temporizadores.c
  ${NUCLEOS}/z80/z80.c)
target_include_directories(xmen_core PUBLIC
  src
  ${NUCLEOS}/crc32
  ${NUCLEOS}/er5911
  ${NUCLEOS}/estado
  ${NUCLEOS}/k052109
  ${NUCLEOS}/k053247
  ${NUCLEOS}/k053251
  ${NUCLEOS}/k054321
  ${NUCLEOS}/k054539
  ${NUCLEOS}/m68k
  ${NUCLEOS}/m68k_irq
  ${NUCLEOS}/png
  ${NUCLEOS}/remuestreo
  ${NUCLEOS}/sha1
  ${NUCLEOS}/ym2151
  ${NUCLEOS}/z80)
if(UNIX)
  target_link_libraries(xmen_core PUBLIC m)    # los chips de sonido usan pow y sqrt
endif()

add_executable(xmencheck tools/xmencheck.c)
target_link_libraries(xmencheck PRIVATE xmen_core)

# El recompilador del 68000 (G3): el generador común con lo de la placa
add_executable(xmenrecomp tools/xmenrecomp.c ${NUCLEOS}/m68k_gen/m68k_gen.c)
target_include_directories(xmenrecomp PRIVATE ${NUCLEOS}/m68k_gen)
target_link_libraries(xmenrecomp PRIVATE xmen_core)

add_executable(xmenrun tools/xmenrun.c)
target_link_libraries(xmenrun PRIVATE xmen_core)

# El driver para la ventana común, sin ROM y sin SDL
add_executable(test_driver tests/test_driver.c driver.c)
target_include_directories(test_driver PRIVATE "${RAIZ}/frontal")
target_link_libraries(test_driver PRIVATE xmen_core)
set(PROGRAMAS xmenrun test_driver)

# El juego con la ventana común (frontal, sobre SDL3): driver.c es lo único que X-Men pone
include("${RAIZ}/frontal/frontal.cmake")
if(TARGET arcade_frontal)
  arcade_juego(xmen driver.c)
  target_link_libraries(xmen PRIVATE xmen_core)
  list(APPEND PROGRAMAS xmen)
endif()

set(XMEN_ROMS "" CACHE PATH "Carpeta del set padre (xmen): con ella se genera el código recompilado")
set(XMEN_SET "xmen" CACHE STRING "Set del que se genera el código recompilado")
set(XMEN_TRAZAS_DIR "${CMAKE_BINARY_DIR}/trazas" CACHE PATH "Trazas (*.trace, de xmenrun --trace) para el descubrimiento")

# El código recompilado de un set, generado durante el build desde las ROM del usuario; queda en la carpeta del build
if(XMEN_ROMS)
  if(NOT IS_DIRECTORY "${XMEN_ROMS}")
    message(FATAL_ERROR "XMEN_ROMS debe ser la carpeta del set padre: no existe ${XMEN_ROMS}")
  endif()
  set(GEN_DIR "${CMAKE_BINARY_DIR}/gen")
  set(GEN_SRC "${GEN_DIR}/dispatch.c")
  # Mismo número que M68K_GEN_ARCHIVOS en nucleos/m68k_gen/m68k_gen.h
  foreach(nn RANGE 0 31)
    if(nn LESS 10)
      list(APPEND GEN_SRC "${GEN_DIR}/code_0${nn}.c")
    else()
      list(APPEND GEN_SRC "${GEN_DIR}/code_${nn}.c")
    endif()
  endforeach()

  file(GLOB TRAZAS "${XMEN_TRAZAS_DIR}/*.trace")
  set(TRAZAS_ARGS)
  foreach(t ${TRAZAS})
    list(APPEND TRAZAS_ARGS --trace "${t}")
  endforeach()

  add_custom_command(
    OUTPUT ${GEN_SRC} "${GEN_DIR}/xmen_gen.h"
    COMMAND xmenrecomp "${XMEN_ROMS}" --set "${XMEN_SET}" -o "${GEN_DIR}" ${TRAZAS_ARGS}
    DEPENDS xmenrecomp ${TRAZAS}
    COMMENT "xmenrecomp: generando el código de ${XMEN_SET}"
    VERBATIM)

  add_library(xmen_recompilado STATIC src/xmen_recomp.c ${GEN_SRC})
  target_include_directories(xmen_recompilado PUBLIC "${GEN_DIR}")
  target_link_libraries(xmen_recompilado PUBLIC xmen_core)
  # El código generado, optimizado aunque el build sea Debug; los avisos de etiquetas y funciones sin usar son esperables
  set_source_files_properties(${GEN_SRC} PROPERTIES COMPILE_OPTIONS
    "-O1;-Wno-unused-label;-Wno-unused-function;-Wno-unused-variable;-Wno-unused-parameter")

  foreach(p ${PROGRAMAS})
    target_compile_definitions(${p} PRIVATE XMEN_CON_RECOMP XMEN_SET_RECOMP="${XMEN_SET}")
    target_link_libraries(${p} PRIVATE xmen_recompilado)
  endforeach()
endif()

enable_testing()
# Sin ROM se comprueba el contrato del driver; con XMEN_ROMS, además una partida con estado guardado y cargado
if(XMEN_ROMS)
  add_test(NAME driver COMMAND test_driver "${XMEN_ROMS}")
else()
  add_test(NAME driver COMMAND test_driver)
endif()
