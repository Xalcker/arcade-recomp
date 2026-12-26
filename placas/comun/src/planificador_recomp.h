/*
 * El planificador con el código recompilado: lo que nucleos/m68k_placa, nucleos/z80_placa, nucleos/konami_placa o nucleos/m6809_placa piden a la
 * placa, igual para todas. Lo incluye el <prefijo>_recomp.h de cada una, que es la cabecera que piden los archivos generados (<prefijo>_gen.h,
 * code_NN.c, dispatch.c).
 */
#ifndef PLANIFICADOR_RECOMP_H
#define PLANIFICADOR_RECOMP_H

#include "cpu.h"
#include PLACA_HEADER

#include "planificador.h"

/* Tras cada instrucción se hace lo mismo que con el intérprete, así que las IRQ, el perro guardián y la muestra del oráculo caen en
 * la misma */
#ifdef PLACA_CPU_Z80

#define Z80_PLACA_DESPUES(g) plan_despues(g)
#define Z80_PLACA_REINICIO(g) ((g)->plan.reinicio)
#include "z80_placa.h"
#define PLAN_CORRER_NATIVO(g) z80_correr(g, plan_despues, z80_nativo)

#elif defined PLACA_CPU_KONAMI

#define KONAMI_PLACA_DESPUES(g) plan_despues(g)
#define KONAMI_PLACA_REINICIO(g) ((g)->plan.reinicio)
#include "konami_placa.h"
#define PLAN_CORRER_NATIVO(g) konami_correr(g, plan_despues, konami_nativo)

#elif defined PLACA_CPU_M6809

#define M6809_PLACA_DESPUES(g) plan_despues(g)
#define M6809_PLACA_REINICIO(g) ((g)->plan.reinicio)
#include "m6809_placa.h"
#define PLAN_CORRER_NATIVO(g) m6809_correr(g, plan_despues, m6809_nativo)

#else

/* m68k_tiempo.h lee el código de la que sigue: hay que dejarle puesto el PC, que el código generado no lleva al día */
#define M68K_PLACA_DESPUES(g, npc) ((g)->cpu.pc = (npc), plan_despues(g))
#define M68K_PLACA_REINICIO(g) ((g)->plan.reinicio)
#include "m68k_placa.h"
#define PLAN_CORRER_NATIVO(g) m68k_run_hybrid(g, plan_despues, m68k_nativo)

#endif

/* Un cuadro con el código recompilado, en vez de plan_cuadro. Está en planificador_recomp.c, que solo se enlaza con lo generado */
void plan_cuadro_nativo(struct PLACA *g);

#endif
