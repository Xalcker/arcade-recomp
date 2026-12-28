/*
 * Jump Shot: lo que su placa necesita saber de cada set (placas/namco-pacman/src/pac_juego.h).
 *
 * Lo escribió placas/namco-pacman/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su
 * código. No se edita a mano: se vuelve a medir.
 */
#include "pac_juego.h"

static const PacMandos MANDOS = {
    .reposo = PAC_IN0(0xFF) | PAC_IN1(0xFF),
    .boton = { PAC_IN1(0x20), PAC_IN1(0x40) },
    .moneda = { PAC_IN0(0x20), PAC_IN0(0x40) },
    .credito = PAC_IN0(0x80),
    .prueba = PAC_IN1(0x10),
};

static const PacCables PROGRAMA = {
    .n_elige = 6, .elige = { 0, 2, 5, 7, 9, 11 },
    .fila = { 0, 1, 2, 2, 2, 1, 0, 1, 1, 0, 1, 2, 2, 1, 0, 1, 3, 4, 3, 5, 3, 4, 3, 4, 5, 3, 5, 3, 3, 4, 3, 4, 5, 4, 3, 3, 3, 4, 5, 4, 4, 5, 4, 3, 3, 4, 5, 4, 2, 1, 2, 0, 2, 1, 2, 1, 0, 2, 0, 2, 2, 1, 2, 1 },
    .bits = { { .de = { 0, 1, 2, 3, 4, 5, 6, 7 } },
              { .de = { 6, 2, 1, 7, 3, 4, 0, 5 }, .al_reves = 0xA4 },
              { .de = { 5, 0, 6, 4, 7, 1, 3, 2 }, .al_reves = 0x6E },
              { .de = { 5, 0, 6, 1, 7, 4, 3, 2 }, .al_reves = 0x4E },
              { .de = { 6, 2, 1, 7, 3, 4, 0, 5 }, .al_reves = 0x8C },
              { .de = { 0, 1, 2, 5, 4, 3, 6, 7 }, .al_reves = 0x20 } }
};

static const PacTramo TRAMOS[] = {
    { PAC_REG_PROG, 0x0000, 0x4000, &PROGRAMA },
};

static const PacPerfil PERFILES[] = {
    { .dsw = { 0xDD }, .mandos = &MANDOS, PAC_TRAMOS(TRAMOS) },
};

const PacJuego pac_juego = { .perfiles = PERFILES, .n_perfiles = ROM_N(PERFILES),
    .a_la_vez = 1 };
