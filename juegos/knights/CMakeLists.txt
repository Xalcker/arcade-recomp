# knights (Knights of the Round): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/knights -B build/knights -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/knights
#   build/knights/knightscheck RUTA/roms/knights --todos
cmake_minimum_required(VERSION 3.20)
project(knights C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(knights)
