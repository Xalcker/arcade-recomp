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
    g->latch = g->vector = 0;
    memset(&g->escritura, 0, sizeof g->escritura);
    memset(&g->corte, 0, sizeof g->corte);
    wsg_salida_iniciar(&g->sonido, PM_RELOJ);
    g->p1 = g->p2 = g->monedas = g->start = 0;
    plan_encender(g, &puckman_maquina);
}

static int irq_abierta(const Puckman *g, int nivel) { (void)nivel; return g->latch >> PM_L_IRQ & 1; }

void puckman_reiniciar(Puckman *g)
{
    g->latch = 0;
    wsg_salida_encender(&g->sonido, g->ondas, 0, g->cyc);
    plan_reiniciar(g);
}

void puckman_entradas(Puckman *g, u8 p1, u8 p2, u8 monedas, u8 start)
{
    g->p1 = p1;
    g->p2 = p2;
    g->monedas = monedas;
    g->start = start;
}

size_t puckman_audio(Puckman *g, int16_t *muestras, size_t max) { return wsg_salida_leer(&g->sonido, muestras, max); }

/* La imagen del cuadro anterior ya se dibujó: lo que le llegó tarde se ve en este */
static void empezar_cuadro(Puckman *g) { g->corte.tardes = 0; }
static void terminar_cuadro(Puckman *g) { wsg_salida_hasta(&g->sonido, g->ondas, g->cyc); }

const PlanPlaca plan_placa = {
    .reiniciar = puckman_reiniciar, .cuadro = empezar_cuadro, .irq_abierta = irq_abierta, .fin = terminar_cuadro,
    .volcado = puckman_oraculo_despues, .una_cpu = 1,
};
