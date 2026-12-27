/*
 * Las máquinas de CPS1 (placas/comun/src/arcade_maquina.h). Son la misma placa con el 68000 a 10 o a 12 MHz, como
 * cps1_10MHz y cps1_12MHz en capcom/cps1.cpp de MAME, y con el monitor acostado o de pie.
 */
#include "cps1_load.h"
#include "cps1_sonido.h"
#include "cps1_video.h"

/* La única IRQ es la del vblank */
#define MAQUINA(hz, giro) { \
    .chip = { \
        { "maincpu", "Motorola MC68000", hz }, \
        { "audiocpu", "Zilog Z80", CPS1_Z80_HZ }, \
        { "2151", "YM2151 OPM", CPS1_Z80_HZ }, \
        { "oki", "OKI MSM6295 ADPCM", CPS1_OKI_RELOJ }, \
    }, \
    .ancho = CPS1_ANCHO, .alto = CPS1_ALTO, .rotacion = giro, .audio_hz = CPS1_AUD_HZ, \
    .pantalla = { .pixel_hz = 8000000, .pixeles = 512, .lineas = 262, .vblank = 240, .cuadro = 240 }, \
    .irq = { { 240, 2, ARCADE_HOLD_LINE } }, \
}

const ArcadeMaquina cps1_10mhz = MAQUINA(10000000u, 0);
const ArcadeMaquina cps1_12mhz = MAQUINA(12000000u, 0);
const ArcadeMaquina cps1_10mhz_270 = MAQUINA(10000000u, 270);
const ArcadeMaquina cps1_12mhz_270 = MAQUINA(12000000u, 270);
