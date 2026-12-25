/*
 * La máquina de Snow Bros (placas/comun/src/arcade_maquina.h), como en kaneko/snowbros.cpp de MAME: la IRQ 2 es la del vblank
 * (línea 240) y la 4 y la 3 salen en las líneas 32 y 128.
 */
#include "snowbros_load.h"
#include "snowbros_video.h"

const ArcadeMaquina snowbros_maquina = {
    .chip = {
        { "maincpu", "Motorola MC68000", SB_RELOJ },
        { "soundcpu", "Zilog Z80",       SB_Z80_HZ },
        { "ymsnd",   "YM3812 OPL2",      SB_Z80_HZ / 2 },
    },
    .ancho = SB_ANCHO, .alto = SB_ALTO, .audio_hz = SB_AUD_HZ,
    /* MAME la describe por sus 57,5 cuadros por segundo, de 262 líneas */
    .pantalla = { .pixel_hz = SB_LINEAS_POR_SEG, .pixeles = 1, .lineas = 262, .vblank = 240, .cuadro = 240 },
    .irq = { { 32, 4, ARCADE_ASSERT_LINE }, { 128, 3, ARCADE_ASSERT_LINE }, { 240, 2, ARCADE_ASSERT_LINE } },
    .perro_ms = 3000,
};
