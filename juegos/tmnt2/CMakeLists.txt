# TMNT2 (Turtles in Time): los programas del juego sobre la placa konami-tmnt2 (placas/konami-tmnt2) y los núcleos comunes del
# repo.
#
#   cmake -S juegos/tmnt2 -B build/tmnt2 -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DTMNT2_ROMS=RUTA/roms/tmnt2
#   cmake --build build/tmnt2
#
# Sin TMNT2_ROMS se compilan tmnt2check, tmnt2recomp, tmnt2run, la prueba del driver y tmnt2 (el juego con la ventana común a
# todos los juegos, si se encuentra SDL3; SDL3_DIR dice dónde) con el intérprete. Con TMNT2_ROMS (la carpeta del set padre),
# tmnt2recomp genera el C del 68000 de tu set durante el build y tmnt2run y tmnt2 lo usan. El código generado no se versiona y
# queda en la carpeta del build.
cmake_minimum_required(VERSION 3.20)
project(tmnt2 C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/konami-tmnt2/kt2.cmake")

# tmnt2_core, tmnt2check, tmnt2recomp, la prueba del driver y el juego con la ventana común
kt2_juego(tmnt2 tmnt2)

add_executable(tmnt2run tools/tmnt2run.c "${KT2_DIR}/tools/kt2_diag.c")
target_include_directories(tmnt2run PRIVATE "${KT2_DIR}/tools")
target_link_libraries(tmnt2run PRIVATE tmnt2_core)

set(TMNT2_ROMS "" CACHE PATH "Carpeta del set padre tmnt2, para generar el código recompilado")
set(TMNT2_SET "tmnt2" CACHE STRING "Set del que se genera el código recompilado")
set(TMNT2_TRAZAS_DIR "${CMAKE_BINARY_DIR}/trazas" CACHE PATH "Trazas (*.trace, de tmnt2run --trace) que se suman al descubrimiento")

if(TMNT2_ROMS)
  kt2_recompilado(tmnt2 tmnt2 tmnt2_recompilado "${TMNT2_ROMS}" "${TMNT2_SET}" "${CMAKE_BINARY_DIR}/gen" "${TMNT2_TRAZAS_DIR}" tmnt2run)
endif()
