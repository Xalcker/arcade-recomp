/*
 * Despachador del código recompilado de X-Men (xmen_recomp.h). Solo se enlaza con el código que genera xmenrecomp: el
 * intérprete del núcleo (nucleos/m68k) no lo necesita.
 */
#include "xmen_recomp.h"

/* El código que el juego copiara a la RAM no está en el análisis: cuenta como «RAM» en la métrica */
RecompFn ram_lookup(Xmen *g, u32 pc)
{
    (void)g;
    (void)pc;
    return 0;
}

/* Devuelve 0 si no ejecutó nada: entonces el intérprete hace una instrucción, y la métrica anota el motivo */
int xmen_nativo(Xmen *g)
{
    u32 pc = g->cpu.pc;
    RecompFn f = recomp_lookup(g, pc);
    g->met_c0 = g->cyc;
    int r = f ? f(g) : 0;
    if (!r) metrica_motivo(g, pc < XM_ROM_TAM ? MOTIVO_FALTA : MOTIVO_RAM, pc);
    return r;
}

void xmen_cuadro_nativo(Xmen *g)
{
    xmen_cuadro_inicio(g);
    m68k_run_hybrid(g, xmen_despues, xmen_nativo);
    g->cuadros++;
}
