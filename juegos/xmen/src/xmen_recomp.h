/*
 * Lo que el código generado por xmenrecomp (xmen_gen.h, code_NN.c, dispatch.c) necesita de la placa: el tipo de función
 * generada, las macros de salida de cada instrucción (AFTER y LEAVE) y los despachadores. Mismo contrato que
 * snowbros_recomp.h:
 *
 *   - xmen_despues se llama después de cada instrucción, igual en el intérprete (m68k_run) y en el código generado (AFTER);
 *     así las IRQ, el perro guardián y la muestra del oráculo caen en la misma instrucción en los dos caminos. Como mira el PC
 *     de la instrucción que sigue (para saber cuándo muestrea la IRQ), AFTER lo deja puesto antes de llamarla;
 *   - el código generado sale (LEAVE) en cuanto el 68000 tiene una IRQ pendiente que su máscara deja pasar, el bit T, STOP o una
 *     NMI: la interrupción la atiende el bucle de m68k_run_hybrid, no el código generado;
 *   - si el perro guardián reinicia el 68000 (reinicio_wd), el PC ya es el del reinicio y el código generado no deja el suyo.
 */
#ifndef XMEN_RECOMP_H
#define XMEN_RECOMP_H

#include "metrica.h"
#include "xmen.h"
#include "xmen_placa.h"

#define UNLIKELY(x) __builtin_expect(!!(x), 0)

/* 0: el PC no es de la función (no se ejecutó nada); 1: corrió y salió; 2: corrió y terminó el cuadro */
typedef int (*RecompFn)(Xmen *g);

/* PC y cola de prefetch al salir del código generado (como m68k_leave de GENRecomp) */
static inline void m68k_leave(Xmen *g, u32 pc)
{
    M68k *c = &g->cpu;
    c->pc = pc;
    c->ir = m68k_peek16(g, pc & 0xFFFFFF);
    c->irc = m68k_peek16(g, (pc + 2) & 0xFFFFFF);
}

/* Sale de la función generada con el 68000 en `pc_` */
#define LEAVE(pc_) do { m68k_leave(g, (pc_)); return 1; } while (0)

/* Fin de una instrucción que sigue en npc_: la placa al día (xmen_despues, como el intérprete tras cada una) y ¿hay que
 * volver al despachador? */
#define AFTER(npc_) do {                                                              \
        METRICA(g, ins_nat, 1);                                                       \
        METRICA(g, nat, g->cyc - g->met_c0);                                          \
        g->met_c0 = g->cyc;                                                           \
        g->reinicio_wd = 0;                                                           \
        c->pc = (npc_);                                                               \
        int fin_ = xmen_despues(g);                                                   \
        int wd_ = g->reinicio_wd;                                                     \
        if (UNLIKELY(fin_)) { if (!wd_) m68k_leave(g, (npc_)); return 2; }            \
        if (UNLIKELY(wd_)) return 1;                                                  \
        if (UNLIKELY((c->ipl > c->ipm) | c->nmi_edge | c->t | c->stopped)) LEAVE(npc_); \
    } while (0)

/* Generado (dispatch.c): la función que tiene el PC, o 0 */
RecompFn recomp_lookup(Xmen *g, u32 pc);

/* Código fuera del programa (en RAM, por ejemplo): lo hace el intérprete */
RecompFn ram_lookup(Xmen *g, u32 pc);

/* El despachador: busca la función del PC y la corre; si no hay, el intérprete ejecuta una instrucción (y la métrica anota
 * por qué). Lo llama m68k_run_hybrid */
int xmen_nativo(Xmen *g);

/* Un cuadro con el código recompilado (en vez de xmen_cuadro) */
void xmen_cuadro_nativo(Xmen *g);

#endif
