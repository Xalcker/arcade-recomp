/*
 * La máquina de Neo Geo MVS (placas/comun/src/arcade_maquina.h), como la «neobase» de snk/neogeo.cpp en MAME 0.289. Sus tres IRQ las
 * piden los temporizadores de la placa (neogeo_placa.c): el nivel 1 es el del vblank, el 2 el de la posición de pantalla y el 3 queda
 * pedido al encender.
 */
#include "neogeo.h"
#include "neogeo_load.h"

const ArcadeMaquina neogeo_maquina = {
    .chip = {
        { "maincpu", "Motorola MC68000", NG_RELOJ },
        { "audiocpu", "Zilog Z80", NG_Z80_HZ },
        { "ymsnd", "YM2610 OPNB", NG_YM_HZ },
    },
    .ancho = NG_ANCHO, .alto = NG_ALTO, .audio_hz = NG_AUD_HZ,
    .pantalla = { .pixel_hz = NG_PIXEL_HZ, .pixeles = 384, .lineas = NG_LINEAS, .vblank = NG_LINEA_VBLANK, .cuadro = NG_LINEA_VBLANK },
    .irq = { { NG_LINEA_VBLANK, 1, ARCADE_DE_UN_CHIP }, { 0, 2, ARCADE_DE_UN_CHIP }, { 0, 3, ARCADE_DE_UN_CHIP } },
    .perro_ciclos = 1622015,        /* 3 244 030 pasos del reloj maestro (135 ms) */
};
