# Mr. TNT (Techstar (Telko license) 1983), sobre la placa namco-pacman (placas/namco-pacman/pac.cmake).
#
#   cmake -S juegos/mrtnt -B build/mrtnt -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/mrtnt
#   cmake --build build/mrtnt
#   build/mrtnt/mrtnt RUTA/roms/mrtnt                             (la ventana común; hace falta SDL 3)
#   build/mrtnt/mrtntrun RUTA/roms/mrtnt --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(mrtnt C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/namco-pacman/pac.cmake")
pac_juego(mrtnt)
