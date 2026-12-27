/*
 * Control de la placa (ver pac_placa.h).
 */
#include <string.h>

#include "pac_juego.h"
#include "pac_oraculo.h"
#include "pac_placa.h"

static int siempre_suena(const Pac *g) { return pac_mapa_de(g)->altavoz == PAC_SIN_SALIDA; }

void pac_encender(Pac *g)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->sprites_xy, 0, sizeof g->sprites_xy);
    g->latch = g->vector = 0;
    memset(&g->escritura, 0, sizeof g->escritura);
    memset(&g->corte, 0, sizeof g->corte);
    wsg_salida_iniciar(&g->sonido, PAC_RELOJ);
    if (siempre_suena(g)) wsg_salida_encender(&g->sonido, g->ondas, 1, 0);
    g->p1 = g->p2 = g->monedas = g->start = 0;
    plan_encender(g, pac_roms.sets[0].maquina);
}

static int irq_abierta(const Pac *g, int nivel) { (void)nivel; return g->latch >> pac_mapa_de(g)->irq & 1; }

void pac_reiniciar(Pac *g)
{
    g->latch = 0;
    if (!siempre_suena(g)) wsg_salida_encender(&g->sonido, g->ondas, 0, g->cyc);
    plan_reiniciar(g);
}

void pac_entradas(Pac *g, u8 p1, u8 p2, u8 monedas, u8 start)
{
    g->p1 = p1;
    g->p2 = p2;
    g->monedas = monedas;
    g->start = start;
}

size_t pac_audio(Pac *g, int16_t *muestras, size_t max) { return wsg_salida_leer(&g->sonido, muestras, max); }

/* La imagen del cuadro anterior ya se dibujó: lo que le llegó tarde se ve en este */
static void empezar_cuadro(Pac *g) { g->corte.tardes = 0; }
static void terminar_cuadro(Pac *g) { wsg_salida_hasta(&g->sonido, g->ondas, g->cyc); }

const PlanPlaca plan_placa = {
    .reiniciar = pac_reiniciar, .cuadro = empezar_cuadro, .irq_abierta = irq_abierta, .fin = terminar_cuadro,
    .volcado = pac_oraculo_despues, .una_cpu = 1,
};
