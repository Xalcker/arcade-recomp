# Sunset Riders: los programas del juego sobre la placa konami-tmnt2 (placas/konami-tmnt2) y los núcleos comunes del repo.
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

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/konami-tmnt2/kt2.cmake")

# ss_core, sscheck, ssrecomp, la prueba del driver y el juego con la ventana común
kt2_juego(ssriders ss)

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
# nucleos/ym2151) y, con la cabecera de esta placa, con
# tools/inventario/m68k_sst.py --host placas/konami-tmnt2/src --incluir juegos/ssriders/src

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
  # Corre el juego con el intérprete o con el código generado (métrica y criterio de F3)
  add_executable(ssrun tools/ssrun.c "${KT2_DIR}/tools/kt2_diag.c")
  target_include_directories(ssrun PRIVATE "${KT2_DIR}/tools")
  kt2_recompilado(ssriders ss ss_recomp_rt "${SS_ROMS}" "${SS_SET}" "${CMAKE_BINARY_DIR}/ssrecomp/gen" "${SS_TRAZAS_DIR}" ssrun)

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
