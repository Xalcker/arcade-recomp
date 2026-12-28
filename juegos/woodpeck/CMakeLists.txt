# Woodpecker (Amenip (Palcom Queen River) 1981), sobre la placa namco-pacman (placas/namco-pacman/pac.cmake).
#
#   cmake -S juegos/woodpeck -B build/woodpeck -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/woodpeck
#   cmake --build build/woodpeck
#   build/woodpeck/woodpeck RUTA/roms/woodpeck                             (la ventana común; hace falta SDL 3)
#   build/woodpeck/woodpeckrun RUTA/roms/woodpeck --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(woodpeck C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/namco-pacman/pac.cmake")
pac_juego(woodpeck)
