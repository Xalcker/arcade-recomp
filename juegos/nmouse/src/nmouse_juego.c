/*
 * Naughty Mouse: lo que su placa necesita saber de cada set (placas/namco-pacman/src/pac_juego.h).
 *
 * Lo escribió placas/namco-pacman/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su
 * código. No se edita a mano: se vuelve a medir.
 */
#include "pac_juego.h"

static const PacCables PROGRAMA = {
    .bits = { { .de = { 0, 1, 2, 5, 4, 3, 6, 7 } } }
};

static const PacCables GRAFICOS = {
    .grupo = 8,
    .orden = { 0, 4, 2, 6, 1, 5, 3, 7 },
    .bits = { { .de = { 0, 1, 2, 3, 6, 5, 4, 7 } } }
};

static const PacTramo TRAMOS[] = {
    { PAC_REG_PROG, 0x0000, 0x4000, &PROGRAMA },
    { PAC_REG_GFX, 0x0000, 0x2000, &GRAFICOS },
};

static const PacPerfil PERFILES[] = {
    { .dsw = { 0xC9 }, PAC_TRAMOS(TRAMOS), .vector = { { 0xBF, 0x3C }, { 0xC6, 0x40 } }, .vector_cuadro = 0x40 },
};

static const uint16_t VECTORES[] = { 0x003C, 0x0040 };

const PacJuego pac_juego = { .perfiles = PERFILES, .n_perfiles = ROM_N(PERFILES),
    .vectores = VECTORES, .n_vectores = ROM_N(VECTORES) };
