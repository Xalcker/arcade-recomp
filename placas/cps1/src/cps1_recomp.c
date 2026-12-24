/*
 * El cuadro de CPS1 con el código recompilado. Solo se enlaza con el código que genera <juego>recomp: el intérprete del núcleo
 * (nucleos/m68k) no lo necesita.
 */
#include "cps1_recomp.h"

void cps1_cuadro_nativo(Cps1 *g)
{
    cps1_cuadro_inicio(g);
    m68k_run_hybrid(g, cps1_despues, m68k_nativo);
    g->cuadros++;
}
