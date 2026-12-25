/*
 * La máquina de The Simpsons, como en konami/simpsons.cpp de MAME. El ancho no es el de MAME, que da 320 columnas: la placa
 * entrega las 288 que se ven.
 */
#include "simpsons_maquina.h"
#include "machine/simpsons.h"
#include "video/video.h"

const ArcadeMaquina simpsons_maquina = {
    .chip = {
        { "maincpu", "KONAMI CPU",         12000000 },      /* corre a la cuarta parte: 3 MHz */
        { "audiocpu", "Zilog Z80",         (uint32_t)Z80_CLOCK },
        { "ymsnd",   "YM2151 OPM",         (uint32_t)Z80_CLOCK },
        { "k053260", "Konami 053260 KDSC", (uint32_t)Z80_CLOCK },
    },
    .ancho = SCREEN_W, .alto = SCREEN_H, .cuadros_por_segundo = FRAME_RATE,
    .audio_hz = 55930,                                      /* 3579545 / 64, redondeado */
};

const char *simpsons_titulo(const char *set)
{
    const ArcadeSet *s = arcade_set(&simpsons_sets, set, NULL, 0);
    return s ? s->titulo : set;
}
