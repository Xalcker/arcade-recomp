# mtwins (Mega Twins): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/mtwins -B build/mtwins -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/mtwins
#   build/mtwins/mtwinscheck RUTA/roms/mtwins --todos
cmake_minimum_required(VERSION 3.20)
project(mtwins C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(mtwins)
