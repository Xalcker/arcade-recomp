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

# Núcleo de la placa: 68000 y Z80 comunes de arcade-recomp (src/nucleos/m68k y src/nucleos/z80), sus hosts, su bus (src/machine),
# E/S, EEPROM, protección, sonido y control de cuadros
add_library(ss_core STATIC
  src/nucleos/m68k/m68k.c
  src/nucleos/m68k/m68k_dis.c
  src/nucleos/z80/z80.c
  src/machine/eeprom_er5911.c
  src/machine/ss_bus.c
  src/machine/ss_io.c
  src/nucleos/k053260/k260.c
  src/machine/ss_load.c
  src/machine/ss_oraculo.c
  src/machine/ss_opm.c
  src/machine/ss_placa.c
  src/machine/ss_prot.c
  src/machine/ss_sonido.c
  src/machine/ss_estado.c
  src/machine/ss_video.c
  src/common/sha1.c)
target_include_directories(ss_core PUBLIC
  src/machine
  src/nucleos/k053260
  src/nucleos/m68k
  src/nucleos/z80
  src/common)
if(UNIX)
  target_link_libraries(ss_core PUBLIC m)
endif()

# Comprueba el programa de tus ROMs (CRC-32 y SHA-1 de MAME) y corre unas instrucciones
add_executable(sscheck tools/sscheck/sscheck.c)
target_link_libraries(sscheck PRIVATE ss_core)

# Pruebas sin ROMs: bus, entrelazado y CRC-32
add_executable(test_load tests/machine/test_load.c)
target_link_libraries(test_load PRIVATE ss_core)

# Pruebas sin ROMs de F2: EEPROM ER5911, E/S, protección, IRQ y watchdog
add_executable(test_eeprom tests/machine/test_eeprom.c)
target_link_libraries(test_eeprom PRIVATE ss_core)
add_executable(test_io tests/machine/test_io.c)
target_link_libraries(test_io PRIVATE ss_core)
add_executable(test_video tests/machine/test_video.c)
target_link_libraries(test_video PRIVATE ss_core)
add_executable(test_sonido tests/machine/test_sonido.c)
target_link_libraries(test_sonido PRIVATE ss_core)
add_executable(test_sets tests/machine/test_sets.c)
target_link_libraries(test_sets PRIVATE ss_core)
add_executable(test_estado tests/machine/test_estado.c)
target_link_libraries(test_estado PRIVATE ss_core)
add_executable(test_opm tests/machine/test_opm.c)
target_link_libraries(test_opm PRIVATE ss_core)

# SingleStepTests del 68000 (los archivos de prueba no se versionan; ver docs/PLAN.md, F1)
add_executable(m68ktest tests/cpu/m68ktest.c)
target_include_directories(m68ktest PRIVATE tests/cpu)
target_link_libraries(m68ktest PRIVATE ss_core)

enable_testing()
add_test(NAME load COMMAND test_load)
add_test(NAME eeprom COMMAND test_eeprom)
add_test(NAME io COMMAND test_io)
add_test(NAME sonido COMMAND test_sonido)
add_test(NAME opm COMMAND test_opm)
add_test(NAME estado COMMAND test_estado)
add_test(NAME sets COMMAND test_sets)
add_test(NAME video COMMAND test_video)

# Código recompilado (F3): ssrecomp genera el C de Sunset Riders desde tu set, en el build. No se versiona: sale en
# build/ssrecomp/gen. Si el set no está, no se construyen ssrun ni la prueba recomp_diff.
set(SS_ROMS "${CMAKE_SOURCE_DIR}/ssriders" CACHE PATH "Carpeta del set ssriders para generar el código recompilado")
set(SS_TRAZAS_DIR "${CMAKE_BINARY_DIR}/ssrecomp/trazas" CACHE PATH "Trazas (*.trace) que ssrecomp suma al descubrimiento")

if(IS_DIRECTORY "${SS_ROMS}")
  set(SSREC_DIR "${CMAKE_BINARY_DIR}/ssrecomp/gen")
  # Mismo número que NCODE_FILES en tools/ssrecomp/ssrecomp.c
  set(SSREC_CODE_NN 00 01 02 03 04 05 06 07 08 09 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31)
  set(SSREC_OUT "${SSREC_DIR}/ss_gen.h" "${SSREC_DIR}/dispatch.c")
  set(SSREC_SRC "${SSREC_DIR}/dispatch.c")
  foreach(nn ${SSREC_CODE_NN})
    list(APPEND SSREC_OUT "${SSREC_DIR}/code_${nn}.c")
    list(APPEND SSREC_SRC "${SSREC_DIR}/code_${nn}.c")
  endforeach()

  add_executable(ssrecomp tools/ssrecomp/ssrecomp.c)
  target_link_libraries(ssrecomp PRIVATE ss_core)

  file(GLOB SSREC_TRAZAS "${SS_TRAZAS_DIR}/*.trace")
  set(SSREC_TRAZAS_ARGS)
  foreach(t ${SSREC_TRAZAS})
    list(APPEND SSREC_TRAZAS_ARGS --trace "${t}")
  endforeach()

  add_custom_command(
    OUTPUT ${SSREC_OUT}
    COMMAND ssrecomp "${SS_ROMS}" -o "${SSREC_DIR}" ${SSREC_TRAZAS_ARGS}
    DEPENDS ssrecomp ${SSREC_TRAZAS}
    COMMENT "ssrecomp: generando el código de Sunset Riders desde ${SS_ROMS}"
    VERBATIM)

  # El despachador y el código generado, más lo que llaman (src/machine/ss_recomp.c)
  add_library(ss_recomp_rt STATIC src/machine/ss_recomp.c ${SSREC_SRC})
  target_include_directories(ss_recomp_rt PUBLIC "${SSREC_DIR}")
  target_link_libraries(ss_recomp_rt PUBLIC ss_core)
  # El código generado: optimizado aunque el build sea Debug (son miles de funciones); los avisos de etiquetas y
  # funciones sin usar son esperables aquí (cada función tiene todas sus instrucciones, aunque no se alcancen)
  set_source_files_properties(${SSREC_SRC} PROPERTIES COMPILE_OPTIONS
    "-O1;-Wno-unused-label;-Wno-unused-function;-Wno-unused-variable;-Wno-unused-parameter")

  # Corre el juego con el intérprete o con el código generado (métrica y criterio de F3)
  add_executable(ssrun tools/ssrun/ssrun.c)
  target_link_libraries(ssrun PRIVATE ss_recomp_rt)

  # El juego en una ventana de Windows (vídeo, audio y teclado), con el código recompilado para ssriders
  if(WIN32)
    add_executable(ssplay tools/ssplay/ssplay.c)
    target_compile_definitions(ssplay PRIVATE SS_CON_RECOMP)
    target_link_libraries(ssplay PRIVATE ss_recomp_rt gdi32 user32 winmm)
  endif()

  # Los dos caminos, cuadro a cuadro: el código generado tiene que dar lo mismo que el intérprete
  add_test(NAME recomp_diff COMMAND ssrun "${SS_ROMS}" --diff --frames 300)
  # El dibujo con tus gráficos: la pantalla de Konami con PRESS START tiene que dar siempre la misma imagen
  add_test(NAME video_roms COMMAND test_video "${SS_ROMS}")
  # Los 13 sets de MAME, cada uno con su EEPROM; los que no estén en la carpeta hacen fallar la prueba
  add_test(NAME sets_roms COMMAND test_sets "${SS_ROMS}")
  add_test(NAME estado_roms COMMAND test_estado "${SS_ROMS}" WORKING_DIRECTORY "${CMAKE_BINARY_DIR}")
else()
  if(WIN32)
    add_executable(ssplay tools/ssplay/ssplay.c)
    target_link_libraries(ssplay PRIVATE ss_core gdi32 user32 winmm)
  endif()
  message(STATUS "Sin set ssriders en ${SS_ROMS}: no se genera el código recompilado (ssrun y recomp_diff no se construyen)")
endif()
