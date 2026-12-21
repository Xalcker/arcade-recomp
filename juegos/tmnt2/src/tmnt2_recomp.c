/*
 * Despachador del código recompilado de TMNT2 (tmnt2_recomp.h). Solo se enlaza con el código que genera tmnt2recomp: el intérprete
 * del núcleo (nucleos/m68k) no lo necesita.
 */
#include "tmnt2_recomp.h"
#include "tmnt2_sonido.h"

/* El código que el juego copia a la RAM no está en el análisis todavía: cuenta como «RAM» en la métrica */
RecompFn ram_lookup(Tmnt2 *g, u32 pc)
{
    (void)g;
    (void)pc;
    return 0;
}

/* Lo llama m68k_run_hybrid antes de cada instrucción (si el CPU puede seguir sin el intérprete). Devuelve 0 si no ejecutó nada:
 * entonces el intérprete hace una instrucción, y la métrica anota el motivo. */
int tmnt2_nativo(Tmnt2 *g)
{
    u32 pc = g->cpu.pc;
    RecompFn f = recomp_lookup(g, pc);
    g->met_c0 = g->cyc;
    int r = f ? f(g) : 0;
    if (!r) metrica_motivo(g, pc < TMNT2_ROM_TAM ? MOTIVO_FALTA : MOTIVO_RAM, pc);
    return r;
}

void tmnt2_cuadro_nativo(Tmnt2 *g)
{
    tmnt2_cuadro_inicio(g);
    m68k_run_hybrid(g, tmnt2_despues, tmnt2_nativo);
    tmnt2_audio_hasta(g, g->cyc);    /* igual que tmnt2_cuadro: el audio llega hasta el final del cuadro */
    g->cuadros++;
}
