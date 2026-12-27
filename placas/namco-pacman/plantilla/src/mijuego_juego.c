/*
 * @TITULO@: lo que su placa necesita saber de cada set (placas/namco-pacman/src/pac_juego.h).
 */
#include "pac_juego.h"

/* POR COMPLETAR (G1): un perfil por cada grupo de sets con el mismo hardware, medido en MAME: los interruptores de fábrica (.dsw), si hay
 * ROM en 0x8000 (.rom_alta) y los cables cruzados (.tramos). Las ROM que no entran seguidas van en tools/rarezas.py
 * POR COMPLETAR (G2): los mandos (.mandos), si no son los de Pac-Man, y lo que hace el puerto del vector (.vector y .vector_cuadro) */
static const PacPerfil PERFILES[] = {
    { .dsw = { 0xC9 } },
};

const PacJuego pac_juego = { .perfiles = PERFILES, .n_perfiles = ROM_N(PERFILES) };
