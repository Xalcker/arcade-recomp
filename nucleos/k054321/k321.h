/*
 * K054321 de Konami (también dentro de los híbridos 054544 y 054986A): tres latches entre la CPU principal y la de sonido y el
 * volumen general de la placa. Port a C de k054321.cpp de MAME 0.289 (Olivier Galibert, BSD-3-Clause; ver PROCEDENCIA.md).
 *
 * La CPU principal lo ve en 16 registros; en el 68000 suelen ir en los bytes impares, así que el registro es
 * (dirección - base) / 2. La de sonido lo ve en 4.
 *
 * BSD 3-Clause License. Copyright (c) Olivier Galibert. All rights reserved.
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
 * following conditions are met: (1) redistributions of source code must retain the above copyright notice, this list of
 * conditions and the following disclaimer; (2) redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided
 * with the distribution; (3) neither the name of the copyright holder nor the names of its contributors may be used
 * to endorse or promote products derived from this software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE.
 */
#ifndef K321_H
#define K321_H

#include <stdint.h>

typedef struct {
    uint8_t latch[3];       /* 0 y 1: hacia el sonido; 2: hacia la CPU principal */
    uint8_t volumen;        /* 0-64; 40 es la ganancia 1 */
    uint8_t activo;         /* bit 1: canal izquierdo; bit 0: derecho */
} K321;

/* Los dos canales callados y el volumen a cero; los latches no cambian */
void k321_reiniciar(K321 *k);

/* La CPU principal: 0 canales activos, 2 volumen a cero, 3 volumen + 1, 6 y 7 latches; 8 ocupado (siempre 0), 10 la respuesta */
void k321_principal_escribir(K321 *k, unsigned reg, uint8_t v);
uint8_t k321_principal_leer(const K321 *k, unsigned reg);

/* La CPU de sonido: escribe su respuesta en 0 y lee los latches en 2 y 3 */
void k321_sonido_escribir(K321 *k, unsigned reg, uint8_t v);
uint8_t k321_sonido_leer(const K321 *k, unsigned reg);

/* Lo que el chip multiplica a cada canal de la mezcla */
void k321_ganancia(const K321 *k, float *izquierdo, float *derecho);

#endif
