# Jump Shot (Bally Midway 1985), sobre la placa namco-pacman (placas/namco-pacman/pac.cmake).
#
#   cmake -S juegos/jumpshot -B build/jumpshot -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/jumpshot
#   cmake --build build/jumpshot
#   build/jumpshot/jumpshot RUTA/roms/jumpshot                             (la ventana común; hace falta SDL 3)
#   build/jumpshot/jumpshotrun RUTA/roms/jumpshot --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(jumpshot C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/namco-pacman/pac.cmake")
pac_juego(jumpshot)
