/*
 * Knights of the Round: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).
 *
 * Lo escribió placas/cps1/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su código. No se edita a mano: se vuelve a
 * medir.
 */
#include "cps1_juego.h"

/* El CPS-B, si no es de los que la placa ya conoce */
static const Cps1CpsB CPSB = { 0x28, { 0x26, 0x24, 0x22, 0x20 }, 0x30, { 0x20, 0x10, 0x02 } };

/* En qué banco de los gráficos cae cada código de cada plano */
static const Cps1Mapa MAPA = {
    { 0x20000 }, 3,
    { { CPS1_TILE_OBJ | CPS1_TILE_S2, 0x00000, 0x0CFFF, 0 },
      { CPS1_TILE_S1, 0x08000, 0x09FFF, 0 },
      { CPS1_TILE_S3, 0x0D000, 0x0FFFF, 0 } }
};
static const Cps1Mapa MAPA_2 = {
    { 0x20000 }, 4,
    { { CPS1_TILE_OBJ | CPS1_TILE_S2, 0x00000, 0x087FF, 0 },
      { CPS1_TILE_OBJ | CPS1_TILE_S2, 0x09800, 0x0CFFF, 0 },
      { CPS1_TILE_S1, 0x08800, 0x097FF, 0 },
      { CPS1_TILE_S3, 0x0D000, 0x0FFFF, 0 } }
};

static const Cps1Perfil PERFILES[] = {
    { .sets = "knights knightsj knightsu",
      .es = { .cpsb = 0x140, .mul = { 0x04, 0x06, 0x02, CPS1_SIN }, .id_reg = CPS1_SIN, .id = 0,
              .in2_forma = CPS1_IN2_NADA, .in0 = 0x18, .in1 = 0x0, .botones = 2, .extra = { 0x176, 0x0 },
              .extra_cierre = 0x174, .extra_abre = { 0x02, 0x00 }, .dip = { 0xFF, 0xFC, 0x9F }, .latch = 0x180 },
      .video = { .cpsb = &CPSB, .mapa = &MAPA } },
    { .sets = "knightsja",
      .es = { .cpsb = 0x140, .mul = { 0x04, 0x06, 0x02, CPS1_SIN }, .id_reg = CPS1_SIN, .id = 0,
              .in2_forma = CPS1_IN2_NADA, .in0 = 0x18, .in1 = 0x0, .botones = 2, .extra = { 0x176, 0x0 },
              .extra_cierre = 0x174, .extra_abre = { 0x02, 0x00 }, .dip = { 0xFF, 0xFC, 0x9F }, .latch = 0x180 },
      .video = { .cpsb = &CPSB, .mapa = &MAPA_2 } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x400000, PERFILES, ROM_N(PERFILES) };
