# pokonyan (Pokonyan! Balloon): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/pokonyan -B build/pokonyan -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/pokonyan
#   build/pokonyan/pokonyancheck RUTA/roms/pokonyan --todos
cmake_minimum_required(VERSION 3.20)
project(pokonyan C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(pokonyan)
