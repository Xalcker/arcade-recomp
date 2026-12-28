/*
 * Birdiy: lo que su placa necesita saber de cada set (placas/namco-pacman/src/pac_juego.h).
 *
 * Lo escribió placas/namco-pacman/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su
 * código. No se edita a mano: se vuelve a medir.
 */
#include "pac_juego.h"

static const PacMandos MANDOS = {
    .reposo = PAC_IN0(0xFF) | PAC_IN1(0xFF),
    .boton = { PAC_IN1(0x10), PAC_IN1(0x80) },
    .moneda = { PAC_IN0(0x20), PAC_IN0(0x40) },
    .credito = PAC_IN0(0x80),
    .start = { PAC_IN1(0x20), PAC_IN1(0x40) },
};

static const PacMapa MAPA = {
    .sonido = 0x80, .sprites = 0xA0, .nadie = 0x00, .irq = 1, .altavoz = PAC_SIN_SALIDA, .volteo = 3, .girados = 1,
};

static const PacPerfil PERFILES[] = {
    { .dsw = { 0xE9 }, .mandos = &MANDOS, .mapa = &MAPA },
};

const PacJuego pac_juego = { .perfiles = PERFILES, .n_perfiles = ROM_N(PERFILES) };
