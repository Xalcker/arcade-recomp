# La placa que comparten Double Dragon y Double Dragon II (technos/ddragon.cpp en MAME): cada juegos/<id>/CMakeLists.txt incluye este archivo y
# llama dd_juego(<id> núcleos...) con los que solo usa él: los de su segunda CPU y su sonido. Lo que sale y lo que va en cada carpeta, en
# placas/comun/placa_propia.cmake. El juego pone su dd_juego.h, su segunda CPU, su sonido, su tabla de sets y sus entradas de prueba.
include("${CMAKE_CURRENT_LIST_DIR}/../comun/placa_propia.cmake")

function(dd_juego id)
  arcade_placa_propia(${id} PLACA technos-ddragon m6809 m6809_placa remuestreo ym2151 ${ARGN})
  arcade_reparto(${id}_core)
endfunction()
