# Puck Man / Pac-Man (Namco 1980), con placa propia (placas/comun/placa_propia.cmake). Es la primera con un Z80 como CPU principal.
#
#   cmake -S juegos/puckman -B build/puckman -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/puckman
#   cmake --build build/puckman
#   build/puckman/puckman RUTA/roms/puckman                             (la ventana común; hace falta SDL 3)
#   build/puckman/puckmanrun RUTA/roms/puckman --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(puckman C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/comun/placa_propia.cmake")
arcade_placa_propia(puckman bus_z80 namco_wsg pacman_video remuestreo z80 z80_placa)
