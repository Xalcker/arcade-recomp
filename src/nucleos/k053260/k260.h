/*
 * K053260 (KDSC): cuatro voces PCM/ADPCM de Konami. Port a C de k053260.cpp de MAME 0.289 (Ernesto Corvi y
 * Alex W. Jackson, BSD-3-Clause). Aquí solo está lo que ve el Z80 (registros de voces, claves, modo) y la mezcla;
 * los latches con la CPU principal y el temporizador del NMI siguen en cada juego.
 *
 * Copia común de arcade-recomp. Sale de ss_k053260.c y ss_k053260.h de Sunset Riders (ver PROCEDENCIA.md); lo único que
 * cambia es que el tamaño de la ROM de muestras ya no es una constante de 1 MB sino un parámetro (rom_tam), y que la
 * dirección es de 21 bits, como el chip (2 MB, `device_rom_interface<21>` en k053260.h de MAME). La estructura K260 es
 * la misma que la de Sunset.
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
#ifndef K260_H
#define K260_H

#include <stdint.h>

/* El chip direcciona 21 bits (2 MB) de ROM de muestras */
#define K260_DIR_MASCARA 0x1FFFFFu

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
/*
 * La ROM de muestras son rom_tam bytes en rom. Una dirección se toma de 21 bits; si cae fuera de la ROM, se repite
 * (dirección mod rom_tam) cuando rom_tam es potencia de 2 y vale 0 si no lo es. Eso es lo que hacían los dos juegos antes
 * de compartir esta copia: Sunset (1 MB) repetía y Simpsons (0x140000) devolvía 0. No se comprobó cuál es el
 * comportamiento de MAME fuera de la región (device_rom_interface no se leyó).
 */

/* Lectura de la ROM por el registro 0x2E (solo con el bit 0 del modo); avanza la posición de la voz 0 */
uint8_t k260_leer_rom(K260 *k, const uint8_t *rom, uint32_t rom_tam);
/* Una muestra de las cuatro voces (izquierda y derecha, ya recortadas a 16 bits con signo) */
void k260_muestra(K260 *k, const uint8_t *rom, uint32_t rom_tam, int32_t salida[2]);

#endif
