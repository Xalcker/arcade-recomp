/*
 * La máquina konami-tmnt2 (placas/comun/src/arcade_maquina.h): la misma para TMNT2 y Sunset Riders. Los chips y sus relojes son
 * los de konami/tmnt2.cpp en MAME; de un juego a otro solo cambia el ancho visible.
 */
#include "kt2_load.h"
#include "kt2_video.h"

const ArcadeMaquina kt2_maquina = {
    .chip = {
        { "maincpu", "Motorola MC68000",   KT2_RELOJ_68000 },
        { "audiocpu", "Zilog Z80",         KT2_RELOJ_68000 / 2 },
        { "ymsnd",   "YM2151 OPM",         KT2_CLK_CHIPS },
        { "k053260", "Konami 053260 KDSC", KT2_CLK_CHIPS },
    },
    .ancho = KT2_ANCHO, .alto = KT2_ALTO, .audio_hz = KS_AUD_HZ,
    .pantalla = { .pixel_hz = 6000000, .pixeles = 384, .lineas = 264, .vblank = 240, .cuadro = 0 },
    .irq = { { 240, 4, ARCADE_ASSERT_LINE } },      /* la suelta el juego, en el registro 0x1D00 del K052109 */
    .perro_ms = 3000,                               /* lo que da MAME por omisión */
};
