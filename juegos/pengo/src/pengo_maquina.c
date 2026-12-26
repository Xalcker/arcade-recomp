/*
 * La máquina (placas/comun/src/arcade_maquina.h), como el machine_config de MAME. test_describir.py la compara con la ficha.
 */
#include "pengo_load.h"
#include "pengo_video.h"

const ArcadeMaquina pengo_maquina = {
    .chip = {
        { "maincpu", "Zilog Z80", PENGO_RELOJ },
        { "namco",   "Namco WSG", PENGO_RELOJ / 32u },
    },
    .ancho = PENGO_ANCHO, .alto = PENGO_ALTO, .rotacion = 90, .audio_hz = PENGO_AUD_HZ,
    .pantalla = { .pixel_hz = PENGO_PIXEL, .pixeles = 384, .lineas = 264, .vblank = 224, .cuadro = 224 },
    .irq = { { 224, 1, ARCADE_ASSERT_LINE } },
    .perro_cuadros = 16,
};
