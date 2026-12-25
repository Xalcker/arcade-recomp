/*
 * La máquina de X-Men (placas/comun/src/arcade_maquina.h), como en konami/xmen.cpp de MAME: la IRQ 5 sale en la línea 0 y la 3,
 * en la del vblank (240).
 */
#include "xmen_load.h"
#include "xmen_sonido.h"
#include "xmen_video.h"

const ArcadeMaquina xmen_maquina = {
    .chip = {
        { "maincpu", "Motorola MC68000",    XM_RELOJ },
        { "audiocpu", "Zilog Z80",          XM_RELOJ / 2 },
        { "ymsnd",   "YM2151 OPM",          XM_RELOJ / 4 },
        { "k054539", "Konami 054539 ADPCM", XM_AUD_HZ * 384u },
    },
    .ancho = XM_ANCHO, .alto = XM_ALTO, .audio_hz = XM_AUD_HZ,
    .pantalla = { .pixel_hz = 6000000, .pixeles = 384, .lineas = 264, .vblank = 240, .cuadro = 240 },
    .irq = { { 0, 5, ARCADE_HOLD_LINE }, { 240, 3, ARCADE_HOLD_LINE } },
    .perro_ms = 3000,
};
