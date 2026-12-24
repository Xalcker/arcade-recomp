/*
 * Despachador del código recompilado de la placa konami-tmnt2 (kt2_recomp.h). Solo se enlaza con el código que genera
 * kt2recomp: el intérprete del núcleo (nucleos/m68k) no lo necesita.
 */
#include "kt2_recomp.h"
#include "kt2_sonido.h"

/* El código que el juego copia a la RAM no está en el análisis todavía: cuenta como «RAM» en la métrica */
RecompFn ram_lookup(Kt2 *g, u32 pc)
{
    (void)g;
    (void)pc;
    return 0;
}

/* Lo llama m68k_run_hybrid antes de cada instrucción (si el CPU puede seguir sin el intérprete). Devuelve 0 si no ejecutó nada:
 * entonces el intérprete hace una instrucción, y la métrica anota el motivo. */
int kt2_nativo(Kt2 *g)
{
    u32 pc = g->cpu.pc;
    RecompFn f = recomp_lookup(g, pc);
    g->met_c0 = g->cyc;
    int r = f ? f(g) : 0;
    if (!r) metrica_motivo(g, pc < KT2_ROM_TAM ? MOTIVO_FALTA : MOTIVO_RAM, pc);
    return r;
}

void kt2_cuadro_nativo(Kt2 *g)
{
    kt2_cuadro_inicio(g);
    m68k_run_hybrid(g, kt2_despues, kt2_nativo);
    kt2_audio_hasta(g, g->cyc);    /* igual que kt2_cuadro: el audio llega hasta el final del cuadro */
    g->cuadros++;
}
