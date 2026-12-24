/*
 * Lo que el código generado por nucleos/m68k_gen necesita para correr en una placa: el tipo de función generada, las macros de
 * salida de cada instrucción (AFTER y LEAVE) y el despachador. Sale de recomp.h de GENRecomp (PROCEDENCIA.md).
 *
 * Lo incluye el <prefijo>_recomp.h de la placa, después de definir:
 *
 *   M68K_PLACA_DESPUES(g, npc)   lo que la placa hace tras cada instrucción, con `npc` la dirección de la que sigue. Devuelve
 *                                distinto de 0 al terminar el cuadro. Tiene que dejar lo mismo que el `after` que la placa da
 *                                a m68k_run: así las IRQ, el perro guardián y la muestra del oráculo caen en la misma
 *                                instrucción en los dos caminos. Si mira cpu.pc, tiene que ponerlo antes: el código generado
 *                                no lo lleva al día;
 *   M68K_PLACA_REINICIO(g)       solo si la placa puede reiniciar el 68000 ahí (su perro guardián): el campo que lo dice. El PC
 *                                ya es entonces el del reinicio, y el código generado no deja el suyo.
 *
 * De la estructura de la placa usa cpu, cyc y met_c0 (u64: el ciclo en que empezó lo que falta anotar en la métrica).
 *
 * El código generado sale en cuanto el 68000 tiene una IRQ que su máscara deja pasar, el bit T, STOP o una NMI: eso lo atiende
 * m68k_run_hybrid. Es la misma regla que en el intérprete, instrucción por instrucción y no por bloque.
 */
#ifndef M68K_PLACA_H
#define M68K_PLACA_H

#include "m68k.h"
#include M68K_HOST_HEADER
#include "metrica.h"

#ifndef M68K_PLACA_DESPUES
#error "define M68K_PLACA_DESPUES(g, npc) antes de incluir m68k_placa.h"
#endif

#define M68K_RARO(x) __builtin_expect(!!(x), 0)

/* 0: el PC no es de la función (no se ejecutó nada); 1: corrió y salió; 2: corrió y terminó el cuadro */
typedef int (*RecompFn)(struct M68K_HOST *g);

/* PC y cola de prefetch al salir del código generado */
static inline void m68k_leave(struct M68K_HOST *g, uint32_t pc)
{
    M68k *c = &g->cpu;
    c->pc = pc;
    c->ir = m68k_peek16(g, pc & 0xFFFFFF);
    c->irc = m68k_peek16(g, (pc + 2) & 0xFFFFFF);
}

/* Tras una instrucción que sigue en `npc`: la métrica, la placa al día y si hay que volver al despachador. 0: seguir; si no, lo
 * que devuelve la función generada */
static inline int m68k_tras_instruccion(struct M68K_HOST *g, uint32_t npc)
{
    const M68k *c = &g->cpu;
    METRICA(g, ins_nat, 1);
    METRICA(g, nat, g->cyc - g->met_c0);
    g->met_c0 = g->cyc;
#ifdef M68K_PLACA_REINICIO
    M68K_PLACA_REINICIO(g) = 0;
    const int fin = M68K_PLACA_DESPUES(g, npc);
    if (M68K_RARO(M68K_PLACA_REINICIO(g))) return fin ? 2 : 1;
#else
    const int fin = M68K_PLACA_DESPUES(g, npc);
#endif
    if (M68K_RARO(fin | (c->ipl > c->ipm) | c->nmi_edge | c->t | c->stopped)) {
        m68k_leave(g, npc);
        return fin ? 2 : 1;
    }
    return 0;
}

/* Lo que escribe el generador tras cada instrucción y al salir de una función con el 68000 en `pc_` */
#define AFTER(npc_) do { const int r_ = m68k_tras_instruccion(g, (npc_)); if (M68K_RARO(r_)) return r_; } while (0)
#define LEAVE(pc_) do { m68k_leave(g, (pc_)); return 1; } while (0)

/* Generado (dispatch.c): la función que tiene el PC, o 0 */
RecompFn recomp_lookup(struct M68K_HOST *g, uint32_t pc);

/* Código que no está en lo que se analizó (el que el juego copie a la RAM): lo hace el intérprete */
static inline RecompFn ram_lookup(struct M68K_HOST *g, uint32_t pc)
{
    (void)g;
    (void)pc;
    return 0;
}

/* El despachador, para m68k_run_hybrid: busca la función del PC y la corre. Devuelve 0 si no ejecutó nada: entonces el
 * intérprete hace una instrucción, y la métrica anota por qué */
static inline int m68k_nativo(struct M68K_HOST *g)
{
    const uint32_t pc = g->cpu.pc;
    const RecompFn f = recomp_lookup(g, pc);
    g->met_c0 = g->cyc;
    const int r = f ? f(g) : 0;
    if (!r) metrica_motivo(g, M68K_PC_EN_ROM(g, pc) ? MOTIVO_FALTA : MOTIVO_RAM, pc);
    return r;
}

#endif
