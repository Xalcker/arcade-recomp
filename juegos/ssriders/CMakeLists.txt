# Sunset Riders: los programas del juego sobre los núcleos comunes del repo.
#
#   cmake -S juegos/ssriders -B build/ssriders -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DSS_ROMS=RUTA/roms/ssriders
#   cmake --build build/ssriders
#   ctest --test-dir build/ssriders
#
# Sin SS_ROMS se compilan sscheck, ssrecomp, las pruebas sin ROM y ssriders (el juego con la ventana común, si se encuentra
# SDL3; SDL3_DIR dice dónde) con el intérprete. Con SS_ROMS (la carpeta del set ssriders), ssrecomp genera el C del 68000 de
# SS_SET durante el build, y se compilan además ssrun y las pruebas que usan las ROM. El código generado no se versiona y queda
# en la carpeta del build.
cmake_minimum_required(VERSION 3.20)
project(sunsetriders C)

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

# La placa: su bus, E/S, protección, sonido, vídeo y control de cuadros, sobre los núcleos comunes (68000, Z80, K053260,
# YM2151, EEPROM ER5911 y SHA-1)
add_library(ss_core STATIC
  src/ss_bus.c
  src/ss_estado.c
  src/ss_io.c
  src/ss_load.c
  src/ss_oraculo.c
  src/ss_placa.c
  src/ss_prot.c
  src/ss_sonido.c
  src/ss_video.c
  ${NUCLEOS}/er5911/eeprom_er5911.c
  ${NUCLEOS}/k053260/k260.c
  ${NUCLEOS}/m68k/m68k.c
  ${NUCLEOS}/m68k/m68k_dis.c
  ${NUCLEOS}/sha1/sha1.c
  ${NUCLEOS}/ym2151/opm.c
  ${NUCLEOS}/z80/z80.c)
target_include_directories(ss_core PUBLIC
  src
  ${NUCLEOS}/er5911
  ${NUCLEOS}/k053260
  ${NUCLEOS}/m68k
  ${NUCLEOS}/sha1
  ${NUCLEOS}/ym2151
  ${NUCLEOS}/z80)
if(UNIX)
  target_link_libraries(ss_core PUBLIC m)
endif()

# Comprueba el programa de tus ROMs (CRC-32 y SHA-1 de MAME) y corre unas instrucciones
add_executable(sscheck tools/sscheck.c)
target_link_libraries(sscheck PRIVATE ss_core)

# El recompilador del 68000
add_executable(ssrecomp tools/ssrecomp.c)
target_link_libraries(ssrecomp PRIVATE ss_core)

# Pruebas sin ROMs: bus, entrelazado y CRC-32
add_executable(test_load tests/test_load.c)
target_link_libraries(test_load PRIVATE ss_core)

# Pruebas sin ROMs de F2: EEPROM ER5911, E/S, protección, IRQ y watchdog
add_executable(test_eeprom tests/test_eeprom.c)
target_link_libraries(test_eeprom PRIVATE ss_core)
add_executable(test_io tests/test_io.c)
target_link_libraries(test_io PRIVATE ss_core)
add_executable(test_video tests/test_video.c)
target_link_libraries(test_video PRIVATE ss_core)
add_executable(test_sonido tests/test_sonido.c)
target_link_libraries(test_sonido PRIVATE ss_core)
add_executable(test_sets tests/test_sets.c)
target_link_libraries(test_sets PRIVATE ss_core)
add_executable(test_estado tests/test_estado.c)
target_link_libraries(test_estado PRIVATE ss_core)

# La conformidad del 68000 (SingleStepTests) y la del YM2151 se prueban en los núcleos comunes (nucleos/m68k y
# nucleos/ym2151) y, con la cabecera de esta placa, con tools/inventario/m68k_sst.py --host juegos/ssriders/src

# El driver para la ventana común, sin ROMs y sin SDL
add_executable(test_driver tests/test_driver.c)
target_include_directories(test_driver PRIVATE "${RAIZ}/frontal")
target_link_libraries(test_driver PRIVATE ss_core)

# El juego con la ventana común (frontal, sobre SDL3): driver.c es lo único que Sunset pone
include("${RAIZ}/frontal/frontal.cmake")
if(TARGET arcade_frontal)
  arcade_juego(ssriders driver.c)
  target_link_libraries(ssriders PRIVATE ss_core)
endif()

enable_testing()
add_test(NAME driver COMMAND test_driver)
add_test(NAME load COMMAND test_load)
add_test(NAME eeprom COMMAND test_eeprom)
add_test(NAME io COMMAND test_io)
add_test(NAME sonido COMMAND test_sonido)
add_test(NAME estado COMMAND test_estado)
add_test(NAME sets COMMAND test_sets)
add_test(NAME video COMMAND test_video)

set(SS_ROMS "" CACHE PATH "Carpeta del set ssriders, para generar el código recompilado")
set(SS_SET "ssriders" CACHE STRING "Set del que se genera el código recompilado")
set(SS_TRAZAS_DIR "${CMAKE_BINARY_DIR}/ssrecomp/trazas" CACHE PATH "Trazas (*.trace) que ssrecomp suma al descubrimiento")

if(SS_ROMS)
  if(NOT IS_DIRECTORY "${SS_ROMS}")
    message(FATAL_ERROR "SS_ROMS no es una carpeta: ${SS_ROMS}")
  endif()
  set(SSREC_DIR "${CMAKE_BINARY_DIR}/ssrecomp/gen")
  # Mismo número que NCODE_FILES en tools/ssrecomp.c
  set(SSREC_CODE_NN 00 01 02 03 04 05 06 07 08 09 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31)
  set(SSREC_OUT "${SSREC_DIR}/ss_gen.h" "${SSREC_DIR}/dispatch.c")
  set(SSREC_SRC "${SSREC_DIR}/dispatch.c")
  foreach(nn ${SSREC_CODE_NN})
    list(APPEND SSREC_OUT "${SSREC_DIR}/code_${nn}.c")
    list(APPEND SSREC_SRC "${SSREC_DIR}/code_${nn}.c")
  endforeach()

  file(GLOB SSREC_TRAZAS "${SS_TRAZAS_DIR}/*.trace")
  set(SSREC_TRAZAS_ARGS)
  foreach(t ${SSREC_TRAZAS})
    list(APPEND SSREC_TRAZAS_ARGS --trace "${t}")
  endforeach()

  add_custom_command(
    OUTPUT ${SSREC_OUT}
    COMMAND ssrecomp "${SS_ROMS}" --set "${SS_SET}" -o "${SSREC_DIR}" ${SSREC_TRAZAS_ARGS}
    DEPENDS ssrecomp ${SSREC_TRAZAS}
    COMMENT "ssrecomp: generando el código de ${SS_SET} desde ${SS_ROMS}"
    VERBATIM)

  # El despachador y el código generado, más lo que llaman (src/ss_recomp.c)
  add_library(ss_recomp_rt STATIC src/ss_recomp.c ${SSREC_SRC})
  target_include_directories(ss_recomp_rt PUBLIC "${SSREC_DIR}")
  target_link_libraries(ss_recomp_rt PUBLIC ss_core)
  # El código generado: optimizado aunque el build sea Debug (son miles de funciones); los avisos de etiquetas y
  # funciones sin usar son esperables aquí (cada función tiene todas sus instrucciones, aunque no se alcancen)
  set_source_files_properties(${SSREC_SRC} PROPERTIES COMPILE_OPTIONS
    "-O1;-Wno-unused-label;-Wno-unused-function;-Wno-unused-variable;-Wno-unused-parameter")

  # Corre el juego con el intérprete o con el código generado (métrica y criterio de F3)
  add_executable(ssrun tools/ssrun.c)
  target_compile_definitions(ssrun PRIVATE SS_SET_RECOMP="${SS_SET}")
  target_link_libraries(ssrun PRIVATE ss_recomp_rt)

  # La ventana usa el código generado cuando abre SS_SET
  if(TARGET ssriders)
    target_compile_definitions(ssriders PRIVATE SS_CON_RECOMP SS_SET_RECOMP="${SS_SET}")
    target_link_libraries(ssriders PRIVATE ss_recomp_rt)
  endif()

  # Los dos caminos, cuadro a cuadro: el código generado tiene que dar lo mismo que el intérprete
  add_test(NAME recomp_diff COMMAND ssrun "${SS_ROMS}" --diff --frames 300)
  # El dibujo con tus gráficos: la pantalla de Konami con PRESS START tiene que dar siempre la misma imagen
  add_test(NAME video_roms COMMAND test_video "${SS_ROMS}")
  # Los 13 sets de MAME, cada uno con su EEPROM; los que no estén en la carpeta hacen fallar la prueba
  add_test(NAME sets_roms COMMAND test_sets "${SS_ROMS}")
  add_test(NAME estado_roms COMMAND test_estado "${SS_ROMS}" WORKING_DIRECTORY "${CMAKE_BINARY_DIR}")
else()
  message(STATUS "Sin SS_ROMS: no se genera el código recompilado (ssrun y las pruebas con ROM no se construyen)")
endif()
