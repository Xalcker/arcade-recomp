# captcomm (Captain Commando): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/captcomm -B build/captcomm -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/captcomm
#   build/captcomm/captcommcheck RUTA/roms/captcomm --todos
cmake_minimum_required(VERSION 3.20)
project(captcomm C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(captcomm)
