/*
 * La máquina (placas/comun/src/arcade_maquina.h), como el machine_config de MAME. test_describir.py la compara con la ficha.
 */
#include "puckman_load.h"
#include "puckman_video.h"

const ArcadeMaquina puckman_maquina = {
    .chip = {
        { "maincpu", "Zilog Z80", PM_RELOJ },
        { "namco",   "Namco WSG", PM_WSG_HZ },
    },
    .ancho = PM_ANCHO, .alto = PM_ALTO, .audio_hz = PM_AUD_HZ,
    .pantalla = { .pixel_hz = PM_PIXEL, .pixeles = 384, .lineas = 264, .vblank = 224, .cuadro = 224 },
    /* POR COMPLETAR (G2): quién suelta la IRQ, y el perro guardián */
    .irq = { { 224, 1, ARCADE_ASSERT_LINE } },
};
