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
    memset(g->sprites_xy, 0, sizeof g->sprites_xy);
    g->latch = 0;
    memset(&g->escritura, 0, sizeof g->escritura);
    memset(&g->corte, 0, sizeof g->corte);
    wsg_salida_iniciar(&g->sonido, PENGO_RELOJ);
    g->ranuras = 0;
    memset(g->pulso, 0, sizeof g->pulso);
    pengo_entradas(g, 0, 0, 0, 0);
    plan_encender(g, &pengo_maquina);
}

static int irq_abierta(const Pengo *g, int nivel) { (void)nivel; return g->latch >> PENGO_L_IRQ & 1; }

void pengo_reiniciar(Pengo *g)
{
    g->latch = 0;
    wsg_salida_encender(&g->sonido, g->ondas, 0, g->cyc);
    plan_reiniciar(g);
}

void pengo_entradas(Pengo *g, u8 p1, u8 p2, u8 monedas, u8 start)
{
    g->p1 = p1;
    g->p2 = p2;
    g->start = start;
    g->monedas = 0;
    for (int j = 0; j < 3; j++) {
        if ((monedas & ~g->ranuras) >> j & 1 && !g->pulso[j]) g->pulso[j] = 2;
        if (!g->pulso[j]) continue;
        g->pulso[j]--;
        g->monedas |= (u8)(1u << j);
    }
    g->ranuras = monedas;
}

size_t pengo_audio(Pengo *g, int16_t *muestras, size_t max) { return wsg_salida_leer(&g->sonido, muestras, max); }

/* La imagen del cuadro anterior ya se dibujó: lo que le llegó tarde se ve en este */
static void empezar_cuadro(Pengo *g) { g->corte.tardes = 0; }
static void terminar_cuadro(Pengo *g) { wsg_salida_hasta(&g->sonido, g->ondas, g->cyc); }

const PlanPlaca plan_placa = {
    .reiniciar = pengo_reiniciar, .cuadro = empezar_cuadro, .irq_abierta = irq_abierta, .fin = terminar_cuadro,
    .volcado = pengo_oraculo_despues, .una_cpu = 1,
};
