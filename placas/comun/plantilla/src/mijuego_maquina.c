/*
 * La máquina (placas/comun/src/arcade_maquina.h), como el machine_config de MAME. test_describir.py la compara con la ficha.
 */
#include "mijuego_load.h"
#include "mijuego_video.h"

const ArcadeMaquina mijuego_maquina = {
    .chip = {
@CHIPS@
    },
    .ancho = MIJUEGO_ANCHO, .alto = MIJUEGO_ALTO, .audio_hz = MIJUEGO_AUD_HZ,
@PANTALLA@
    /* POR COMPLETAR (G2): en qué línea sale cada IRQ, su nivel y quién la suelta (ARCADE_HOLD_LINE, la CPU al atenderla;
     * ARCADE_ASSERT_LINE, el juego), y a los cuántos milisegundos reinicia el perro guardián (sin él, 0) */
    .irq = { { @VBLANK@, MIJUEGO_IRQ_CUADRO, ARCADE_HOLD_LINE } },
    .perro_ms = 3000,
};
