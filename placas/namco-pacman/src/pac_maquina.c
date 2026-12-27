/*
 * Las máquinas (placas/comun/src/arcade_maquina.h), como los machine_config de MAME. Son la misma placa, con el monitor girado, como en
 * casi todos los juegos, o acostado: cuál lleva cada uno sale de su ficha (maquina() en tools/regiones.py). test_describir.py las compara
 * con ella.
 */
#include "pac_load.h"
#include "pac_video.h"

#define MAQUINA(giro) { \
    .chip = { \
        { "maincpu", "Zilog Z80", PAC_RELOJ }, \
        { "namco",   "Namco WSG", PAC_RELOJ / 32u }, \
    }, \
    .ancho = PAC_ANCHO, .alto = PAC_ALTO, .rotacion = giro, .audio_hz = PAC_AUD_HZ, \
    .pantalla = { .pixel_hz = PAC_PIXEL, .pixeles = 384, .lineas = 264, .vblank = 224, .cuadro = 224 }, \
    .irq = { { 224, 1, ARCADE_ASSERT_LINE } }, \
    .perro_cuadros = 16, \
}

const ArcadeMaquina pac_maquina = MAQUINA(90);
const ArcadeMaquina pac_maquina_0 = MAQUINA(0);
const ArcadeMaquina pac_maquina_270 = MAQUINA(270);
