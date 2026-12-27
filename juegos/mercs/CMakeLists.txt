# mercs (Mercs): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/mercs -B build/mercs -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/mercs
#   build/mercs/mercscheck RUTA/roms/mercs --todos
cmake_minimum_required(VERSION 3.20)
project(mercs C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(mercs)
