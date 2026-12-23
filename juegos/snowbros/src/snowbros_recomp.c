/*
 * Despachador del código recompilado de Snow Bros (snowbros_recomp.h). Solo se enlaza con el código que genera snowbrosrecomp:
 * el intérprete del núcleo (nucleos/m68k) no lo necesita.
 */
#include "snowbros_recomp.h"

/* El código que el juego copiara a la RAM no está en el análisis: cuenta como «RAM» en la métrica */
RecompFn ram_lookup(Snowbros *g, u32 pc)
{
    (void)g;
    (void)pc;
    return 0;
}

/* Devuelve 0 si no ejecutó nada: entonces el intérprete hace una instrucción, y la métrica anota el motivo */
int snowbros_nativo(Snowbros *g)
{
    u32 pc = g->cpu.pc;
    RecompFn f = recomp_lookup(g, pc);
    g->met_c0 = g->cyc;
    int r = f ? f(g) : 0;
    if (!r) metrica_motivo(g, pc < SB_ROM_TAM ? MOTIVO_FALTA : MOTIVO_RAM, pc);
    return r;
}

void snowbros_cuadro_nativo(Snowbros *g)
{
    snowbros_cuadro_inicio(g);
    m68k_run_hybrid(g, snowbros_despues, snowbros_nativo);
    g->cuadros++;
}
