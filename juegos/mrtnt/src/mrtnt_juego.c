/*
 * Mr. TNT: lo que su placa necesita saber de cada set (placas/namco-pacman/src/pac_juego.h).
 *
 * Lo escribió placas/namco-pacman/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su
 * código. No se edita a mano: se vuelve a medir.
 */
#include "pac_juego.h"

static const PacMandos MANDOS = {
    .reposo = PAC_IN0(0xFF) | PAC_IN1(0xFF),
    .boton = { PAC_IN1(0x10), PAC_IN1(0x80) },
    .moneda = { PAC_IN0(0x20), PAC_IN0(0x80) },
    .start = { PAC_IN1(0x20), PAC_IN1(0x40) },
    .prueba = PAC_IN0(0x10),
};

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
    { .dsw = { 0xFB }, .mandos = &MANDOS, PAC_TRAMOS(TRAMOS) },
    { .sets = "gorkans", .dsw = { 0xFB }, .mandos = &MANDOS },
};

const PacJuego pac_juego = { .perfiles = PERFILES, .n_perfiles = ROM_N(PERFILES) };
