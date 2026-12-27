/*
 * Varth: Operation Thunderstorm: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).
 *
 * Lo escribió placas/cps1/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su código. No se edita a mano: se vuelve a
 * medir.
 */
#include "cps1_juego.h"

/* El CPS-B, si no es de los que la placa ya conoce */
static const Cps1CpsB CPSB = { 0x20, { 0x2E, 0x2C, 0x2A, 0x28 }, 0x30, { 0x20, 0x04, 0x02 } };

/* En qué banco de los gráficos cae cada código de cada plano */
static const Cps1Mapa MAPA = {
    { 0x20000 }, 1,
    { { CPS1_TILE_TODOS, 0x00000, 0x07FFF, 0 } }
};

static const Cps1Perfil PERFILES[] = {
    { .sets = "varth varthr1 varthu",
      .es = { .cpsb = 0x140, .mul = CPS1_CUADRADO, .id_reg = 0x20, .id = 0x0004, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .dip = { 0xFF, 0xF4, 0x9F }, .latch = 0x180 },
      .video = { .cpsb = &cps1_b04, .mapa = &MAPA } },
    { .sets = "varthj varthjr",
      .es = { .cpsb = 0x140, .mul = { 0x0C, 0x0E, 0x0A, 0x08 }, .id_reg = CPS1_SIN, .id = 0, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .dip = { 0xFF, 0xF4, 0x9F }, .latch = 0x180 },
      .video = { .cpsb = &CPSB, .mapa = &MAPA } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x200000, PERFILES, ROM_N(PERFILES) };
