/*
 * La máquina de The Simpsons (placas/comun/src/arcade_maquina.h), como en konami/simpsons.cpp de MAME: la IRQ sale en el vblank y la
 * suelta el juego, en el registro 0x1D00 del K052109. La FIRQ no sale en una línea fija: la pide el K053246 después de copiar los
 * sprites (simpsons_placa.c). El cuadro empieza al terminar el vblank: ahí MAME dibuja la imagen y lee los mandos.
 */
#include "simpsons_load.h"
#include "simpsons_video.h"

#define RELOJ_SONIDO 3579545u

const ArcadeMaquina simpsons_maquina = {
    .chip = {
        { "maincpu", "KONAMI CPU",         4 * SI_RELOJ },      /* el que entra al chip, que corre a la cuarta parte */
        { "audiocpu", "Zilog Z80",         RELOJ_SONIDO },
        { "ymsnd",   "YM2151 OPM",         RELOJ_SONIDO },
        { "k053260", "Konami 053260 KDSC", RELOJ_SONIDO },
    },
    .ancho = SI_ANCHO, .alto = SI_ALTO, .audio_hz = KS_AUD_HZ,
    .pantalla = { .pixel_hz = 6000000, .pixeles = 384, .lineas = 264, .vblank = 240, .cuadro = 16 },
    .irq = { { 240, KON_LA_IRQ, ARCADE_ASSERT_LINE }, { 0, KON_LA_FIRQ, ARCADE_DE_UN_CHIP } },
    .perro_ms = 3000,                                           /* lo que da MAME por omisión */
};
