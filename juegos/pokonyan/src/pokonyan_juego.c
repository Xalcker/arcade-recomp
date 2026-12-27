/*
 * Pokonyan! Balloon: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).
 *
 * Lo escribió placas/cps1/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su código. No se edita a mano: se vuelve a
 * medir.
 */
#include "cps1_juego.h"

/* En qué banco de los gráficos cae cada código de cada plano */
static const Cps1Mapa MAPA = {
    { 0x20000 }, 4,
    { { CPS1_TILE_OBJ, 0x00000, 0x030FF, 0 },
      { CPS1_TILE_S1, 0x06500, 0x07FFF, 0 },
      { CPS1_TILE_S2, 0x03F00, 0x06FFF, 0 },
      { CPS1_TILE_S3, 0x02B00, 0x03FFF, 0 } }
};

static const Cps1Perfil PERFILES[] = {
    { .sets = "pokonyan",
      .es = { .cpsb = 0x140, .mul = { 0x00, 0x02, 0x04, 0x06 }, .id_reg = CPS1_SIN, .id = 0, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .dip = { 0xBE, 0xFB, 0xFF }, .latch = 0x180 },
      .video = { .cpsb = &cps1_b01, .mapa = &MAPA } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x200000, PERFILES, ROM_N(PERFILES) };
