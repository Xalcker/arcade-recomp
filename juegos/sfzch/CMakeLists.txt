# sfzch (Street Fighter Zero, CPS Changer): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/sfzch -B build/sfzch -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/sfzch
#   build/sfzch/sfzchcheck RUTA/roms/sfzch --todos
cmake_minimum_required(VERSION 3.20)
project(sfzch C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(sfzch)
