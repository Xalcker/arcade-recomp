# La placa que comparten TMNT2 y Sunset Riders (konami/tmnt2.cpp en MAME): cada juegos/<id>/CMakeLists.txt incluye este archivo y
# llama kt2_juego(<id>). Lo que sale y lo que va en cada carpeta, en placas/comun/placa_propia.cmake. El juego pone su kt2_juego.h, su
# tabla de sets, su protección y sus entradas de prueba (tools/<id>run.c).
include("${CMAKE_CURRENT_LIST_DIR}/../comun/placa_propia.cmake")

function(kt2_juego id)
  arcade_placa_propia(${id} PLACA konami-tmnt2 bus er5911 k052109 k053251 k053260 konami_sonido m68k m68k_irq m68k_placa remuestreo ym2151 z80 z80_placa)
endfunction()
