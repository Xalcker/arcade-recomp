/*
 * Las máquinas de CPS1 (placas/comun/src/arcade_maquina.h). Son la misma placa con el 68000 a 10 o a 12 MHz, como
 * cps1_10MHz y cps1_12MHz en capcom/cps1.cpp de MAME.
 */
#include "cps1_load.h"
#include "cps1_sonido.h"
#include "cps1_video.h"

/* La imagen sale a 59,64 cuadros por segundo: 8 MHz de píxel y 512 x 262 por cuadro. La única IRQ es la del vblank */
#define MAQUINA(hz) { \
    .chip = { \
        { "maincpu", "Motorola MC68000", hz }, \
        { "audiocpu", "Zilog Z80", CPS1_Z80_HZ }, \
        { "2151", "YM2151 OPM", CPS1_Z80_HZ }, \
        { "oki", "OKI MSM6295 ADPCM", CPS1_OKI_RELOJ }, \
    }, \
    .ancho = CPS1_ANCHO, .alto = CPS1_ALTO, .cuadros_por_segundo = 8000000.0 / (512.0 * 262.0), .audio_hz = CPS1_AUD_HZ, \
    .irqs = 1u << 2, \
}

const ArcadeMaquina cps1_10mhz = MAQUINA(10000000u);
const ArcadeMaquina cps1_12mhz = MAQUINA(12000000u);
