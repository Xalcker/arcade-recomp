/*
 * La máquina de Snow Bros (placas/comun/src/arcade_maquina.h), como en kaneko/snowbros.cpp de MAME: la IRQ 2 es la del vblank
 * (línea 240) y la 4 y la 3 salen en las líneas 32 y 128.
 */
#include "snowbros_load.h"
#include "snowbros_placa.h"
#include "snowbros_video.h"

const ArcadeMaquina snowbros_maquina = {
    .chip = {
        { "maincpu", "Motorola MC68000", SB_RELOJ },
        { "soundcpu", "Zilog Z80",       SB_Z80_HZ },
        { "ymsnd",   "YM3812 OPL2",      SB_Z80_HZ / 2 },
    },
    .ancho = SB_ANCHO, .alto = SB_ALTO, .cuadros_por_segundo = (double)SB_LINEAS_POR_SEG / SB_LINEAS, .audio_hz = SB_AUD_HZ,
    .irqs = 1u << 4 | 1u << 3 | 1u << 2,
};
