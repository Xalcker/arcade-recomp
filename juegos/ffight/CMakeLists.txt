# ffight (Final Fight): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/ffight -B build/ffight -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/ffight
#   build/ffight/ffightcheck RUTA/roms/ffight --todos
cmake_minimum_required(VERSION 3.20)
project(ffight C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(ffight)
