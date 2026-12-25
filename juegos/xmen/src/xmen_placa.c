/*
 * Control de la placa de X-Men (ver xmen_placa.h).
 */
#include <string.h>

#include "xmen_load.h"
#include "xmen_oraculo.h"
#include "xmen_placa.h"

static void chips_a_cero(Xmen *g)
{
    k052109_reset(&g->k052109);
    k053247_reset(&g->k053247);
    k053251_reset(&g->k053251);
    g->k052109.rom = g->tiles;
    g->k052109.rom_mask = XM_TILES_TAM - 1u;
    g->k053247.rom = g->sprites;
    g->k053247.rom_mask = XM_SPRITES_TAM - 1u;
}

void xmen_encender(Xmen *g, const u8 *nv)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->ram2, 0, sizeof g->ram2);
    memset(g->spr, 0, sizeof g->spr);
    memset(g->pal, 0, sizeof g->pal);
    memset(g->pal_escrita, 0, sizeof g->pal_escrita);
    xmen_puertos_en_reposo(g);
    chips_a_cero(g);
    er5911_init(&g->ee, nv ? nv : g->nv_fabrica);
    g->control = 0;
    g->ee_listo_en = 0;
    xmen_sonido_encender(g);
    plan_encender(g, &xmen_maquina);
}

void xmen_reiniciar(Xmen *g)
{
    chips_a_cero(g);
    xmen_sonido_reiniciar(g);
    er5911_reset(&g->ee);
    plan_reiniciar(g);
}

/* Las IRQ solo salen si el juego las tiene habilitadas en el K052109 */
static int irq_abierta(const Xmen *g, int nivel) { (void)nivel; return g->k052109.irq_enable != 0; }

/* Al acabar el cuadro, el Z80 queda al día */
static void fin(Xmen *g)
{
    if (oraculo_activo) xmen_oraculo_vblank(g);     /* la RAM del Z80 del oráculo es la del instante del vblank */
    xmen_sonido_hasta(g, g->cyc);
}

const PlanPlaca plan_placa = {
    .reiniciar = xmen_reiniciar, .irq_abierta = irq_abierta, .fin = fin, .volcado = xmen_oraculo_despues,
};
