# cawing (Carrier Air Wing): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/cawing -B build/cawing -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/cawing
#   build/cawing/cawingcheck RUTA/roms/cawing --todos
cmake_minimum_required(VERSION 3.20)
project(cawing C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(cawing)
