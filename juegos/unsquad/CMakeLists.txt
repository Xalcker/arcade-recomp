# unsquad (U.N. Squadron): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/unsquad -B build/unsquad -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/unsquad
#   build/unsquad/unsquadcheck RUTA/roms/unsquad --todos
cmake_minimum_required(VERSION 3.20)
project(unsquad C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(unsquad)
