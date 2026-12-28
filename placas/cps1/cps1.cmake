# Lo que comparten los juegos de CPS1: cada juegos/<id>/CMakeLists.txt incluye este archivo y llama cps1_juego(<id>).
#
#   cmake -S juegos/sf2 -B build/sf2 -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#
# G2 (arranque): la placa (cargador, bus, E/S e IRQ) sobre nucleos/m68k, <id>check para comprobar las ROM y <id>run para
# correr el juego sin ventana.
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT MSVC)
  add_compile_options(-Wall -Wextra)
endif()
if(WIN32)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

get_filename_component(CPS1_DIR "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
get_filename_component(RAIZ "${CPS1_DIR}/../.." ABSOLUTE)
include("${RAIZ}/nucleos/nucleos.cmake")
include("${RAIZ}/placas/comun/comun.cmake")

# Aquí y no dentro de la función: ahí no alcanza al directorio y ctest no encontraría la prueba
enable_testing()

function(cps1_juego id)
  arcade_opciones(${id})
  add_library(${id}_core STATIC
    "${CPS1_DIR}/src/cps1_bus.c"
    "${CPS1_DIR}/src/cps1_es.c"
    "${CPS1_DIR}/src/cps1_estado.c"
    "${CPS1_DIR}/src/cps1_load.c"
    "${CPS1_DIR}/src/cps1_maquina.c"
    "${CPS1_DIR}/src/cps1_oraculo.c"
    "${CPS1_DIR}/src/cps1_placa.c"
    "${CPS1_DIR}/src/cps1_qsound.c"
    "${CPS1_DIR}/src/cps1_sonido.c"
    "${CPS1_DIR}/src/cps1_video.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/${id}_juego.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/${id}_sets.c")
  target_include_directories(${id}_core PUBLIC "${CPS1_DIR}/src")
  arcade_chasis(${id}_core)
  arcade_nucleos(${id}_core bus er5911 kabuki m68k m68k_irq m68k_placa okim6295 qsound remuestreo ym2151 z80 z80_placa)

  add_executable(${id}check "${CPS1_DIR}/tools/cps1check.c")
  target_link_libraries(${id}check PRIVATE ${id}_core)

  # El recompilador del 68000 (G3): el generador común con lo de la placa
  arcade_recompilador(${id}recomp ${id}_core "${CPS1_DIR}/tools/cps1recomp.c")

  # Corre el juego y escribe el volcado del oráculo: con el intérprete (G2) y, con ARCADE_ROMS, también con su código
  # recompilado (G3)
  arcade_run(${id}run ${id}_core "${CPS1_DIR}/tools/cps1run.c")

  set(programas ${id}run)
  # El juego con la ventana común (frontal, sobre SDL3): juegos/<id>/driver.c es lo único que pone cada juego
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/driver.c")
    include("${RAIZ}/frontal/frontal.cmake")
    if(TARGET arcade_frontal)
      arcade_juego(${id} driver.c "${CPS1_DIR}/src/cps1_driver.c")
      target_link_libraries(${id} PRIVATE ${id}_core)
      list(APPEND programas ${id})
    endif()
  endif()

  if(ARCADE_ROMS)
    cps1_recompilado(${id} ${programas})
  endif()
  if(TARGET ${id} AND TARGET arcade_frontal)
    target_compile_definitions(${id} PRIVATE CPS1_SET_RECOMP="${ARCADE_SET}")
  endif()

  # Sin ROM solo se puede listar la tabla de sets; el cargador y el bus se prueban en placas/cps1/tests
  add_test(NAME sets COMMAND ${id}check --listar)
endfunction()

# El código recompilado de un set, generado durante el build desde las ROM del usuario, para los programas que se pasen
function(cps1_recompilado id)
  arcade_recompilado(${id}_recompilado
    RECOMPILADOR ${id}recomp
    NUCLEO ${id}_core
    DESPACHADOR "${ARCADE_DESPACHADOR}"
    PREFIJO cps1
    ROMS "${ARCADE_ROMS}"
    SET "${ARCADE_SET}"
    GEN_DIR "${CMAKE_BINARY_DIR}/gen"
    PROGRAMAS ${ARGN}
    DEFINICIONES CPS1_CON_RECOMP)
  target_compile_definitions(${id}run PRIVATE CPS1_SET_RECOMP="${ARCADE_SET}")
endfunction()
