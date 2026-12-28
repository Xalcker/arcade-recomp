/*
 * Cadillacs and Dinosaurs: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).
 *
 * Lo escribió placas/cps1/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su código. No se edita a mano: se vuelve a
 * medir.
 */
#include "cps1_juego.h"

/* El CPS-B, si no es de los que la placa ya conoce */
static const Cps1CpsB CPSB = { 0x0A, { 0x0C, 0x0E, 0x00, 0x02 }, 0x04, { 0x16, 0x16, 0x16 } };

/* En qué banco de los gráficos cae cada código de cada plano */
static const Cps1Mapa MAPA = {
    { 0x20000 }, 1,
    { { CPS1_TILE_TODOS, 0x00000, 0x0FFFF, 0 } }
};

static const Cps1Perfil PERFILES[] = {
    { .sets = "dino dinoa dinoj dinou",
      .kabuki = &cps1_kabuki_2,
      .es = { .cpsb = 0x140, .mul = CPS1_SIN_MUL, .id_reg = CPS1_SIN, .id = 0, .in2_forma = CPS1_IN2_NADA, .in0 = 0x18,
              .in1 = 0x0, .botones = 2, .extra = { 0x71C000, 0x0 }, .extra_cierre = 0x71C004,
              .extra_abre = { 0x02, 0x00 }, .dip = { 0xFF, 0xFF, 0xFF }, .latch = 0x180 },
      .video = { .cpsb = &CPSB, .mapa = &MAPA } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x400000, PERFILES, ROM_N(PERFILES) };
