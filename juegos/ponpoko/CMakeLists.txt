# Ponpoko (Sigma Enterprises Inc. 1982), sobre la placa namco-pacman (placas/namco-pacman/pac.cmake).
#
#   cmake -S juegos/ponpoko -B build/ponpoko -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/ponpoko
#   cmake --build build/ponpoko
#   build/ponpoko/ponpoko RUTA/roms/ponpoko                             (la ventana común; hace falta SDL 3)
#   build/ponpoko/ponpokorun RUTA/roms/ponpoko --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(ponpoko C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/namco-pacman/pac.cmake")
pac_juego(ponpoko)
