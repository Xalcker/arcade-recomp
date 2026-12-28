# dino (Cadillacs and Dinosaurs): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/dino -B build/dino -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/dino
#   build/dino/dinocheck RUTA/roms/dino --todos
cmake_minimum_required(VERSION 3.20)
project(dino C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(dino)
