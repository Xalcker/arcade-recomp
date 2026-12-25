# Un juego con placa propia (Snow Bros, X-Men): el CMakeLists.txt del juego solo dice su id y los núcleos que usa. La CPU principal es
# el 68000 si está entre ellos (m68k); si no, el Z80 (z80).
#
#   cmake_minimum_required(VERSION 3.20)
#   project(mijuego C)
#   include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/comun/placa_propia.cmake")
#   arcade_placa_propia(mijuego bus m68k m68k_irq m68k_placa z80)
#
# De ahí salen <id>recomp (el recompilador), <id>run (el juego sin ventana), <id> (el juego con la ventana común, si se
# encuentra SDL3) y la prueba de su driver. Con ARCADE_ROMS, <id>recomp genera durante el build el C del programa de ARCADE_SET y los
# demás lo usan, con las macros <ID>_CON_RECOMP y <ID>_SET_RECOMP; queda en la carpeta del build. La prueba del driver corre el juego si
# hay ROM y G7 ya se empezó (ESTADO.md); si no, comprueba solo el contrato: antes de G4 y G5 no hay imagen ni audio que mirar.
include_guard(GLOBAL)

get_filename_component(ARCADE_RAIZ "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
include("${ARCADE_RAIZ}/nucleos/nucleos.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/comun.cmake")

# Aquí y no dentro de la función: ahí no alcanza al directorio y ctest no encontraría las pruebas
enable_testing()

function(arcade_placa_propia id)
  set(CMAKE_C_STANDARD 99)
  set(CMAKE_C_STANDARD_REQUIRED ON)
  set(CMAKE_C_EXTENSIONS OFF)
  if(NOT MSVC)
    add_compile_options(-Wall -Wextra)
  endif()
  if(WIN32)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
  endif()
  arcade_opciones(${id})
  if("m68k" IN_LIST ARGN)
    set(cpu)
    set(generador m68k_gen)
  elseif("z80" IN_LIST ARGN)
    set(cpu Z80)
    set(generador z80_gen)
  else()
    message(FATAL_ERROR "arcade_placa_propia(${id}): falta el núcleo de la CPU principal, m68k o z80")
  endif()

  # La placa: lo de src/, el chasis y los núcleos
  file(GLOB fuentes CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
  add_library(${id}_core STATIC ${fuentes})
  target_include_directories(${id}_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
  arcade_chasis(${id}_core ${cpu})
  arcade_nucleos(${id}_core ${ARGN})
  if(UNIX)
    target_link_libraries(${id}_core PUBLIC m)
  endif()

  arcade_recompilador(${id}recomp ${id}_core "tools/${id}recomp.c" ${generador})
  arcade_run(${id}run ${id}_core "tools/${id}run.c")

  # El driver para la ventana común, sin SDL
  add_executable(test_driver "${ARCADE_RAIZ}/placas/comun/tests/test_driver.c" driver.c)
  target_include_directories(test_driver PRIVATE "${ARCADE_RAIZ}/frontal")
  target_link_libraries(test_driver PRIVATE ${id}_core)
  set(programas ${id}run test_driver)

  include("${ARCADE_RAIZ}/frontal/frontal.cmake")
  if(TARGET arcade_frontal)
    arcade_juego(${id} driver.c)
    target_link_libraries(${id} PRIVATE ${id}_core)
    list(APPEND programas ${id})
  endif()

  if(ARCADE_ROMS)
    string(TOUPPER "${id}" macro)
    arcade_recompilado(${id}_recompilado
      RECOMPILADOR ${id}recomp
      NUCLEO ${id}_core
      DESPACHADOR "${ARCADE_DESPACHADOR}"
      PREFIJO ${id}
      ROMS "${ARCADE_ROMS}"
      SET "${ARCADE_SET}"
      GEN_DIR "${CMAKE_BINARY_DIR}/gen"
      PROGRAMAS ${programas}
      DEFINICIONES ${macro}_CON_RECOMP "${macro}_SET_RECOMP=\"${ARCADE_SET}\"")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/ESTADO.md")
  file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/ESTADO.md" sin_g7 REGEX "^\\| G7 [^|]*\\| *pendiente ")
  if(ARCADE_ROMS AND NOT sin_g7)
    add_test(NAME driver COMMAND test_driver "${ARCADE_ROMS}")
  else()
    add_test(NAME driver COMMAND test_driver)
  endif()
endfunction()
