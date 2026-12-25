# TMNT2 (Turtles in Time): los programas del juego sobre la placa konami-tmnt2 (placas/konami-tmnt2) y los núcleos comunes del
# repo.
#
#   cmake -S juegos/tmnt2 -B build/tmnt2 -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/tmnt2
#   cmake --build build/tmnt2
#
# Sin ARCADE_ROMS se compilan tmnt2check, tmnt2recomp, tmnt2run, la prueba del driver y tmnt2 (el juego con la ventana común a
# todos los juegos, si se encuentra SDL3; SDL3_DIR dice dónde) con el intérprete. Con ARCADE_ROMS (la carpeta del set padre),
# tmnt2recomp genera el C del 68000 de tu set durante el build y tmnt2run y tmnt2 lo usan. El código generado no se versiona y
# queda en la carpeta del build.
cmake_minimum_required(VERSION 3.20)
project(tmnt2 C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/konami-tmnt2/kt2.cmake")

# tmnt2_core, tmnt2check, tmnt2recomp, tmnt2run, la prueba del driver y el juego con la ventana común
kt2_juego(tmnt2 tmnt2)

if(ARCADE_ROMS)
  kt2_recompilado(tmnt2 tmnt2 tmnt2_recompilado "${CMAKE_BINARY_DIR}/gen")
endif()
