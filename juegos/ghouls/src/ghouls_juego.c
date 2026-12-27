/*
 * Ghouls'n Ghosts: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).
 *
 * Lo escribió placas/cps1/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su código. No se edita a mano: se vuelve a
 * medir.
 */
#include "cps1_juego.h"

/* En qué banco de los gráficos cae cada código de cada plano */
static const Cps1Mapa MAPA = {
    { 0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000 }, 18,
    { { CPS1_TILE_TODOS, 0x00000, 0x01FFF, 0 },
      { CPS1_TILE_OBJ, 0x02000, 0x03FFF, 5 },
      { CPS1_TILE_TODOS, 0x04000, 0x05FFF, 2 },
      { CPS1_TILE_TODOS, 0x06000, 0x07FFF, 3 },
      { CPS1_TILE_OBJ | CPS1_TILE_S1 | CPS1_TILE_S2, 0x08000, 0x09FFF, 0 },
      { CPS1_TILE_OBJ | CPS1_TILE_S1 | CPS1_TILE_S2, 0x0A000, 0x0BFFF, 1 },
      { CPS1_TILE_TODOS, 0x0C000, 0x0DFFF, 2 },
      { CPS1_TILE_TODOS, 0x0E000, 0x0FFFF, 3 },
      { CPS1_TILE_OBJ | CPS1_TILE_S2 | CPS1_TILE_S3, 0x10000, 0x11FFF, 0 },
      { CPS1_TILE_OBJ | CPS1_TILE_S2 | CPS1_TILE_S3, 0x12000, 0x13FFF, 1 },
      { CPS1_TILE_OBJ | CPS1_TILE_S2 | CPS1_TILE_S3, 0x14000, 0x15FFF, 2 },
      { CPS1_TILE_OBJ | CPS1_TILE_S2 | CPS1_TILE_S3, 0x16000, 0x17FFF, 3 },
      { CPS1_TILE_OBJ | CPS1_TILE_S2 | CPS1_TILE_S3, 0x18000, 0x19FFF, 0 },
      { CPS1_TILE_OBJ | CPS1_TILE_S2 | CPS1_TILE_S3, 0x1A000, 0x1BFFF, 1 },
      { CPS1_TILE_OBJ | CPS1_TILE_S2 | CPS1_TILE_S3, 0x1C000, 0x1DFFF, 2 },
      { CPS1_TILE_OBJ | CPS1_TILE_S2 | CPS1_TILE_S3, 0x1E000, 0x1FFFF, 3 },
      { CPS1_TILE_S1 | CPS1_TILE_S2 | CPS1_TILE_S3, 0x02000, 0x03FFF, 1 },
      { CPS1_TILE_S3, 0x08000, 0x0BFFF, 4 } }
};
static const Cps1Mapa MAPA_2 = {
    { 0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000 }, 6,
    { { CPS1_TILE_OBJ, 0x00000, 0x01FFF, 0 },
      { CPS1_TILE_OBJ, 0x02000, 0x03FFF, 5 },
      { CPS1_TILE_S1, 0x01800, 0x03FFF, 1 },
      { CPS1_TILE_S2, 0x04000, 0x05FFF, 2 },
      { CPS1_TILE_S2, 0x06000, 0x07FFF, 3 },
      { CPS1_TILE_S3, 0x00000, 0x1FFFF, 4 } }
};

static const Cps1Perfil PERFILES[] = {
    { .sets = "ghouls",
      .es = { .cpsb = 0x140, .mul = CPS1_CUADRADO, .id_reg = 0x00, .id = 0x0000, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .botones = 2, .dip = { 0xFF, 0xFD, 0xFF }, .latch = 0x180 },
      .video = { .cpsb = &cps1_b01, .mapa = &MAPA } },
    { .sets = "daimakai",
      .es = { .cpsb = 0x140, .mul = CPS1_CUADRADO, .id_reg = 0x00, .id = 0x0000, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .botones = 2, .dip = { 0xFF, 0xFD, 0xFF }, .latch = 0x180 },
      .video = { .cpsb = &cps1_b01, .mapa = &MAPA_2 } },
    { .sets = "ghoulsu",
      .es = { .cpsb = 0x140, .mul = CPS1_CUADRADO, .id_reg = 0x00, .id = 0x0000, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .botones = 2, .dip = { 0xFF, 0xCD, 0xFF }, .latch = 0x180 },
      .video = { .cpsb = &cps1_b01, .mapa = &MAPA } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x300000, PERFILES, ROM_N(PERFILES) };
