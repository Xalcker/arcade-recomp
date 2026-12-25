# Lo que comparten los juegos de la placa konami-tmnt2 (TMNT2 y Sunset Riders, de konami/tmnt2.cpp en MAME): cada
# juegos/<id>/CMakeLists.txt incluye este archivo y llama kt2_juego(<id> <programas>).
#
# De cada juego salen <programas>check (comprueba las ROM), <programas>recomp (el recompilador del 68000), el juego con la
# ventana común (<id>, si se encuentra SDL3) y la prueba de su driver. Lo que pone el juego está en juegos/<id>/: su
# kt2_juego.h, sus tablas de sets, su protección, sus formatos de archivo y sus programas.

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT MSVC)
  add_compile_options(-Wall -Wextra)
endif()
if(WIN32)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

get_filename_component(KT2_DIR "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
get_filename_component(RAIZ "${KT2_DIR}/../.." ABSOLUTE)
include("${RAIZ}/nucleos/nucleos.cmake")
include("${RAIZ}/placas/comun/comun.cmake")

# Aquí y no dentro de la función: ahí no alcanza al directorio y ctest no encontraría las pruebas
enable_testing()

# La biblioteca <programas>_core con la placa y lo del juego, <programas>check, <programas>recomp, el juego con la ventana
# común y la prueba del driver. El juego agrega después sus programas de diagnóstico y sus pruebas, y si tiene las ROM llama
# kt2_recompilado
function(kt2_juego id programas)
  add_library(${programas}_core STATIC
    "${KT2_DIR}/src/kt2_bus.c"
    "${KT2_DIR}/src/kt2_estado.c"
    "${KT2_DIR}/src/kt2_io.c"
    "${KT2_DIR}/src/kt2_load.c"
    "${KT2_DIR}/src/kt2_maquina.c"
    "${KT2_DIR}/src/kt2_oraculo.c"
    "${KT2_DIR}/src/kt2_placa.c"
    "${KT2_DIR}/src/kt2_sonido.c"
    "${KT2_DIR}/src/kt2_video.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/kt2_formato.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/kt2_sets.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/${programas}_prot.c")
  target_include_directories(${programas}_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src" "${KT2_DIR}/src")
  arcade_chasis(${programas}_core)
  arcade_nucleos(${programas}_core bus er5911 k052109 k053251 k053260 m68k m68k_placa ym2151 z80)
  if(UNIX)
    target_link_libraries(${programas}_core PUBLIC m)
  endif()

  # Comprueba el programa de tus ROM (CRC-32 y SHA-1 de MAME) y corre unas instrucciones
  add_executable(${programas}check tools/${programas}check.c)
  target_link_libraries(${programas}check PRIVATE ${programas}_core)

  # El recompilador del 68000: el generador común con lo de la placa
  arcade_recompilador(${programas}recomp ${programas}_core "${KT2_DIR}/tools/kt2recomp.c")

  # Corre el juego sin ventana y escribe el volcado del oráculo: con el intérprete y, tras kt2_recompilado, también con su
  # código recompilado
  arcade_run(${programas}run ${programas}_core tools/${programas}run.c "${KT2_DIR}/tools/kt2run.c")
  target_include_directories(${programas}run PRIVATE "${KT2_DIR}/tools")

  # El driver para la ventana común, sin ROM y sin SDL
  add_executable(test_driver tests/test_driver.c)
  target_include_directories(test_driver PRIVATE "${RAIZ}/frontal")
  target_link_libraries(test_driver PRIVATE ${programas}_core)
  add_test(NAME driver COMMAND test_driver)

  # El juego con la ventana común (frontal, sobre SDL3): juegos/<id>/driver.c es lo único que pone cada juego
  include("${RAIZ}/frontal/frontal.cmake")
  if(TARGET arcade_frontal)
    arcade_juego(${id} driver.c "${KT2_DIR}/src/kt2_driver.c")
    target_link_libraries(${id} PRIVATE ${programas}_core)
  endif()
endfunction()

# El código recompilado de un set, generado durante el build desde las ROM del usuario: la biblioteca `biblioteca`, con el
# despachador y lo generado en `gen_dir`, enlazada a <programas>run (y a la ventana, si la hay)
function(kt2_recompilado id programas biblioteca roms set_ gen_dir trazas_dir)
  set(todos ${programas}run)
  if(TARGET ${id} AND TARGET arcade_frontal)
    list(APPEND todos ${id})
  endif()
  arcade_recompilado(${biblioteca}
    RECOMPILADOR ${programas}recomp
    NUCLEO ${programas}_core
    DESPACHADOR "${KT2_DIR}/src/kt2_recomp.c"
    PREFIJO kt2
    ROMS "${roms}"
    SET "${set_}"
    GEN_DIR "${gen_dir}"
    TRAZAS_DIR "${trazas_dir}"
    PROGRAMAS ${todos}
    DEFINICIONES KT2_CON_RECOMP "KT2_SET_RECOMP=\"${set_}\"")
endfunction()
