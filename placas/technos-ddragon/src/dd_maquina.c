/*
 * La máquina de la placa technos-ddragon (placas/comun/src/arcade_maquina.h), como en technos/ddragon.cpp de MAME. Las CPU que no son la
 * principal y los chips de sonido los dice cada juego (DD_CHIPS). Las tres interrupciones salen de la cuenta de líneas o de la segunda CPU, y el
 * juego las suelta escribiendo en la placa: las lleva dd_placa.c. El cuadro del oráculo es la NMI, una por vblank.
 */
#include "dd_load.h"

#define DD_AUDIO_HZ 48000

const ArcadeMaquina dd_maquina = {
    .chip = { { "maincpu", "Hitachi HD6309E", DD_RELOJ }, DD_CHIPS },
    .ancho = DD_ANCHO, .alto = DD_ALTO, .audio_hz = DD_AUDIO_HZ,
    .pantalla = { .pixel_hz = DD_PIXEL_HZ, .pixeles = DD_PIXELES, .lineas = DD_LINEAS, .vblank = DD_VBLANK, .cuadro = DD_VBLANK },
    .irq = { { 0, M9_LA_IRQ, ARCADE_DE_UN_CHIP }, { 0, M9_LA_FIRQ, ARCADE_DE_UN_CHIP }, { DD_VBLANK, M9_LA_NMI, ARCADE_DE_UN_CHIP } },
};
