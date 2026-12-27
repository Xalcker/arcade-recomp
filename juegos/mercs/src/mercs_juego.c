/*
 * Mercs: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).
 *
 * Lo escribió placas/cps1/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su código. No se edita a mano: se vuelve a
 * medir.
 */
#include "cps1_juego.h"

/* En qué banco de los gráficos cae cada código de cada plano */
static const Cps1Mapa MAPA = {
    { 0x20000 }, 6,
    { { CPS1_TILE_OBJ, 0x04C00, 0x0A7FF, 0 },
      { CPS1_TILE_S1, 0x00000, 0x00BFF, 0 },
      { CPS1_TILE_S2, 0x00C00, 0x03BFF, 0 },
      { CPS1_TILE_S2, 0x0A800, 0x0B7FF, 0 },
      { CPS1_TILE_S3, 0x03C00, 0x04BFF, 0 },
      { CPS1_TILE_S3, 0x0B800, 0x0BFFF, 0 } }
};

static const Cps1Perfil PERFILES[] = {
    { .sets = "mercs mercsj mercsu mercsur1",
      .es = { .cpsb = 0x140, .mul = CPS1_CUADRADO, .id_reg = 0x20, .id = 0x0402, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .botones = 2, .extra = { 0x176, 0x0 }, .extra_cierre = 0x174,
              .extra_abre = { 0x01, 0x00 }, .sin_prueba = 1, .dip = { 0xFF, 0xFC, 0x9F }, .latch = 0x180 },
      .video = { .cpsb = &cps1_b02, .mapa = &MAPA } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x300000, PERFILES, ROM_N(PERFILES) };
