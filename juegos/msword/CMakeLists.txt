# msword (Magic Sword: Heroic Fantasy): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/msword -B build/msword -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/msword
#   build/msword/mswordcheck RUTA/roms/msword --todos
cmake_minimum_required(VERSION 3.20)
project(msword C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(msword)
