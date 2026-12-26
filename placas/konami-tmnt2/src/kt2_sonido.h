/*
 * Sonido de la placa konami-tmnt2: el Z80 a 8 MHz con el mapa de MAME (ssriders_audio_map, que usan los dos juegos), el
 * K053260 visto desde los dos lados (latches y estado), el kludge del 68000 que pide la IRQ del Z80 y el NMI que el K053260
 * pide al Z80. Además genera el audio: el YM2151 (nucleos/ym2151) y las voces del K053260 (nucleos/k053260), mezclados como en
 * MAME (YM2151 a 1,0 y K053260 a KT2_AUD_K260_GANANCIA por lado; nucleos/remuestreo) en estéreo a 48000 Hz, en bloques, 50 veces
 * por segundo.
 *
 * El Z80 va detrás del 68000 y se pone al día solo cuando hace falta: si el 68000 toca el K053260 o pide su IRQ, y al terminar
 * cada cuadro. Hasta dónde llega lo dicen las franjas de tiempo de MAME (ver kt2_sonido.c).
 */
#ifndef KT2_SONIDO_H
#define KT2_SONIDO_H

#include "kt2.h"

/* Encendido: el Z80 en reset, los chips a cero, el temporizador del K053260 en cero y los latches en cero. La RAM del Z80 y
 * el audio generado se borran; el programa del Z80 y las muestras (ya cargados) no se tocan */
void kt2_sonido_encender(Kt2 *g);

/* Reinicio de la placa en ese ciclo del 68000: el Z80 vuelve a empezar y los chips se reinician, como en MAME. Los latches y la
 * RAM del Z80 no cambian */
void kt2_sonido_reiniciar(Kt2 *g, u64 ciclo);

/* Las franjas que ya terminaron en ese ciclo del 68000: es lo que el 68000 puede ver del Z80 */
void kt2_sonido_franjas(Kt2 *g, u64 ciclo);
/* Todo, hasta ese ciclo del 68000 (el Z80 acaba la instrucción que lo cruza, salvo que toque un chip después) */
void kt2_sonido_hasta(Kt2 *g, u64 ciclo);

/* Entrega hasta `max` muestras estéreo intercaladas (izquierda, derecha) que no se habían leído; devuelve cuántas. El anillo
 * guarda las últimas KT2_AUD_ANILLO: quien no lea cada pocos cuadros pierde las más viejas. */
size_t kt2_audio_leer(Kt2 *g, int16_t *dst, size_t max);

/* El 68000 lee uno de los dos bytes que le deja el Z80 (0x5C0601 y 0x5C0603), escribe uno de los suyos o pide la IRQ del Z80 en el
 * kludge 0x5C0604 (MAME: HOLD_LINE de IM1) */
u8   kt2_sonido_leer(Kt2 *g, unsigned i);
void kt2_sonido_escribir(Kt2 *g, unsigned i, u8 dato);
void kt2_sonido_kludge(Kt2 *g);

/* La RAM del Z80 como la ve MAME desde el 68000 en ese ciclo, a media instrucción si hace falta (el volcado del oráculo) */
void kt2_sonido_foto(Kt2 *g, u64 ciclo, u8 *zram);

#endif
