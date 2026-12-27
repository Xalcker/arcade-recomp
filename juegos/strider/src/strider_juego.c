/*
 * Strider: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).
 *
 * Lo escribió placas/cps1/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su código. No se edita a mano: se vuelve a
 * medir.
 */
#include "cps1_juego.h"

/* En qué banco de los gráficos cae cada código de cada plano */
static const Cps1Mapa MAPA = {
    { 0x8000, 0x8000 }, 4,
    { { CPS1_TILE_OBJ, 0x00000, 0x04FFF, 0 },
      { CPS1_TILE_S1, 0x06F00, 0x07FFF, 1 },
      { CPS1_TILE_S2, 0x04000, 0x07FFF, 0 },
      { CPS1_TILE_S3, 0x00000, 0x07FFF, 1 } }
};

static const Cps1Perfil PERFILES[] = {
    { .sets = "strider striderj striderua",
      .es = { .cpsb = 0x140, .mul = CPS1_CUADRADO, .id_reg = 0x00, .id = 0x0000, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .dip = { 0xFF, 0x8D, 0xFF }, .latch = 0x180 },
      .video = { .cpsb = &cps1_b01, .mapa = &MAPA, .estrellas = 0x30 } },
    { .sets = "strideruc",
      .es = { .cpsb = 0x140, .mul = CPS1_CUADRADO, .id_reg = 0x08, .id = 0x0407, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .dip = { 0xFF, 0x8D, 0xFF }, .latch = 0x180 },
      .video = { .cpsb = &cps1_b17, .mapa = &MAPA } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x400000, PERFILES, ROM_N(PERFILES) };
