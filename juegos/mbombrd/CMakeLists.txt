# mbombrd (Muscle Bomber Duo: Ultimate Team Battle): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/mbombrd -B build/mbombrd -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/mbombrd
#   build/mbombrd/mbombrdcheck RUTA/roms/mbombrd --todos
cmake_minimum_required(VERSION 3.20)
project(mbombrd C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(mbombrd)
