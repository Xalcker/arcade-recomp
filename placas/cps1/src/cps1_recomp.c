/*
 * Despachador del código recompilado de CPS1 (cps1_recomp.h). Solo se enlaza con el código que genera <juego>recomp: el
 * intérprete del núcleo (nucleos/m68k) no lo necesita.
 */
#include "cps1_recomp.h"

/* El código que el juego copia a la RAM no está en el análisis: cuenta como «RAM» en la métrica */
RecompFn ram_lookup(Cps1 *g, u32 pc)
{
    (void)g;
    (void)pc;
    return 0;
}

/* Devuelve 0 si no ejecutó nada: entonces el intérprete hace una instrucción, y la métrica anota el motivo */
int cps1_nativo(Cps1 *g)
{
    u32 pc = g->cpu.pc;
    RecompFn f = recomp_lookup(g, pc);
    g->met_c0 = g->cyc;
    int r = f ? f(g) : 0;
    if (!r) metrica_motivo(g, pc < CPS1_PROG_TAM ? MOTIVO_FALTA : MOTIVO_RAM, pc);
    return r;
}

void cps1_cuadro_nativo(Cps1 *g)
{
    cps1_cuadro_inicio(g);
    m68k_run_hybrid(g, cps1_despues, cps1_nativo);
    g->cuadros++;
}
