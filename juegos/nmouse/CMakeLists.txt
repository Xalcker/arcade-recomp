# Naughty Mouse (Amenip (Palcom Queen River) 1981), sobre la placa namco-pacman (placas/namco-pacman/pac.cmake).
#
#   cmake -S juegos/nmouse -B build/nmouse -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/nmouse
#   cmake --build build/nmouse
#   build/nmouse/nmouse RUTA/roms/nmouse                             (la ventana común; hace falta SDL 3)
#   build/nmouse/nmouserun RUTA/roms/nmouse --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(nmouse C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/namco-pacman/pac.cmake")
pac_juego(nmouse)
