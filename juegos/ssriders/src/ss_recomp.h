/*
 * Lo que el código generado por ssrecomp (ss_gen.h, code_NN.c, dispatch.c) necesita de la placa: el tipo de función
 * generada, las macros de salida de cada instrucción (AFTER y LEAVE) y los despachadores. Mismo contrato que
 * gen/src/runtime/recomp.h de GENRecomp; la diferencia es el watchdog: si reinicia el 68000 (reinicio_wd), el PC ya
 * es el del reinicio y el código generado no vuelve a dejar el suyo.
 */
#ifndef SS_RECOMP_H
#define SS_RECOMP_H

#include "ss.h"
#include "ss_placa.h"
#include "metrica.h"

#define UNLIKELY(x) __builtin_expect(!!(x), 0)

/* 0: el PC no es de la función (no se ejecutó nada); 1: corrió y salió; 2: corrió y terminó el cuadro */
typedef int (*RecompFn)(Ss *g);

/* PC y cola de prefetch al salir del código generado (como m68k_leave de GENRecomp) */
static inline void m68k_leave(Ss *g, u32 pc)
{
    M68k *c = &g->cpu;
    c->pc = pc;
    c->ir = m68k_peek16(g, pc & 0xFFFFFF);
    c->irc = m68k_peek16(g, (pc + 2) & 0xFFFFFF);
}

/* Sale de la función generada con el 68000 en `pc_` */
#define LEAVE(pc_) do { m68k_leave(g, (pc_)); return 1; } while (0)

/* Fin de una instrucción que sigue en npc_: la placa al día (ss_despues, como el intérprete tras cada una) y ¿hay
 * que volver al despachador? */
#define AFTER(npc_) do {                                                              \
        METRICA(g, ins_nat, 1);                                                       \
        METRICA(g, nat, g->cyc - g->met_c0);                                          \
        g->met_c0 = g->cyc;                                                           \
        g->reinicio_wd = 0;                                                           \
        int fin_ = ss_despues(g);                                                     \
        int wd_ = g->reinicio_wd;                                                     \
        if (UNLIKELY(fin_)) { if (!wd_) m68k_leave(g, (npc_)); return 2; }           \
        if (UNLIKELY(wd_)) return 1;                                                  \
        if (UNLIKELY((c->ipl > c->ipm) | c->nmi_edge | c->t | c->stopped)) LEAVE(npc_); \
    } while (0)

/* Generado por ssrecomp (dispatch.c): la función que tiene el PC, o 0 */
RecompFn recomp_lookup(Ss *g, u32 pc);

/* Código aprendido de la RAM (todavía no: el juego no corre código de RAM que el análisis no vea) */
RecompFn ram_lookup(Ss *g, u32 pc);

/* El despachador: busca la función del PC y la corre; si no hay, el intérprete ejecuta una instrucción (y la métrica
 * anota por qué). Lo llama m68k_run_hybrid. */
int ss_nativo(Ss *g);

/* Un cuadro con el código recompilado (en vez de m68k_run) */
void ss_cuadro_nativo(Ss *g);

#endif
