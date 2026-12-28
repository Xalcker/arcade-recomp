# NAM-1975 (SNK 1990), sobre la placa Neo Geo MVS (placas/neogeo/neogeo.cmake).
#
#   cmake -S juegos/nam1975 -B build/nam1975 -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/nam1975
#   cmake --build build/nam1975
#   build/nam1975/nam1975 RUTA/roms/nam1975                             (la ventana común; hace falta SDL 3)
#   build/nam1975/nam1975run RUTA/roms/nam1975 --comprobar --todos      (comprueba tus ROM)
#
# La carpeta lleva el set; la BIOS del sistema puede ir en ella o en neogeo.zip, dentro o junto a ella. Sin ARCADE_ROMS corre el
# intérprete.
cmake_minimum_required(VERSION 3.20)
project(nam1975 C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/neogeo/neogeo.cmake")
neogeo_juego(nam1975)
