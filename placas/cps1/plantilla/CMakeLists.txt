# mijuego (@TITULO@): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/mijuego -B build/mijuego -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/mijuego
#   build/mijuego/mijuegocheck RUTA/roms/mijuego --todos
cmake_minimum_required(VERSION 3.20)
project(mijuego C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(mijuego)
