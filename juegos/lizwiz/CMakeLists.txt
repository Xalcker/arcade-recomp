# Lizard Wizard (Techstar (Sunn license) 1985), sobre la placa namco-pacman (placas/namco-pacman/pac.cmake).
#
#   cmake -S juegos/lizwiz -B build/lizwiz -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/lizwiz
#   cmake --build build/lizwiz
#   build/lizwiz/lizwiz RUTA/roms/lizwiz                             (la ventana común; hace falta SDL 3)
#   build/lizwiz/lizwizrun RUTA/roms/lizwiz --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(lizwiz C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/namco-pacman/pac.cmake")
pac_juego(lizwiz)
