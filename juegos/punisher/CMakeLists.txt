# punisher (The Punisher): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/punisher -B build/punisher -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/punisher
#   build/punisher/punishercheck RUTA/roms/punisher --todos
cmake_minimum_required(VERSION 3.20)
project(punisher C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(punisher)
