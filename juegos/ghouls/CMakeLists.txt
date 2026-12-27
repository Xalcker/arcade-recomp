# ghouls (Ghouls'n Ghosts): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/ghouls -B build/ghouls -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/ghouls
#   build/ghouls/ghoulscheck RUTA/roms/ghouls --todos
cmake_minimum_required(VERSION 3.20)
project(ghouls C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(ghouls)
