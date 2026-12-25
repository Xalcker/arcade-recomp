# Snow Bros (Toaplan 1990), con placa propia (placas/comun/placa_propia.cmake).
#
#   cmake -S juegos/snowbros -B build/snowbros -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/snowbros
#   cmake --build build/snowbros
#   build/snowbros/snowbros RUTA/roms/snowbros                             (la ventana común; hace falta SDL 3)
#   build/snowbros/snowbrosrun RUTA/roms/snowbros --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(snowbros C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/comun/placa_propia.cmake")
arcade_placa_propia(snowbros bus m68k m68k_irq m68k_placa remuestreo ym3812 z80)
