/*
 * @TITULO@: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).
 *
 * POR COMPLETAR (G4): de dónde salen los datos. Los de cps1_v.cpp de MAME (los mapeadores y qué CPS-B lleva cada set) son
 * BSD-3-Clause de Paul Leaman: si se usan, este archivo empieza con su aviso, como juegos/ffight/src/ffight_juego.c.
 */
#include "cps1_juego.h"

/* POR COMPLETAR (G4): el mapeador, que dice en qué banco de los gráficos cae cada loseta de cada plano. Este reparte igual todo el
 * rango y sirve solo para que el juego arranque */
static const Cps1Mapa MAPA = {
    { 0x8000, 0, 0, 0 }, 1,
    { { CPS1_TILE_TODOS, 0x00000, 0x07FFF, 0 } }
};

/* POR COMPLETAR (G2): la E/S de cada set, medida con placas/cps1/mame/perfil_es.lua: el registro de identificación del CPS-B y lo que
 * contesta, los botones y los interruptores de fábrica. Los sets que no la comparten van en otra fila.
 * POR COMPLETAR (G4): el CPS-B y el mapeador de cada uno */
static const Cps1Perfil PERFILES[] = {
    { .sets = @SETS_C@,
      .es = { @ES@, .dip = { 0xFF, 0xFF, 0xFF } }, .video = { .cpsb = &cps1_b01, .mapa = &MAPA } },
};

const Cps1Juego cps1_juego = { &cps1_roms, @GFX_TAM@, PERFILES, ROM_N(PERFILES) };
