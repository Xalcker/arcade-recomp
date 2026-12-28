# slammast (Saturday Night Slam Masters): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/slammast -B build/slammast -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/slammast
#   build/slammast/slammastcheck RUTA/roms/slammast --todos
cmake_minimum_required(VERSION 3.20)
project(slammast C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(slammast)
