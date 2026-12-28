# Eyes (Techstar (Rock-Ola license) 1982), sobre la placa namco-pacman (placas/namco-pacman/pac.cmake).
#
#   cmake -S juegos/eyes -B build/eyes -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/eyes
#   cmake --build build/eyes
#   build/eyes/eyes RUTA/roms/eyes                             (la ventana común; hace falta SDL 3)
#   build/eyes/eyesrun RUTA/roms/eyes --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(eyes C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/namco-pacman/pac.cmake")
pac_juego(eyes)
