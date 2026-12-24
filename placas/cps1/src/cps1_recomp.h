/*
 * Lo que el código generado por <juego>recomp (cps1_gen.h, code_NN.c, dispatch.c) necesita de la placa: el tipo de función
 * generada, las macros de salida de cada instrucción (AFTER y LEAVE) y los despachadores. Mismo contrato que kt2_recomp.h (placas/konami-tmnt2):
 *
 *   - cps1_despues se llama después de cada instrucción, igual en el intérprete (m68k_run) y en el código generado (AFTER);
 *     así la IRQ de vblank y la muestra del oráculo caen en la misma instrucción en los dos caminos. Como mira el PC de la
 *     instrucción que sigue (para saber cuándo muestrea la IRQ), AFTER lo deja puesto antes de llamarla;
 *   - el código generado sale (LEAVE) en cuanto el 68000 tiene una IRQ pendiente que su máscara deja pasar, el bit T, STOP
 *     o una NMI: la interrupción la atiende el bucle de m68k_run_hybrid, no el código generado.
 */
#ifndef CPS1_RECOMP_H
#define CPS1_RECOMP_H

#include "cps1.h"
#include "cps1_placa.h"
#include "metrica.h"

#define UNLIKELY(x) __builtin_expect(!!(x), 0)

/* 0: el PC no es de la función (no se ejecutó nada); 1: corrió y salió; 2: corrió y terminó el cuadro */
typedef int (*RecompFn)(Cps1 *g);

/* PC y cola de prefetch al salir del código generado (como m68k_leave de GENRecomp) */
static inline void m68k_leave(Cps1 *g, u32 pc)
{
    M68k *c = &g->cpu;
    c->pc = pc;
    c->ir = m68k_peek16(g, pc);
    c->irc = m68k_peek16(g, pc + 2);
}

/* Sale de la función generada con el 68000 en `pc_` */
#define LEAVE(pc_) do { m68k_leave(g, (pc_)); return 1; } while (0)

/* Fin de una instrucción que sigue en npc_: la placa al día (cps1_despues, como el intérprete tras cada una) y ¿hay que
 * volver al despachador? */
#define AFTER(npc_) do {                                                              \
        METRICA(g, ins_nat, 1);                                                       \
        METRICA(g, nat, g->cyc - g->met_c0);                                          \
        g->met_c0 = g->cyc;                                                           \
        c->pc = (npc_);                                                               \
        if (UNLIKELY(cps1_despues(g))) { m68k_leave(g, (npc_)); return 2; }           \
        if (UNLIKELY((c->ipl > c->ipm) | c->nmi_edge | c->t | c->stopped)) LEAVE(npc_); \
    } while (0)

/* Generado (dispatch.c): la función que tiene el PC, o 0 */
RecompFn recomp_lookup(Cps1 *g, u32 pc);

/* Código fuera del programa (en RAM, por ejemplo): lo hace el intérprete */
RecompFn ram_lookup(Cps1 *g, u32 pc);

/* El despachador: busca la función del PC y la corre; si no hay, el intérprete ejecuta una instrucción (y la métrica anota
 * por qué). Lo llama m68k_run_hybrid */
int cps1_nativo(Cps1 *g);

/* Un cuadro con el código recompilado (en vez de cps1_cuadro) */
void cps1_cuadro_nativo(Cps1 *g);

#endif
