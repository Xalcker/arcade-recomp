/*
 * Control de la placa (ver puckman_placa.h).
 */
#include <string.h>

#include "puckman_load.h"
#include "puckman_oraculo.h"
#include "puckman_placa.h"
#include "puckman_sonido.h"

void puckman_encender(Puckman *g)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->sprites_xy, 0, sizeof g->sprites_xy);
    g->latch = g->vector = 0;
    g->escribe_cyc = g->escribe_n = g->tardes = 0;
    puckman_sonido_iniciar(g);
    g->p1 = g->p2 = g->monedas = g->start = g->servicio = 0;
    plan_encender(g, &puckman_maquina);
}

static int irq_abierta(const Puckman *g, int nivel) { (void)nivel; return g->latch >> PM_L_IRQ & 1; }

void puckman_reiniciar(Puckman *g)
{
    g->latch = 0;
    puckman_sonido_encender(g, 0, g->cyc);
    plan_reiniciar(g);
}

void puckman_entradas(Puckman *g, u8 p1, u8 p2, u8 monedas, u8 start)
{
    g->p1 = p1;
    g->p2 = p2;
    g->monedas = monedas;
    g->start = start;
}

/* La imagen del cuadro anterior ya se dibujó: lo que le llegó tarde se ve en este */
static void empezar_cuadro(Puckman *g) { g->tardes = 0; }
static void terminar_cuadro(Puckman *g) { puckman_sonido_hasta(g, g->cyc); }

const PlanPlaca plan_placa = {
    .reiniciar = puckman_reiniciar, .cuadro = empezar_cuadro, .irq_abierta = irq_abierta, .fin = terminar_cuadro,
    .volcado = puckman_oraculo_despues,
};
