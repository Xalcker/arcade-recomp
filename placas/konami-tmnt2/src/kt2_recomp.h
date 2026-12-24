/*
 * Lo que el código generado por kt2recomp (kt2_gen.h, code_NN.c, dispatch.c) necesita de la placa. Lo común (AFTER, LEAVE y el
 * despachador) está en nucleos/m68k_placa; aquí, lo que la placa hace tras cada instrucción: kt2_despues, igual que en el
 * intérprete, que puede reiniciar el 68000 por el watchdog (reinicio_wd). No mira el PC, así que no se le pone.
 */
#ifndef KT2_RECOMP_H
#define KT2_RECOMP_H

#include "kt2.h"
#include "kt2_placa.h"

#define M68K_PLACA_DESPUES(g, npc) kt2_despues(g)
#define M68K_PLACA_REINICIO(g) ((g)->reinicio_wd)
#include "m68k_placa.h"

/* Un cuadro con el código recompilado (en vez de kt2_cuadro) */
void kt2_cuadro_nativo(Kt2 *g);

#endif
