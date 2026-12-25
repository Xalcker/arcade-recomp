/*
 * Control de la placa (ver mijuego_placa.h).
 */
#include <string.h>

#include "mijuego_load.h"
#include "mijuego_oraculo.h"
#include "mijuego_placa.h"

void mijuego_encender(Mijuego *g)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->mando, 0, sizeof g->mando);
    g->monedas = g->start = 0;
    plan_encender(g, &mijuego_maquina);
}

void mijuego_reiniciar(Mijuego *g)
{
    plan_reiniciar(g);
}

void mijuego_entradas(Mijuego *g, const u8 mando[4], u8 monedas, u8 start)
{
    memcpy(g->mando, mando, sizeof g->mando);
    g->monedas = monedas;
    g->start = start;
}

/* POR COMPLETAR (G5): la CPU de sonido y sus chips van en mijuego_sonido.c (juegos/snowbros/src/snowbros_sonido.c es el ejemplo con
 * un chip y juegos/xmen/src/xmen_sonido.c, con dos), y esta función pasa ahí */
size_t mijuego_audio(Mijuego *g, int16_t *muestras, size_t max)
{
    (void)g; (void)muestras; (void)max;
    return 0;
}

/* Lo que la placa hace al empezar el vblank (.vblank: copiar los sprites, por ejemplo) y al terminar el cuadro (.fin: poner al día la
 * CPU de sonido) se agrega aquí; planificador.h dice todo lo que se puede poner */
const PlanPlaca plan_placa = {
    .reiniciar = mijuego_reiniciar, .volcado = mijuego_oraculo_despues,
};
