# nemo (Nemo): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/nemo -B build/nemo -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/nemo
#   build/nemo/nemocheck RUTA/roms/nemo --todos
cmake_minimum_required(VERSION 3.20)
project(nemo C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(nemo)
