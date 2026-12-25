/*
 * El cuadro de X-Men con el código recompilado. Solo se enlaza con el código que genera xmenrecomp: el intérprete del núcleo
 * (nucleos/m68k) no lo necesita.
 */
#include "xmen_recomp.h"

void xmen_cuadro_nativo(Xmen *g)
{
    xmen_cuadro_inicio(g);
    m68k_run_hybrid(g, xmen_despues, m68k_nativo);
    g->cuadros++;
}
