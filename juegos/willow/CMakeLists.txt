# willow (Willow): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/willow -B build/willow -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/willow
#   build/willow/willowcheck RUTA/roms/willow --todos
cmake_minimum_required(VERSION 3.20)
project(willow C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(willow)
