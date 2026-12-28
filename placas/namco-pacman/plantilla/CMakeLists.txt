# @TITULO@ (@FABRICANTE@ @ANIO@), sobre la placa namco-pacman (placas/namco-pacman/pac.cmake).
#
#   cmake -S juegos/mijuego -B build/mijuego -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/mijuego
#   cmake --build build/mijuego
#   build/mijuego/mijuego RUTA/roms/mijuego                             (la ventana común; hace falta SDL 3)
#   build/mijuego/mijuegorun RUTA/roms/mijuego --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(mijuego C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/namco-pacman/pac.cmake")
pac_juego(mijuego)
