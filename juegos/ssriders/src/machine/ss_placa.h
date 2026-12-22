/*
 * Control de la placa: un cuadro del arcade con su IRQ de vblank de nivel 4 y el watchdog.
 * (ss_reset está en ss.h.)
 */
#ifndef SS_PLACA_H
#define SS_PLACA_H

#include "ss.h"

/* Corre un cuadro: SS_CICLOS_CUADRO ciclos del 68000. Al empezar el vblank (línea 240), si el juego
 * habilitó la IRQ del K052109, sube la línea de nivel 4. Si pasan 3 s sin tocar el watchdog, reinicia. */
void ss_cuadro(Ss *g);

/* Lo que pasa tras cada instrucción del 68000 (sonido, vblank, watchdog): 1 si acabó el cuadro. Lo llaman el
 * intérprete y el código recompilado (ss_recomp.h), en el mismo orden. */
int ss_despues(Ss *g);

/* Lo que pasa al empezar cada cuadro (lo llaman ss_cuadro y ss_cuadro_nativo) */
void ss_cuadro_inicio(Ss *g);

#endif
