/*
 * La máquina (placas/comun/src/arcade_maquina.h), como el machine_config de MAME. test_describir.py la compara con la ficha.
 */
#include "pengo_load.h"
#include "pengo_video.h"

const ArcadeMaquina pengo_maquina = {
    .chip = {
        { "maincpu", "Zilog Z80", 3072000 },
        { "namco", "Namco WSG", 96000 },
    },
    .ancho = PENGO_ANCHO, .alto = PENGO_ALTO, .audio_hz = PENGO_AUD_HZ,
    .pantalla = { .pixel_hz = 6144000, .pixeles = 384, .lineas = 264, .vblank = 224, .cuadro = 224 },
    /* POR COMPLETAR (G2): en qué línea sale cada IRQ, su nivel y quién la suelta (ARCADE_HOLD_LINE, la CPU al atenderla;
     * ARCADE_ASSERT_LINE, el juego), y a los cuántos milisegundos reinicia el perro guardián (sin él, 0) */
    .irq = { { 224, PENGO_IRQ_CUADRO, ARCADE_HOLD_LINE } },
    .perro_ms = 3000,
};
