# TMNT2 (Teenage Mutant Ninja Turtles: Turtles in Time, Konami 1991), sobre la placa konami-tmnt2 (placas/konami-tmnt2/kt2.cmake).
#
#   cmake -S juegos/tmnt2 -B build/tmnt2 -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/tmnt2
#   cmake --build build/tmnt2
#   build/tmnt2/tmnt2 RUTA/roms/tmnt2                             (la ventana común; hace falta SDL 3)
#   build/tmnt2/tmnt2run RUTA/roms/tmnt2 --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(tmnt2 C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/konami-tmnt2/kt2.cmake")
kt2_juego(tmnt2)
