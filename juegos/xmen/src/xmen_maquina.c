/*
 * La máquina de X-Men (placas/comun/src/arcade_maquina.h), como en konami/xmen.cpp de MAME: la IRQ 5 sale en la línea 0 y la 3,
 * en la del vblank (240).
 */
#include "xmen_load.h"
#include "xmen_placa.h"
#include "xmen_sonido.h"
#include "xmen_video.h"

const ArcadeMaquina xmen_maquina = {
    .chip = {
        { "maincpu", "Motorola MC68000",    XM_RELOJ },
        { "audiocpu", "Zilog Z80",          XM_RELOJ / 2 },
        { "ymsnd",   "YM2151 OPM",          XM_RELOJ / 4 },
        { "k054539", "Konami 054539 ADPCM", XM_AUD_HZ * 384u },
    },
    .ancho = XM_ANCHO, .alto = XM_ALTO, .cuadros_por_segundo = (double)XM_RELOJ / (XM_LINEAS * XM_CICLOS_LINEA),
    .audio_hz = XM_AUD_HZ, .irqs = 1u << 3 | 1u << 5,
};
