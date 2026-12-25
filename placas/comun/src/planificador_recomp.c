/*
 * El cuadro con el código recompilado (ver planificador_recomp.h). Va en la biblioteca de lo generado y no en la de la placa: el
 * intérprete no lo necesita.
 */
#include "planificador_recomp.h"

void plan_cuadro_nativo(struct M68K_HOST *g)
{
    plan_cuadro_inicio(g);
    m68k_run_hybrid(g, plan_despues, m68k_nativo);
    g->cuadros++;
}
