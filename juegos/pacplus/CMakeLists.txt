# Pac-Man Plus (Namco (Midway license) 1982), sobre la placa namco-pacman (placas/namco-pacman/pac.cmake).
#
#   cmake -S juegos/pacplus -B build/pacplus -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/pacplus
#   cmake --build build/pacplus
#   build/pacplus/pacplus RUTA/roms/pacplus                             (la ventana común; hace falta SDL 3)
#   build/pacplus/pacplusrun RUTA/roms/pacplus --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(pacplus C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/namco-pacman/pac.cmake")
pac_juego(pacplus)
