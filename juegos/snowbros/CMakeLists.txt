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
include("${RAIZ}/nucleos/nucleos.cmake")
include("${RAIZ}/placas/comun/comun.cmake")

add_library(snowbros_core STATIC
  src/snowbros_bus.c
  src/snowbros_estado.c
  src/snowbros_load.c
  src/snowbros_maquina.c
  src/snowbros_oraculo.c
  src/snowbros_placa.c
  src/snowbros_sets.c
  src/snowbros_sonido.c
  src/snowbros_video.c)
target_include_directories(snowbros_core PUBLIC src)
arcade_chasis(snowbros_core)
arcade_nucleos(snowbros_core bus m68k m68k_irq m68k_placa remuestreo ym3812 z80)

add_executable(snowbroscheck tools/snowbroscheck.c)
target_link_libraries(snowbroscheck PRIVATE snowbros_core)

# El recompilador del 68000 (G3): el generador común con lo de la placa
arcade_recompilador(snowbrosrecomp snowbros_core tools/snowbrosrecomp.c)

arcade_run(snowbrosrun snowbros_core tools/snowbrosrun.c)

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

arcade_opciones(snowbros)

# El código recompilado de un set, generado durante el build desde las ROM del usuario; queda en la carpeta del build
if(ARCADE_ROMS)
  arcade_recompilado(snowbros_recompilado
    RECOMPILADOR snowbrosrecomp
    NUCLEO snowbros_core
    DESPACHADOR "${ARCADE_DESPACHADOR}"
    PREFIJO snowbros
    ROMS "${ARCADE_ROMS}"
    SET "${ARCADE_SET}"
    GEN_DIR "${CMAKE_BINARY_DIR}/gen"
    PROGRAMAS ${PROGRAMAS}
    DEFINICIONES SNOWBROS_CON_RECOMP "SNOWBROS_SET_RECOMP=\"${ARCADE_SET}\"")
endif()

enable_testing()
# Sin ROM se comprueba el contrato del driver; con ARCADE_ROMS, además una partida con estado guardado y cargado
if(ARCADE_ROMS)
  add_test(NAME driver COMMAND test_driver "${ARCADE_ROMS}")
else()
  add_test(NAME driver COMMAND test_driver)
endif()
