/*
 * Captain Commando: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).
 *
 * Lo escribió placas/cps1/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su código. No se edita a mano: se vuelve a
 * medir.
 */
#include "cps1_juego.h"

/* El CPS-B, si no es de los que la placa ya conoce */
static const Cps1CpsB CPSB = { 0x20, { 0x2E, 0x2C, 0x2A, 0x28 }, 0x30, { 0x20, 0x12, 0x12 } };

/* En qué banco de los gráficos cae cada código de cada plano */
static const Cps1Mapa MAPA = {
    { 0x20000 }, 2,
    { { CPS1_TILE_OBJ | CPS1_TILE_S2, 0x00000, 0x0FFFF, 0 },
      { CPS1_TILE_S1 | CPS1_TILE_S3, 0x08000, 0x0FFFF, 0 } }
};

static const Cps1Perfil PERFILES[] = {
    { .sets = "captcomm captcommj captcommjr1 captcommr1 captcommu",
      .es = { .cpsb = 0x140, .mul = { 0x04, 0x06, 0x02, CPS1_SIN }, .id_reg = CPS1_SIN, .id = 0,
              .in2_forma = CPS1_IN2_NADA, .in0 = 0x18, .in1 = 0x0, .botones = 2, .extra = { 0x176, 0x178 },
              .extra_cierre = 0x174, .extra_abre = { 0x02, 0x08 }, .dip = { 0xFF, 0xF4, 0x9F }, .latch = 0x180 },
      .video = { .cpsb = &CPSB, .mapa = &MAPA } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x400000, PERFILES, ROM_N(PERFILES) };
