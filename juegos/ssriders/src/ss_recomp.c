/*
 * Despachador del código recompilado de Sunset Riders (ss_recomp.h). Solo se enlaza con el código que genera
 * ssrecomp: el intérprete del núcleo (src/nucleos/m68k) no lo necesita.
 */
#include "ss_recomp.h"
#include "ss_sonido.h"

/* El código que el juego copia a la RAM no está en el análisis todavía: cuenta como «RAM» en la métrica */
RecompFn ram_lookup(Ss *g, u32 pc)
{
    (void)g;
    (void)pc;
    return 0;
}

/* Lo llama m68k_run_hybrid antes de cada instrucción (si el CPU puede seguir sin el intérprete). Devuelve 0 si no
 * ejecutó nada: entonces el intérprete hace una instrucción, y la métrica anota el motivo. */
int ss_nativo(Ss *g)
{
    u32 pc = g->cpu.pc;
    RecompFn f = recomp_lookup(g, pc);
    g->met_c0 = g->cyc;
    int r = f ? f(g) : 0;
    if (!r) metrica_motivo(g, pc < SS_ROM_SIZE ? MOTIVO_FALTA : MOTIVO_RAM, pc);
    return r;
}


void ss_cuadro_nativo(Ss *g)
{
    ss_cuadro_inicio(g);
    m68k_run_hybrid(g, ss_despues, ss_nativo);
    ss_audio_hasta(g, g->cyc);
    g->cuadros++;
}
