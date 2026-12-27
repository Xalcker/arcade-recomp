# pnickj (Pnickies): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/pnickj -B build/pnickj -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/pnickj
#   build/pnickj/pnickjcheck RUTA/roms/pnickj --todos
cmake_minimum_required(VERSION 3.20)
project(pnickj C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(pnickj)
