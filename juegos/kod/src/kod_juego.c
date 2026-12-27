/*
 * The King of Dragons: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).
 *
 * Lo escribió placas/cps1/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su código. No se edita a mano: se vuelve a
 * medir.
 */
#include "cps1_juego.h"

/* El CPS-B, si no es de los que la placa ya conoce */
static const Cps1CpsB CPSB = { 0x20, { 0x2E, 0x2C, 0x2A, 0x28 }, 0x30, { 0x30, 0x08, 0x30 } };

/* En qué banco de los gráficos cae cada código de cada plano */
static const Cps1Mapa MAPA = {
    { 0x20000 }, 4,
    { { CPS1_TILE_OBJ, 0x00000, 0x08FFF, 0 },
      { CPS1_TILE_S1, 0x0C000, 0x0D7FF, 0 },
      { CPS1_TILE_S2, 0x09000, 0x0BFFF, 0 },
      { CPS1_TILE_S3, 0x0D800, 0x0FFFF, 0 } }
};

static const Cps1Perfil PERFILES[] = {
    { .sets = "kod kodj kodja kodr1 kodr2 kodu",
      .es = { .cpsb = 0x140, .mul = { 0x1C, 0x1E, 0x1A, 0x18 }, .id_reg = CPS1_SIN, .id = 0, .in2_forma = CPS1_IN2_NADA,
              .in0 = 0x18, .in1 = 0x0, .botones = 2, .extra = { 0x176, 0x0 }, .extra_cierre = 0x174,
              .extra_abre = { 0x02, 0x00 }, .dip = { 0xFF, 0xFC, 0x9F }, .latch = 0x180 },
      .video = { .cpsb = &CPSB, .mapa = &MAPA } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x400000, PERFILES, ROM_N(PERFILES) };
