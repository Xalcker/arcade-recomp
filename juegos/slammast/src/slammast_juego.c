/*
 * Saturday Night Slam Masters: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).
 *
 * Lo escribió placas/cps1/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su código. No se edita a mano: se vuelve a
 * medir.
 */
#include "cps1_juego.h"

/* El CPS-B, si no es de los que la placa ya conoce */
static const Cps1CpsB CPSB = { 0x16, { 0x00, 0x02, 0x28, 0x2A }, 0x2C, { 0x04, 0x08, 0x10 } };

/* En qué banco de los gráficos cae cada código de cada plano */
static const Cps1Mapa MAPA = {
    { 0x20000 }, 2,
    { { CPS1_TILE_OBJ | CPS1_TILE_S2 | CPS1_TILE_S3, 0x00000, 0x17FFF, 0 },
      { CPS1_TILE_S1, 0x00000, 0x0FFFF, 0 } }
};

static const Cps1Perfil PERFILES[] = {
    { .sets = "slammast mbomberj slammastu",
      .kabuki = &cps1_kabuki_4, .z80_abierto = 1,
      .es = { .cpsb = 0x140, .mul = CPS1_CUADRADO, .id_reg = 0x2E, .id = 0x0C01, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .extra = { 0x71C000, 0x71C002 }, .extra_b3 = 1, .extra_cierre = 0x71C004,
              .extra_abre = { 0x02, 0x08 }, .dip = { 0xFF, 0xFF, 0xFF }, .latch = 0x180 },
      .video = { .cpsb = &CPSB, .mapa = &MAPA } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x600000, PERFILES, ROM_N(PERFILES) };
