# strider (Strider): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/strider -B build/strider -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/strider
#   build/strider/stridercheck RUTA/roms/strider --todos
cmake_minimum_required(VERSION 3.20)
project(strider C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(strider)
