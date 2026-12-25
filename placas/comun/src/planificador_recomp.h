/*
 * El planificador con el código recompilado: lo que nucleos/m68k_placa pide a la placa, igual para todas. Lo incluye el
 * <prefijo>_recomp.h de cada una, que es la cabecera que piden los archivos generados (<prefijo>_gen.h, code_NN.c, dispatch.c).
 */
#ifndef PLANIFICADOR_RECOMP_H
#define PLANIFICADOR_RECOMP_H

#include "m68k.h"
#include M68K_HOST_HEADER

#include "planificador.h"

/* Lo mismo que en el intérprete tras cada instrucción, así que las IRQ, el perro guardián y la muestra del oráculo caen en la
 * misma. m68k_tiempo.h lee el código de la que sigue: hay que dejarle puesto el PC, que el código generado no lleva al día */
#ifdef PLAN_SIN_TIEMPOS_DE_MAME
#define M68K_PLACA_DESPUES(g, npc) ((void)(npc), plan_despues(g))
#else
#define M68K_PLACA_DESPUES(g, npc) ((g)->cpu.pc = (npc), plan_despues(g))
#endif
#define M68K_PLACA_REINICIO(g) ((g)->plan.reinicio)
#include "m68k_placa.h"

/* Un cuadro con el código recompilado, en vez de plan_cuadro. Está en planificador_recomp.c, que solo se enlaza con lo generado */
void plan_cuadro_nativo(struct M68K_HOST *g);

#endif
