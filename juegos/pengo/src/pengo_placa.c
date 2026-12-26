/*
 * Control de la placa (ver pengo_placa.h).
 */
#include <string.h>

#include "pengo_load.h"
#include "pengo_oraculo.h"
#include "pengo_placa.h"

void pengo_encender(Pengo *g)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->mando, 0, sizeof g->mando);
    g->monedas = g->start = 0;
    plan_encender(g, &pengo_maquina);
}

void pengo_reiniciar(Pengo *g)
{
    plan_reiniciar(g);
}

void pengo_entradas(Pengo *g, const u8 mando[4], u8 monedas, u8 start)
{
    memcpy(g->mando, mando, sizeof g->mando);
    g->monedas = monedas;
    g->start = start;
}

/* POR COMPLETAR (G5): la CPU de sonido y sus chips van en pengo_sonido.c (juegos/snowbros/src/snowbros_sonido.c es el ejemplo con
 * un chip y juegos/xmen/src/xmen_sonido.c, con dos), y esta función pasa ahí */
size_t pengo_audio(Pengo *g, int16_t *muestras, size_t max)
{
    (void)g; (void)muestras; (void)max;
    return 0;
}

/* Lo que la placa hace al empezar el vblank (.vblank: copiar los sprites, por ejemplo) y al terminar el cuadro (.fin: poner al día la
 * CPU de sonido) se agrega aquí; planificador.h dice todo lo que se puede poner */
const PlanPlaca plan_placa = {
    .reiniciar = pengo_reiniciar, .volcado = pengo_oraculo_despues,
};
