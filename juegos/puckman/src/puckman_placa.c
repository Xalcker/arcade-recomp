/*
 * Control de la placa (ver puckman_placa.h).
 */
#include <string.h>

#include "puckman_load.h"
#include "puckman_oraculo.h"
#include "puckman_placa.h"

void puckman_encender(Puckman *g)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->sprites_xy, 0, sizeof g->sprites_xy);
    memset(g->wsg, 0, sizeof g->wsg);
    g->latch = g->vector = 0;
    g->p1 = g->p2 = g->monedas = g->start = g->servicio = 0;
    plan_encender(g, &puckman_maquina);
}

static int irq_abierta(const Puckman *g, int nivel) { (void)nivel; return g->latch >> PM_L_IRQ & 1; }

void puckman_reiniciar(Puckman *g)
{
    g->latch = 0;
    plan_reiniciar(g);
}

void puckman_entradas(Puckman *g, u8 p1, u8 p2, u8 monedas, u8 start)
{
    g->p1 = p1;
    g->p2 = p2;
    g->monedas = monedas;
    g->start = start;
}

/* POR COMPLETAR (G5): el sonido de Namco va en puckman_sonido.c, y esta función pasa ahí */
size_t puckman_audio(Puckman *g, int16_t *muestras, size_t max)
{
    (void)g;
    (void)muestras;
    (void)max;
    return 0;
}

const PlanPlaca plan_placa = {
    .reiniciar = puckman_reiniciar, .irq_abierta = irq_abierta, .volcado = puckman_oraculo_despues,
};
