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
    e->version = 2;
    e->rom = g->rom;
    e->rom_tam = sizeof g->rom;
    estado_tramo(e, g, offsetof(Puckman, rom));
    ESTADO_APARTE(e, g->trace);
    ESTADO_APARTE(e, g->plan.fijo);
    estado_del_gabinete(e, &g->dsw1, sizeof g->dsw1);
    estado_del_gabinete(e, &g->servicio, sizeof g->servicio);
    estado_del_gabinete(e, &g->mesa, sizeof g->mesa);
    estado_del_gabinete(e, &g->tableros, sizeof g->tableros);
    WsgSalida *s = &g->sonido;
    estado_anillo(e, s->flujo, sizeof s->flujo[0], WSG_FLUJO_ANILLO, estado_flujo_desde(s->hechas, s->rs.fs, s->rs.ft), s->n);
    estado_anillo(e, s->salida, sizeof s->salida[0], WSG_SALIDA_ANILLO, s->leidas, s->hechas);
}
