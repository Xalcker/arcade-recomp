# 1941 (1941: Counter Attack): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/1941 -B build/1941 -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/1941
#   build/1941/1941check RUTA/roms/1941 --todos
cmake_minimum_required(VERSION 3.20)
project(1941 C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(1941)
