# Snow Bros (Toaplan 1990): los programas del juego sobre los núcleos comunes del repo.
#
#   cmake -S juegos/snowbros -B build/snowbros -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/snowbros
#   build/snowbros/snowbroscheck RUTA/roms/snowbros --todos
cmake_minimum_required(VERSION 3.20)
project(snowbros C)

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

add_library(snowbros_core STATIC
  src/snowbros_bus.c
  src/snowbros_estado.c
  src/snowbros_load.c
  src/snowbros_oraculo.c
  src/snowbros_placa.c
  src/snowbros_sonido.c
  src/snowbros_video.c
  ${NUCLEOS}/crc32/crc32.c
  ${NUCLEOS}/estado/estado.c
  ${NUCLEOS}/m68k/m68k.c
  ${NUCLEOS}/m68k/m68k_dis.c
  ${NUCLEOS}/m68k_irq/m68k_irq.c
  ${NUCLEOS}/png/png.c
  ${NUCLEOS}/sha1/sha1.c
  ${NUCLEOS}/ym3812/opl2.c
  ${NUCLEOS}/ym3812/opl2_temporizadores.c
  ${NUCLEOS}/remuestreo/lofi.c
  ${NUCLEOS}/z80/z80.c)
target_include_directories(snowbros_core PUBLIC
  src
  ${NUCLEOS}/crc32
  ${NUCLEOS}/estado
  ${NUCLEOS}/m68k
  ${NUCLEOS}/m68k_irq
  ${NUCLEOS}/png
  ${NUCLEOS}/sha1
  ${NUCLEOS}/ym3812
  ${NUCLEOS}/remuestreo
  ${NUCLEOS}/z80)

add_executable(snowbroscheck tools/snowbroscheck.c)
target_link_libraries(snowbroscheck PRIVATE snowbros_core)

# El recompilador del 68000 (G3): el generador común con lo de la placa
add_executable(snowbrosrecomp tools/snowbrosrecomp.c ${NUCLEOS}/m68k_gen/m68k_gen.c)
target_include_directories(snowbrosrecomp PRIVATE ${NUCLEOS}/m68k_gen)
target_link_libraries(snowbrosrecomp PRIVATE snowbros_core)

add_executable(snowbrosrun tools/snowbrosrun.c)
target_link_libraries(snowbrosrun PRIVATE snowbros_core)

# El driver para la ventana común, sin ROM y sin SDL
add_executable(test_driver tests/test_driver.c driver.c)
target_include_directories(test_driver PRIVATE "${RAIZ}/frontal")
target_link_libraries(test_driver PRIVATE snowbros_core)
set(PROGRAMAS snowbrosrun test_driver)

# El juego con la ventana común (frontal, sobre SDL3): driver.c es lo único que Snow Bros pone
include("${RAIZ}/frontal/frontal.cmake")
if(TARGET arcade_frontal)
  arcade_juego(snowbros driver.c)
  target_link_libraries(snowbros PRIVATE snowbros_core)
  list(APPEND PROGRAMAS snowbros)
endif()

set(SNOWBROS_ROMS "" CACHE PATH "Carpeta del set padre (snowbros): con ella se genera el código recompilado")
set(SNOWBROS_SET "snowbros" CACHE STRING "Set del que se genera el código recompilado")
set(SNOWBROS_TRAZAS_DIR "${CMAKE_BINARY_DIR}/trazas" CACHE PATH "Trazas (*.trace, de snowbrosrun --trace) para el descubrimiento")

# El código recompilado de un set, generado durante el build desde las ROM del usuario; queda en la carpeta del build
if(SNOWBROS_ROMS)
  if(NOT IS_DIRECTORY "${SNOWBROS_ROMS}")
    message(FATAL_ERROR "SNOWBROS_ROMS debe ser la carpeta del set padre: no existe ${SNOWBROS_ROMS}")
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

  file(GLOB TRAZAS "${SNOWBROS_TRAZAS_DIR}/*.trace")
  set(TRAZAS_ARGS)
  foreach(t ${TRAZAS})
    list(APPEND TRAZAS_ARGS --trace "${t}")
  endforeach()

  add_custom_command(
    OUTPUT ${GEN_SRC} "${GEN_DIR}/snowbros_gen.h"
    COMMAND snowbrosrecomp "${SNOWBROS_ROMS}" --set "${SNOWBROS_SET}" -o "${GEN_DIR}" ${TRAZAS_ARGS}
    DEPENDS snowbrosrecomp ${TRAZAS}
    COMMENT "snowbrosrecomp: generando el código de ${SNOWBROS_SET}"
    VERBATIM)

  add_library(snowbros_recompilado STATIC src/snowbros_recomp.c ${GEN_SRC})
  target_include_directories(snowbros_recompilado PUBLIC "${GEN_DIR}")
  target_link_libraries(snowbros_recompilado PUBLIC snowbros_core)
  # El código generado, optimizado aunque el build sea Debug; los avisos de etiquetas y funciones sin usar son esperables
  set_source_files_properties(${GEN_SRC} PROPERTIES COMPILE_OPTIONS
    "-O1;-Wno-unused-label;-Wno-unused-function;-Wno-unused-variable;-Wno-unused-parameter")

  foreach(p ${PROGRAMAS})
    target_compile_definitions(${p} PRIVATE SNOWBROS_CON_RECOMP SNOWBROS_SET_RECOMP="${SNOWBROS_SET}")
    target_link_libraries(${p} PRIVATE snowbros_recompilado)
  endforeach()
endif()

enable_testing()
# Sin ROM se comprueba el contrato del driver; con SNOWBROS_ROMS, además una partida con estado guardado y cargado
if(SNOWBROS_ROMS)
  add_test(NAME driver COMMAND test_driver "${SNOWBROS_ROMS}")
else()
  add_test(NAME driver COMMAND test_driver)
endif()
