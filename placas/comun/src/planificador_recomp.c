/*
 * El cuadro con el código recompilado (ver planificador_recomp.h). Va en la biblioteca de lo generado y no en la de la placa: el
 * intérprete no lo necesita.
 */
#include "planificador_recomp.h"

void plan_cuadro_nativo(struct PLACA *g)
{
    plan_cuadro_inicio(g);
    PLAN_CORRER_NATIVO(g);
    g->cuadros++;
}
