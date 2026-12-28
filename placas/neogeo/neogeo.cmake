# La placa de Neo Geo MVS (snk/neogeo.cpp en MAME): cada juegos/<id>/CMakeLists.txt incluye este archivo y llama neogeo_juego(<id>). Lo
# que sale y lo que va en cada carpeta, en placas/comun/placa_propia.cmake. El juego pone su tabla de sets, su driver y sus entradas de
# prueba.
include("${CMAKE_CURRENT_LIST_DIR}/../comun/placa_propia.cmake")

function(neogeo_juego id)
  arcade_placa_propia(${id} PLACA neogeo bus m68k m68k_irq m68k_placa upd4990a ym2610 remuestreo z80 z80_placa)
  arcade_reparto(${id}_core)
endfunction()
