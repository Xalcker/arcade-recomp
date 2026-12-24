/*
 * Sonido de la placa konami-tmnt2: el Z80 a 8 MHz con el mapa de MAME (ssriders_audio_map, que usan los dos juegos), el
 * K053260 visto desde los dos lados (latches y estado), el kludge del 68000 que pide la IRQ del Z80 y el NMI que el K053260
 * pide al Z80. Además genera el audio: el YM2151 (nucleos/ym2151) y las voces del K053260 (nucleos/k053260), mezclados como
 * en MAME (YM2151 a 1,0 y K053260 a KT2_AUD_K260_GANANCIA por lado) en estéreo a 55930 Hz; se leen con kt2_audio_leer.
 */
#ifndef KT2_SONIDO_H
#define KT2_SONIDO_H

#include "kt2.h"

/* Encendido: el Z80 en reset, los chips a cero, el temporizador del K053260 en cero y los latches en cero. La RAM del Z80 y
 * el audio generado se borran; el programa del Z80 y las muestras (ya cargados) no se tocan */
void kt2_sonido_encender(Kt2 *g);

/* Reinicio de la placa: el Z80 vuelve a empezar y los chips se reinician, como en MAME. Los latches y la RAM del Z80 no
 * cambian */
void kt2_sonido_reiniciar(Kt2 *g);

/* Lleva el Z80 y el K053260 hasta el ciclo actual del 68000 (g->cyc). Se llama tras cada instrucción */
void kt2_sonido_al_dia(Kt2 *g);
/* Igual, hasta un ciclo dado del 68000 (el Z80 acaba la instrucción que cruza ese ciclo, como en MAME) */
void kt2_sonido_hasta(Kt2 *g, u64 limite);

/* Genera el audio (YM2151 y K053260, una muestra cada 64 ciclos de 3,579545 MHz = 55930 Hz) hasta el ciclo del 68000 dado */
void kt2_audio_hasta(Kt2 *g, u64 ciclo);

/* Entrega hasta `max` muestras estéreo intercaladas (izquierda, derecha) que no se habían leído; devuelve cuántas. El anillo
 * guarda las últimas KT2_AUD_ANILLO: quien no lea cada pocos cuadros pierde las más viejas. */
size_t kt2_audio_leer(Kt2 *g, int16_t *dst, size_t max);

/* Escritura del 68000 al kludge 0x5C0604: pide la IRQ del Z80 (MAME: HOLD_LINE de IM1) */
void kt2_sonido_kludge(Kt2 *g);

#endif
