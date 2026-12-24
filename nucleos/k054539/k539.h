/*
 * K054539 (TOP) de Konami: ocho voces PCM de 8 y 16 bits y DPCM de 4 bits, con reverberación en 32 KB de RAM propia. Port a C de
 * k054539.cpp de MAME 0.289 (Olivier Galibert, BSD-3-Clause; ver PROCEDENCIA.md).
 *
 * Una muestra estéreo son 384 ciclos del reloj (18,432 MHz / 384 = 48000 Hz). Como en MAME, la placa genera las muestras hasta el
 * instante de cada escritura antes de aplicarla; la lectura del estado (0x22C) ve lo que dejó la última muestra generada.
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
#ifndef K539_H
#define K539_H

#include <stdint.h>

#define K539_REGS       0x230u
#define K539_RAM_TAM    0x8000u

typedef struct {
    uint32_t pos, pfrac;
    int32_t  val, pval;
} K539Canal;

typedef struct {
    uint8_t   regs[K539_REGS];
    uint8_t   pos_latch[8][3];      /* la posición escrita con el chip encendido: entra al pulsar la tecla */
    uint8_t   ram[K539_RAM_TAM];    /* reverberación, en muestras de 16 bits little-endian */
    int32_t   reverb_pos;
    int32_t   cur_ptr;              /* puntero del puerto 0x22D */
    uint32_t  rom_sel;              /* 0x22E: banco de ROM de 128 KB, o 0x80 = la RAM */
    K539Canal canal[8];
} K539;

/* Todo a cero (el arranque de MAME) */
void k539_iniciar(K539 *k);

/* El reinicio de la placa: apaga las voces y el chip y borra la RAM; los demás registros quedan */
void k539_reiniciar(K539 *k);

/* reg: 0x000-0x22F */
void k539_escribir(K539 *k, unsigned reg, uint8_t v);

/* La ROM de muestras solo se usa con 0x22D. Con tamaño potencia de 2 se repite en los 16 MB que direcciona el chip */
uint8_t k539_leer(K539 *k, unsigned reg, const uint8_t *rom, uint32_t rom_tam);

/* Una muestra: salida[0] y salida[1] son las salidas 0 y 1 del chip, en unidades de 1/32768 */
void k539_muestra(K539 *k, const uint8_t *rom, uint32_t rom_tam, int32_t salida[2]);

#endif
