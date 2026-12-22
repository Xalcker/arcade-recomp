# sf2 (Street Fighter II: The World Warrior): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/sf2 -B build/sf2 -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/sf2
#   build/sf2/sf2check RUTA/roms/sf2 --todos
cmake_minimum_required(VERSION 3.20)
project(sf2 C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(sf2)
