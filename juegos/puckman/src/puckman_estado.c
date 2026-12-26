/*
 * El estado guardado (ver puckman_estado.h). Un puntero nuevo en la estructura se aparta aquí. Cuando el juego ya esté publicado,
 * cambiar la estructura sube la versión.
 */
#include <string.h>

#include "puckman_estado.h"

void puckman_estado(Puckman *g, EstadoPlaca *e)
{
    memset(e, 0, sizeof *e);
    e->magia = 0x314D4B50u;         /* «PKM1» */
    e->version = 1;
    e->rom = g->rom;
    e->rom_tam = sizeof g->rom;
    estado_tramo(e, g, offsetof(Puckman, rom));
    ESTADO_APARTE(e, g->trace);
    ESTADO_APARTE(e, g->plan.fijo);
    estado_del_gabinete(e, &g->dsw1, sizeof g->dsw1);
    estado_del_gabinete(e, &g->servicio, sizeof g->servicio);
    estado_del_gabinete(e, &g->mesa, sizeof g->mesa);
    estado_del_gabinete(e, &g->tableros, sizeof g->tableros);
    estado_anillo(e, g->wsg_f, sizeof g->wsg_f[0], PM_FLUJO_ANILLO, estado_flujo_desde(g->aud_n, g->rs.fs, g->rs.ft), g->wsg_n);
    estado_anillo(e, g->salida, sizeof g->salida[0], PM_AUD_ANILLO, g->aud_leidas, g->aud_n);
}
