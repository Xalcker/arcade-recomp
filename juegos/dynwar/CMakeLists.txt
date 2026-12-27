# dynwar (Dynasty Wars): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/dynwar -B build/dynwar -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/dynwar
#   build/dynwar/dynwarcheck RUTA/roms/dynwar --todos
cmake_minimum_required(VERSION 3.20)
project(dynwar C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(dynwar)
