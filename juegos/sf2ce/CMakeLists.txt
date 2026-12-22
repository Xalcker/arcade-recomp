# sf2ce (Street Fighter II': Champion Edition): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/sf2ce -B build/sf2ce -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/sf2ce
#   build/sf2ce/sf2cecheck RUTA/roms/sf2ce --todos
cmake_minimum_required(VERSION 3.20)
project(sf2ce C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(sf2ce)
