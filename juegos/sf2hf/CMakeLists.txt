# sf2hf (Street Fighter II': Hyper Fighting): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/sf2hf -B build/sf2hf -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/sf2hf
#   build/sf2hf/sf2hfcheck RUTA/roms/sf2hf --todos
cmake_minimum_required(VERSION 3.20)
project(sf2hf C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(sf2hf)
