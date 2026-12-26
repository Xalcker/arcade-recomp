# The Simpsons (Konami 1991), con placa propia (placas/comun/placa_propia.cmake).
#
#   cmake -S juegos/simpsons -B build/simpsons -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/simpsons
#   cmake --build build/simpsons
#   build/simpsons/simpsons RUTA/roms/simpsons                             (la ventana común; hace falta SDL 3)
#   build/simpsons/simpsonsrun RUTA/roms/simpsons --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(simpsons C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/comun/placa_propia.cmake")
arcade_placa_propia(simpsons er5911 k052109 k053247 k053251 k053260 konami konami_placa konami_sonido remuestreo ym2151 z80 z80_placa)
