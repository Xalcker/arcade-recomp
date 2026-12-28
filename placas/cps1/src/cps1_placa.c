/*
 * Control de la placa CPS1 (ver cps1_placa.h).
 */
#include <string.h>

#include "cps1_es.h"
#include "cps1_oraculo.h"
#include "cps1_placa.h"
#include "cps1_qsound.h"
#include "cps1_sonido.h"
#include "cps1_video.h"

void cps1_encender(Cps1 *g)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->vram, 0, sizeof g->vram);
    if (g->ext) memset(g->ext, 0, CPS1_EXT_TAM + CPS1_EXT2_TAM);
    memset(g->pulsado, 0, sizeof g->pulsado);
    g->monedas = g->servicio = g->prueba = 0;
    g->ctl_monedas = 0;             /* con la entrada de monedas cerrada: el juego la abre al arrancar */
    g->monedas_abiertas = 0;
    g->ctl_extra = g->extra_abiertas = 0xFF;        /* la de las monedas 3 y 4 empieza abierta */
    memset(g->cps_a, 0, sizeof g->cps_a);
    memset(g->cps_b, 0, sizeof g->cps_b);
    memset(g->latch, 0, sizeof g->latch);
    cps1_video_encender(g);
    cps1_sonido_encender(g);
    cps1_es_proteger(g);
    plan_encender(g, g->maquina);
}

static void vblank(Cps1 *g)
{
    cps1_video_vblank(g);
    cps1_sonido_vblank(g);
    cps1_es_vblank(g);
}

const PlanPlaca plan_placa = {
    .vblank = vblank, .atendida = cps1_qsound_atender, .volcado = cps1_oraculo_despues, .volcado_iack = cps1_sonido_foto,
};
