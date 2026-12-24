/*
 * El cuadro de Snow Bros con el código recompilado. Solo se enlaza con el código que genera snowbrosrecomp: el intérprete del
 * núcleo (nucleos/m68k) no lo necesita.
 */
#include "snowbros_recomp.h"

void snowbros_cuadro_nativo(Snowbros *g)
{
    snowbros_cuadro_inicio(g);
    m68k_run_hybrid(g, snowbros_despues, m68k_nativo);
    g->cuadros++;
}
