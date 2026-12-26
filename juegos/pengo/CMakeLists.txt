# Pengo (Sega 1982), con placa propia (placas/comun/placa_propia.cmake).
#
#   cmake -S juegos/pengo -B build/pengo -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/pengo
#   cmake --build build/pengo
#   build/pengo/pengo RUTA/roms/pengo                             (la ventana común; hace falta SDL 3)
#   build/pengo/pengorun RUTA/roms/pengo --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(pengo C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/comun/placa_propia.cmake")
# Los chips que ya están en nucleos/ se agregan aquí cuando la placa los use: namco_wsg
arcade_placa_propia(pengo bus_z80 z80 z80_placa)
