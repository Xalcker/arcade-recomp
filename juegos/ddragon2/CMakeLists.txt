# Double Dragon II (Technos 1988), sobre la placa technos-ddragon (placas/technos-ddragon/dd.cmake).
#
#   cmake -S juegos/ddragon2 -B build/ddragon2 -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/ddragon2
#   cmake --build build/ddragon2
#   build/ddragon2/ddragon2 RUTA/roms/ddragon2                          (la ventana común; hace falta SDL 3)
#   build/ddragon2/ddragon2run RUTA/roms/ddragon2 --comprobar --todos   (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(ddragon2 C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/technos-ddragon/dd.cmake")
dd_juego(ddragon2 okim6295 z80 z80_placa)
