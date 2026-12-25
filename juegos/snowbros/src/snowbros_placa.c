/*
 * Control de la placa de Snow Bros (ver snowbros_placa.h).
 */
#include <string.h>

#include "snowbros_load.h"
#include "snowbros_oraculo.h"
#include "snowbros_placa.h"
#include "snowbros_sonido.h"

void snowbros_encender(Snowbros *g)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->pal, 0, sizeof g->pal);
    memset(g->pal_escrita, 0, sizeof g->pal_escrita);
    memset(g->spr, 0, sizeof g->spr);
    memset(g->spr_vblank, 0, sizeof g->spr_vblank);
    g->p1 = g->p2 = g->monedas = g->start = g->tilt = 0;
    snowbros_sonido_encender(g);
    g->volteo = 0x80;           /* sin voltear: el juego escribe 0x8000 al arrancar */
    plan_encender(g, &snowbros_maquina);
}

void snowbros_reiniciar(Snowbros *g)
{
    snowbros_sonido_reiniciar(g);
    plan_reiniciar(g);
}

void snowbros_entradas(Snowbros *g, u8 p1, u8 p2, u8 monedas, u8 start)
{
    g->p1 = p1;
    g->p2 = p2;
    g->monedas = monedas;
    g->start = start;
}

/* El Pandora dibuja al empezar el vblank */
static void vblank(Snowbros *g) { memcpy(g->spr_vblank, g->spr, sizeof g->spr); }

/* Al acabar el cuadro, el Z80 queda al día */
static void fin(Snowbros *g) { snowbros_sonido_hasta(g, g->cyc); }

const PlanPlaca plan_placa = {
    .reiniciar = snowbros_reiniciar, .vblank = vblank, .fin = fin, .volcado = snowbros_oraculo_despues,
};
