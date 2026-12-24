/*
 * Lo que el código generado por snowbrosrecomp (snowbros_gen.h, code_NN.c, dispatch.c) necesita de la placa. Lo común (AFTER,
 * LEAVE y el despachador) está en nucleos/m68k_placa; aquí, lo que Snow Bros hace tras cada instrucción: snowbros_despues, igual
 * que en el intérprete, que puede reiniciar el 68000 por el perro guardián (reinicio_wd). Como mira el PC de la instrucción que
 * sigue (para saber cuándo muestrea la IRQ), se lo deja puesto.
 */
#ifndef SNOWBROS_RECOMP_H
#define SNOWBROS_RECOMP_H

#include "snowbros.h"
#include "snowbros_placa.h"

#define M68K_PLACA_DESPUES(g, npc) ((g)->cpu.pc = (npc), snowbros_despues(g))
#define M68K_PLACA_REINICIO(g) ((g)->reinicio_wd)
#include "m68k_placa.h"

/* Un cuadro con el código recompilado (en vez de snowbros_cuadro) */
void snowbros_cuadro_nativo(Snowbros *g);

#endif
