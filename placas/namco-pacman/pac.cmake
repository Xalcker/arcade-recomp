# La placa que comparten los juegos de pacman/pacman.cpp en MAME: cada juegos/<id>/CMakeLists.txt incluye este archivo y llama pac_juego(<id>).
# Lo que sale y lo que va en cada carpeta, en placas/comun/placa_propia.cmake. El juego pone sus perfiles (src/<id>_juego.c, pac_juego.h), su
# tabla de sets y los archivos de una línea que toman lo de la placa.
include("${CMAKE_CURRENT_LIST_DIR}/../comun/placa_propia.cmake")

function(pac_juego id)
  arcade_placa_propia(${id} PLACA namco-pacman bus_z80 namco_wsg pacman_video remuestreo z80 z80_placa ${ARGN})
endfunction()
