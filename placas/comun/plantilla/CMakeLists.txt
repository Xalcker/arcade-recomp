# @TITULO@ (@FABRICANTE@ @ANIO@), con placa propia (placas/comun/placa_propia.cmake).
#
#   cmake -S juegos/mijuego -B build/mijuego -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/mijuego
#   cmake --build build/mijuego
#   build/mijuego/mijuego RUTA/roms/mijuego                             (la ventana común; hace falta SDL 3)
#   build/mijuego/mijuegorun RUTA/roms/mijuego --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(mijuego C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/comun/placa_propia.cmake")
# Los chips que ya están en nucleos/ se agregan aquí cuando la placa los use@NUCLEOS_DESPUES@
arcade_placa_propia(mijuego bus m68k m68k_irq m68k_placa)
