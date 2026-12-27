/*
 * Willow: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).
 *
 * Lo escribió placas/cps1/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su código. No se edita a mano: se vuelve a
 * medir.
 */
#include "cps1_juego.h"

/* En qué banco de los gráficos cae cada código de cada plano */
static const Cps1Mapa MAPA = {
    { 0x8000, 0x8000 }, 4,
    { { CPS1_TILE_OBJ, 0x00000, 0x04FFF, 0 },
      { CPS1_TILE_S1, 0x07000, 0x07FFF, 0 },
      { CPS1_TILE_S2, 0x00000, 0x03FFF, 1 },
      { CPS1_TILE_S3, 0x05000, 0x06FFF, 0 } }
};

static const Cps1Perfil PERFILES[] = {
    { .sets = "willow willowj willowu willowuo",
      .es = { .cpsb = 0x140, .mul = CPS1_CUADRADO, .id_reg = 0x24, .id = 0x0003, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .dip = { 0xFF, 0xFF, 0xFA }, .latch = 0x180 },
      .video = { .cpsb = &cps1_b03, .mapa = &MAPA } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x400000, PERFILES, ROM_N(PERFILES) };
