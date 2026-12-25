# X-Men (Konami 1992), con placa propia (placas/comun/placa_propia.cmake).
#
#   cmake -S juegos/xmen -B build/xmen -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/xmen
#   cmake --build build/xmen
#   build/xmen/xmen RUTA/roms/xmen                             (la ventana común; hace falta SDL 3)
#   build/xmen/xmenrun RUTA/roms/xmen --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(xmen C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/comun/placa_propia.cmake")
arcade_placa_propia(xmen bus er5911 k052109 k053247 k053251 k054321 k054539 m68k m68k_irq m68k_placa remuestreo ym2151 z80)
