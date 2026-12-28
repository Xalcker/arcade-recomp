/*
 * Pac-Man Plus: lo que su placa necesita saber de cada set (placas/namco-pacman/src/pac_juego.h).
 *
 * Lo escribió placas/namco-pacman/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su
 * código. No se edita a mano: se vuelve a medir.
 */
#include "pac_juego.h"

static const PacCables PROGRAMA = {
    .n_elige = 6, .elige = { 0, 2, 5, 7, 9, 11 },
    .fila = { 0, 1, 2, 1, 2, 0, 2, 1, 1, 0, 1, 1, 2, 0, 2, 1, 1, 1, 2, 0, 2, 1, 2, 0, 0, 2, 0, 2, 2, 1, 2, 1, 3, 4, 5, 4, 5, 3, 5, 4, 4, 3, 4, 4, 5, 3, 5, 4, 4, 4, 5, 3, 5, 4, 5, 3, 3, 5, 3, 5, 5, 4, 5, 4 },
    .bits = { { .de = { 0, 1, 2, 3, 4, 5, 6, 7 } },
              { .de = { 4, 0, 7, 5, 2, 3, 1, 6 }, .al_reves = 0x96 },
              { .de = { 5, 1, 2, 4, 6, 7, 3, 0 }, .al_reves = 0xD5 },
              { .de = { 0, 1, 2, 3, 4, 5, 6, 7 }, .al_reves = 0x28 },
              { .de = { 4, 0, 7, 3, 2, 5, 1, 6 }, .al_reves = 0xBE },
              { .de = { 5, 1, 2, 7, 6, 4, 3, 0 }, .al_reves = 0xDD } }
};

static const PacTramo TRAMOS[] = {
    { PAC_REG_PROG, 0x0000, 0x4000, &PROGRAMA },
};

static const PacPerfil PERFILES[] = {
    { .dsw = { 0xC9 }, PAC_TRAMOS(TRAMOS), .vector_cuadro = 0xFC },
};

static const uint16_t VECTORES[] = { 0x3FFA, 0x3FFC };

const PacJuego pac_juego = { .perfiles = PERFILES, .n_perfiles = ROM_N(PERFILES),
    .vectores = VECTORES, .n_vectores = ROM_N(VECTORES) };
