/*
 * Control de la placa de The Simpsons (ver simpsons_placa.h).
 */
#include <string.h>

#include "simpsons_load.h"
#include "simpsons_oraculo.h"
#include "simpsons_placa.h"
#include "simpsons_video.h"

/* Las tres alarmas de cada cuadro, en ciclos desde que empieza el vblank: si se copiaron los sprites, el K053246 avisa con la FIRQ, que
 * luego se suelta (medido en MAME 0.289), y al terminar el vblank se dibuja la imagen */
enum { FASE_NADA, FASE_FIRQ, FASE_SUELTA, FASE_IMAGEN };
static const u32 CUANDO[] = { [FASE_FIRQ] = 128u, [FASE_SUELTA] = 1152u, [FASE_IMAGEN] = 40u * SI_CICLOS_LINEA };

static void poner_fase(Simpsons *g, int fase)
{
    g->fase = (u8)fase;
    plan_alarma(g, g->vblank_ciclo + CUANDO[fase]);
}

void simpsons_conectar(Simpsons *g)
{
    g->k052109.rom = g->tiles;
    g->k052109.rom_mask = SI_TILES_TAM - 1u;
    g->k053247.rom = g->sprites;
    g->k053247.rom_mask = SI_SPRITES_TAM - 1u;
    g->k053247.muestreo_mame = 1;
    g->k053247.dx = -43;
    g->k053247.dy = 23;
}

static void chips_a_cero(Simpsons *g)
{
    k052109_reset(&g->k052109);
    k053247_reset(&g->k053247);
    k053251_reset(&g->k053251);
    g->banco = g->ventana = g->firq_abierta = g->con_dma = g->fase = g->zbanco = 0;
    simpsons_conectar(g);
}

void simpsons_encender(Simpsons *g, const u8 *nv)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->pal, 0, sizeof g->pal);
    memset(g->pal_escrita, 0, sizeof g->pal_escrita);
    memset(g->spr, 0, sizeof g->spr);
    memset(g->ram3000, 0, sizeof g->ram3000);
    memset(g->mando, 0, sizeof g->mando);
    g->monedas = g->prueba = 0;
    chips_a_cero(g);
    er5911_init(&g->ee, nv ? nv : g->nv_fabrica);
    g->ee_listo_en = 0;
    g->vblank_ciclo = 0;
    ks_encender(g);
    plan_encender(g, &simpsons_maquina);
    if (g->fijo.video) memset(g->fijo.video, 0, sizeof *g->fijo.video);
}

void simpsons_reiniciar(Simpsons *g)
{
    chips_a_cero(g);
    ks_reiniciar(g, g->cyc * SI_CICLO);
    er5911_reset(&g->ee);
    plan_reiniciar(g);
}

/* --- El cuadro --- */

static int irq_abierta(const Simpsons *g, int nivel) { return nivel == KON_LA_FIRQ || g->k052109.irq_enable; }

static void vblank(Simpsons *g)
{
    g->vblank_ciclo = g->plan.evento_ciclo;
    ks_hasta(g, g->vblank_ciclo * SI_CICLO);    /* aquí también acaba una franja del Z80 */
    g->con_dma = (u8)k053246_irq_enabled(&g->k053247);
    if (g->con_dma) k053247_dma(&g->k053247, g->spr);
    poner_fase(g, FASE_FIRQ);
}

static void alarma(Simpsons *g)
{
    switch (g->fase) {
    case FASE_FIRQ:
        if (g->con_dma && g->firq_abierta) plan_irq_pedir(g, KON_LA_FIRQ, g->vblank_ciclo + CUANDO[FASE_FIRQ]);
        poner_fase(g, FASE_SUELTA);
        break;
    case FASE_SUELTA:
        plan_irq_soltar(g, KON_LA_FIRQ);
        poner_fase(g, FASE_IMAGEN);
        break;
    default:
        g->fase = FASE_NADA;
        if (g->fijo.video) simpsons_video_dibujar(g);
    }
}

/* Al acabar el cuadro, el Z80 queda al día */
static void fin(Simpsons *g) { ks_hasta(g, g->plan.fin * SI_CICLO); }

const PlanPlaca plan_placa = {
    .reiniciar = simpsons_reiniciar, .vblank = vblank, .irq_abierta = irq_abierta, .fin = fin, .alarma = alarma, .exacta = 1,
    .volcado = simpsons_oraculo_despues,
};
