/*
 * Ponpoko: lo que su placa necesita saber de cada set (placas/namco-pacman/src/pac_juego.h). Los tres llevan el mismo hardware.
 */
#include "pac_juego.h"

/* Los chips de los gráficos tienen cruzadas las líneas de dirección: en las losetas van cambiadas las dos mitades de cada 16 bytes y, en los
 * sprites, los 32 bytes empiezan por los 8 últimos (medido comparando los archivos con lo que ve MAME) */
#define DERECHOS .bits = { { .de = { 0, 1, 2, 3, 4, 5, 6, 7 } } }
static const PacCables LOSETAS = { .grupo = 16, .orden = { 8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7 }, DERECHOS };
static const PacCables SPRITES = {
    .grupo = 32,
    .orden = { 24, 25, 26, 27, 28, 29, 30, 31, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23 },
    DERECHOS
};
static const PacTramo TRAMOS[] = { { PAC_REG_GFX, 0x0000, 0x1000, &LOSETAS }, { PAC_REG_GFX, 0x1000, 0x1000, &SPRITES } };

/* Las palancas, los botones y los Start son activos altos; las monedas y el servicio, activos bajos. No tiene interruptor de prueba, y el tipo
 * de mueble va en DSW1 */
static const PacMandos MANDOS = {
    .reposo = PAC_IN0(0xE0), .boton = { PAC_IN0(0x10), PAC_IN1(0x10) }, .moneda = { PAC_IN0(0x20), PAC_IN0(0x40) }, .credito = PAC_IN0(0x80),
    .start = { PAC_IN1(0x20), PAC_IN1(0x40) },
};

static const PacPerfil PERFILES[] = {
    { .dsw = { 0xE1, 0xB1 }, .mandos = &MANDOS, .rom_alta = 1, PAC_TRAMOS(TRAMOS) },
};

const PacJuego pac_juego = { .perfiles = PERFILES, .n_perfiles = ROM_N(PERFILES) };
