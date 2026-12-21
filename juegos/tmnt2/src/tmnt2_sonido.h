/*
 * Sonido de TMNT2: el Z80 a 8 MHz con el mapa de MAME (ssriders_audio_map, que usa tmnt2), el K053260 visto desde los dos lados
 * (latches y estado), el kludge del 68000 que pide la IRQ del Z80 y el NMI que el K053260 pide al Z80. Además genera el audio: el
 * YM2151 (nucleos/ym2151) y las voces del K053260 (nucleos/k053260), mezclados como en MAME (tmnt2_state::tmnt2: YM2151 a 1,0 y
 * K053260 a 0,75 por lado) en estéreo a 55930 Hz; se leen con tmnt2_audio_leer.
 *
 * Es el modelo de Sunset Riders (ss_sonido.c), con lo que cambia en este arcade: la mezcla (0,75 en vez de 0,70), el tamaño de la
 * ROM de muestras (2 MB) y el programa del Z80 (063b01.2f).
 */
#ifndef TMNT2_SONIDO_H
#define TMNT2_SONIDO_H

#include "tmnt2.h"

/* Encendido: el Z80 en reset, los chips a cero, el temporizador del K053260 en cero y los latches en cero. La RAM del Z80 y el
 * audio generado se borran; el programa del Z80 y las muestras (ya cargados) no se tocan */
void tmnt2_sonido_encender(Tmnt2 *g);

/* Reinicio de la placa: el Z80 vuelve a empezar y los chips se reinician, como en MAME. Los latches y la RAM del Z80 no cambian */
void tmnt2_sonido_reiniciar(Tmnt2 *g);

/* Lleva el Z80 y el K053260 hasta el ciclo actual del 68000 (g->cyc). Se llama tras cada instrucción */
void tmnt2_sonido_al_dia(Tmnt2 *g);
/* Igual, hasta un ciclo dado del 68000 (el Z80 acaba la instrucción que cruza ese ciclo, como en MAME) */
void tmnt2_sonido_hasta(Tmnt2 *g, u64 limite);

/* Genera el audio (YM2151 y K053260, una muestra cada 64 ciclos de 3,579545 MHz = 55930 Hz) hasta el ciclo del 68000 dado */
void tmnt2_audio_hasta(Tmnt2 *g, u64 ciclo);

/* Entrega hasta `max` muestras estéreo intercaladas (izquierda, derecha) que no se habían leído; devuelve cuántas. El anillo guarda
 * las últimas TMNT2_AUD_ANILLO: quien no lea cada pocos cuadros pierde las más viejas. */
size_t tmnt2_audio_leer(Tmnt2 *g, int16_t *dst, size_t max);

/* Escritura del 68000 al kludge 0x5C0604: pide la IRQ del Z80 (MAME: HOLD_LINE de IM1) */
void tmnt2_sonido_kludge(Tmnt2 *g);

#endif
