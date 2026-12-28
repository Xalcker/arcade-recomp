# Birdiy (Mama Top 1983), sobre la placa namco-pacman (placas/namco-pacman/pac.cmake).
#
#   cmake -S juegos/birdiy -B build/birdiy -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/birdiy
#   cmake --build build/birdiy
#   build/birdiy/birdiy RUTA/roms/birdiy                             (la ventana común; hace falta SDL 3)
#   build/birdiy/birdiyrun RUTA/roms/birdiy --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(birdiy C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/namco-pacman/pac.cmake")
pac_juego(birdiy)
