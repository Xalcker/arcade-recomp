# kod (The King of Dragons): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/kod -B build/kod -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/kod
#   build/kod/kodcheck RUTA/roms/kod --todos
cmake_minimum_required(VERSION 3.20)
project(kod C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(kod)
