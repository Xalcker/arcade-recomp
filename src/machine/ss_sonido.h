/*
 * Sonido de Sunset Riders: el Z80 a 8 MHz con el mapa de MAME (ssriders_audio_map), el K053260 visto
 * desde los dos lados (latches y estado), el kludge del 68000 que pide la IRQ del Z80 y el NMI que el
 * K053260 pide al Z80. El YM2151 y las voces del K053260 llegan en F5: aquí no suena nada todavía.
 */
#ifndef SS_SONIDO_H
#define SS_SONIDO_H

#include "ss.h"

/* Reloj del K053260 (MAME: 3,579545 MHz). Su temporizador dispara cada 16 ticks; el pin SH1 sube cada 4 disparos */
#define SS_CLK_K053260 3579545u
/* Reloj del YM2151 (MAME: 3,579545 MHz): sus timers A y B cuentan en estos ciclos */
#define SS_CLK_YM 3579545u

/* Encendido: el Z80 en reset, el temporizador del K053260 en cero y los latches en cero */
void ss_sonido_encender(Ss *g);

/* Reinicio de la placa: el Z80 vuelve a empezar, como en MAME. Los latches y la RAM del Z80 no cambian */
void ss_sonido_reiniciar(Ss *g);

/* Lleva el Z80 y el K053260 hasta el ciclo actual del 68000 (g->cyc). Se llama tras cada instrucción */
void ss_sonido_al_dia(Ss *g);

/* Escritura del 68000 al kludge 0x5C0604: pide la IRQ del Z80 (MAME: HOLD_LINE de IM1) */
void ss_sonido_kludge(Ss *g);

#endif
