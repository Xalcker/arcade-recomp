/*
 * La máquina (placas/comun/src/arcade_maquina.h), como el machine_config de MAME. test_describir.py la compara con la ficha.
 */
#include "pac_load.h"
#include "pac_video.h"

const ArcadeMaquina pac_maquina = {
    .chip = {
        { "maincpu", "Zilog Z80", PAC_RELOJ },
        { "namco",   "Namco WSG", PAC_RELOJ / 32u },
    },
    .ancho = PAC_ANCHO, .alto = PAC_ALTO, .rotacion = 90, .audio_hz = PAC_AUD_HZ,
    .pantalla = { .pixel_hz = PAC_PIXEL, .pixeles = 384, .lineas = 264, .vblank = 224, .cuadro = 224 },
    .irq = { { 224, 1, ARCADE_ASSERT_LINE } },
    .perro_cuadros = 16,
};
