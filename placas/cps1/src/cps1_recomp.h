/*
 * Lo que el código generado por <juego>recomp (cps1_gen.h, code_NN.c, dispatch.c) necesita de la placa. Lo común (AFTER, LEAVE
 * y el despachador) está en nucleos/m68k_placa; aquí, lo que CPS1 hace tras cada instrucción: cps1_despues, igual que en el
 * intérprete. Como mira el PC de la instrucción que sigue (para saber cuándo muestrea la IRQ), se lo deja puesto.
 */
#ifndef CPS1_RECOMP_H
#define CPS1_RECOMP_H

#include "cps1.h"
#include "cps1_placa.h"

#define M68K_PLACA_DESPUES(g, npc) ((g)->cpu.pc = (npc), cps1_despues(g))
#include "m68k_placa.h"

/* Un cuadro con el código recompilado (en vez de cps1_cuadro) */
void cps1_cuadro_nativo(Cps1 *g);

#endif
