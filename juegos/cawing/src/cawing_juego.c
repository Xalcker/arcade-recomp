/*
 * Carrier Air Wing: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).
 *
 * Lo escribió placas/cps1/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su código. No se edita a mano: se vuelve a
 * medir.
 */
#include "cps1_juego.h"

/* El CPS-B, si no es de los que la placa ya conoce */
static const Cps1CpsB CPSB = { 0x0C, { 0x0A, 0x08, 0x06, 0x04 }, 0x02, { 0x10, 0x0A, 0x0A } };

/* En qué banco de los gráficos cae cada código de cada plano */
static const Cps1Mapa MAPA = {
    { 0x20000 }, 4,
    { { CPS1_TILE_OBJ | CPS1_TILE_S2, 0x00000, 0x02FFF, 0 },
      { CPS1_TILE_OBJ | CPS1_TILE_S2, 0x05800, 0x07FFF, 0 },
      { CPS1_TILE_S1, 0x05000, 0x057FF, 0 },
      { CPS1_TILE_S3, 0x03000, 0x04FFF, 0 } }
};

static const Cps1Perfil PERFILES[] = {
    { .sets = "cawing cawingj cawingr1 cawingur1",
      .es = { .cpsb = 0x140, .mul = CPS1_SIN_MUL, .id_reg = 0x00, .id = 0x0406, .in2_forma = CPS1_IN2_NADA, .in0 = 0x18,
              .in1 = 0x0, .dip = { 0xFF, 0xFC, 0x9F }, .latch = 0x180 },
      .video = { .cpsb = &CPSB, .mapa = &MAPA } },
    { .sets = "cawingu",
      .es = { .cpsb = 0x140, .mul = CPS1_CUADRADO, .id_reg = 0x20, .id = 0x0005, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .dip = { 0xFF, 0xFC, 0x9F }, .latch = 0x180 },
      .video = { .cpsb = &cps1_b05, .mapa = &MAPA } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x200000, PERFILES, ROM_N(PERFILES) };
