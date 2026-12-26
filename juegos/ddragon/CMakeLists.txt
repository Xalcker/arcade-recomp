# Double Dragon (Technos 1987), sobre la placa technos-ddragon (placas/technos-ddragon/dd.cmake).
#
#   cmake -S juegos/ddragon -B build/ddragon -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/ddragon
#   cmake --build build/ddragon
#   build/ddragon/ddragon RUTA/roms/ddragon                             (la ventana común; hace falta SDL 3)
#   build/ddragon/ddragonrun RUTA/roms/ddragon --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(ddragon C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/technos-ddragon/dd.cmake")
dd_juego(ddragon hd6301 msm5205)
