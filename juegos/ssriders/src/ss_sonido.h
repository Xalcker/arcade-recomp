/*
 * Sonido de Sunset Riders: el Z80 a 8 MHz con el mapa de MAME (ssriders_audio_map), el K053260 visto
 * desde los dos lados (latches y estado), el kludge del 68000 que pide la IRQ del Z80 y el NMI que el
 * K053260 pide al Z80. Además genera el audio: el YM2151 (nucleos/ym2151/opm.c) y las voces del K053260 (nucleos/k053260/k260.c), mezclados como
 * en MAME (YM2151 a 1,0 y K053260 a 0,70) en estéreo a 55930 Hz; se leen con ss_audio_leer.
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
/* Igual, hasta un ciclo dado del 68000 (el Z80 acaba la instrucción que cruza ese ciclo, como en MAME) */
void ss_sonido_hasta(Ss *g, u64 limite);

/* Genera el audio (YM2151 y K053260, una muestra cada 64 ciclos de 3,579545 MHz = 55930 Hz) hasta el ciclo del 68000 dado */
void ss_audio_hasta(Ss *g, u64 ciclo);

/* Entrega hasta `max` muestras estéreo intercaladas (izquierda, derecha) que no se habían leído; devuelve cuántas.
 * El anillo guarda las últimas SS_AUD_ANILLO: quien no lea cada pocos cuadros pierde las más viejas. */
size_t ss_audio_leer(Ss *g, int16_t *dst, size_t max);

/* Frecuencia de las muestras de ss_audio_leer */
#define SS_AUD_FRECUENCIA 55930u

/* Escritura del 68000 al kludge 0x5C0604: pide la IRQ del Z80 (MAME: HOLD_LINE de IM1) */
void ss_sonido_kludge(Ss *g);

#endif
