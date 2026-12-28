# wof (Warriors of Fate): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/wof -B build/wof -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/wof
#   build/wof/wofcheck RUTA/roms/wof --todos
cmake_minimum_required(VERSION 3.20)
project(wof C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(wof)
