/*
 * K053260 (KDSC): cuatro voces PCM/ADPCM de Konami. Port a C de k053260.cpp de MAME 0.289 (Ernesto Corvi y
 * Alex W. Jackson, BSD-3-Clause). Aquí solo está lo que ve el Z80 (registros de voces, claves, modo) y la mezcla;
 * los latches con el 68000 y el temporizador del NMI van en ss_sonido.c.
 *
 * Una muestra son 64 ciclos del reloj (3,579545 MHz / 64 = 55930 Hz), igual que el YM2151.
 *
 * BSD 3-Clause License. Copyright (c) Ernesto Corvi, Alex W. Jackson (los titulares que anota el encabezado de
 * k053260.cpp; MAME no anota el año). All rights reserved.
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
#ifndef SS_K053260_H
#define SS_K053260_H

#include <stdint.h>

#define K260_ROM_TAM 0x100000u

typedef struct {
    uint32_t posicion;
    int32_t  vol_pan[2];
    uint16_t contador;
    int8_t   salida;
    uint8_t  sonando;
    uint32_t inicio;
    uint16_t largo;
    uint16_t tono;
    uint8_t  volumen;
    uint8_t  pan;
    uint8_t  bucle;
    uint8_t  kadpcm;
    uint8_t  inverso;
} K260Voz;

typedef struct {
    K260Voz  voz[4];
    uint8_t  llaves;       /* último valor escrito en 0x28 */
    uint8_t  modo;         /* registro 0x2F */
} K260;

void k260_reiniciar(K260 *k);
/* Escritura del Z80 a un registro (0x08-0x2F) */
void k260_escribir(K260 *k, uint8_t reg, uint8_t dato);
/* Estado de las voces (lectura de 0x29): un bit por voz sonando */
uint8_t k260_estado(const K260 *k);
/* Lectura de la ROM por el registro 0x2E (solo con el bit 0 del modo); avanza la posición de la voz 0 */
uint8_t k260_leer_rom(K260 *k, const uint8_t *rom);
/* Una muestra de las cuatro voces (izquierda y derecha, ya recortadas a 16 bits con signo) */
void k260_muestra(K260 *k, const uint8_t *rom, int32_t salida[2]);

#endif
