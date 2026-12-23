/*
 * El remuestreador «lofi» de MAME 0.289 (el que usa por omisión), para mezclar los chips de una placa igual que MAME: la salida
 * de cada chip va en un anillo de floats a su frecuencia y se suma, con su ganancia, a un bloque a la frecuencia del altavoz.
 * Interpola con cuatro muestras; si la fuente va más rápida que el destino, antes promedia grupos. Port a C de resampler.cpp
 * (ver PROCEDENCIA.md).
 *
 * El resultado depende de dónde empiezan y acaban los bloques (la fase se recalcula al empezar cada uno): para que coincida con
 * MAME hay que mezclar en sus mismos instantes, 50 veces por segundo.
 */
#ifndef REMUESTREO_LOFI_H
#define REMUESTREO_LOFI_H

#include <stdint.h>

typedef struct {
    uint32_t fs, ft;            /* frecuencia de la fuente y del destino, en Hz */
    uint32_t divide, paso;
} Lofi;

void lofi_iniciar(Lofi *r, uint32_t fs, uint32_t ft);

/* Suma en d[0..n) las muestras `desde`..`desde + n - 1` (a ft Hz) de la fuente. `anillo` tiene mascara + 1 floats (potencia de
 * 2) y la muestra i de la fuente está en anillo[i & mascara]; antes de la 0 hay silencio. Tienen que estar generadas todas las
 * que correspondan hasta el final del bloque */
void lofi_mezclar(const Lofi *r, const float *anillo, uint32_t mascara, float *d, uint64_t desde, float ganancia, uint32_t n);

#endif
