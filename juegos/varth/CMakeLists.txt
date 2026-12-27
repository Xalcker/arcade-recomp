# varth (Varth: Operation Thunderstorm): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/varth -B build/varth -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/varth
#   build/varth/varthcheck RUTA/roms/varth --todos
cmake_minimum_required(VERSION 3.20)
project(varth C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(varth)
