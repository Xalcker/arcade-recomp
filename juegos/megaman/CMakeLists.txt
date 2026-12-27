# megaman (Mega Man: The Power Battle): placa CPS1 común (placas/cps1) con la tabla de sets de este juego.
#
#   cmake -S juegos/megaman -B build/megaman -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/megaman
#   build/megaman/megamancheck RUTA/roms/megaman --todos
cmake_minimum_required(VERSION 3.20)
project(megaman C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/cps1/cps1.cmake")
cps1_juego(megaman)
