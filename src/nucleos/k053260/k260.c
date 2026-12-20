/*
 * K053260: port a C de k053260.cpp de MAME 0.289 (ver k260.h). Copia común de arcade-recomp (ver PROCEDENCIA.md): sale de
 * ss_k053260.c de Sunset Riders, con el tamaño de la ROM como parámetro.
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
#include <string.h>

#include "k260.h"

#define RELOJES_POR_MUESTRA 64

/* Byte de la ROM de muestras en una dirección del chip (ver k260.h) */
static uint8_t byte_rom(const uint8_t *rom, uint32_t rom_tam, uint32_t dir)
{
    dir &= K260_DIR_MASCARA;
    if (rom_tam == 0) return 0;
    if (dir < rom_tam) return rom[dir];
    return (rom_tam & (rom_tam - 1u)) == 0 ? rom[dir & (rom_tam - 1u)] : 0;
}

/* Multiplicadores de pan en formato 1.16 (ángulos de 0, 24, 35, 45, 55, 66 y 90 grados) */
static const int32_t PAN_MUL[8][2] = {
    { 0, 0 }, { 65536, 0 }, { 59870, 26656 }, { 53684, 37950 },
    { 46341, 46341 }, { 37950, 53684 }, { 26656, 59870 }, { 0, 65536 }
};

static void actualizar_pan(K260Voz *v)
{
    v->vol_pan[0] = (int32_t)v->volumen * PAN_MUL[v->pan][0];
    v->vol_pan[1] = (int32_t)v->volumen * PAN_MUL[v->pan][1];
}

static void voz_reiniciar(K260Voz *v)
{
    memset(v, 0, sizeof *v);
    actualizar_pan(v);
}

void k260_reiniciar(K260 *k)
{
    /* como device_reset de MAME: solo las voces; el modo y las teclas conservan su valor */
    for (int i = 0; i < 4; i++) voz_reiniciar(&k->voz[i]);
}

static void voz_registro(K260Voz *v, uint8_t reg, uint8_t d)
{
    switch (reg & 7) {
    case 0: v->tono = (uint16_t)((v->tono & 0x0f00) | d); break;
    case 1: v->tono = (uint16_t)((v->tono & 0x00ff) | ((d << 8) & 0x0f00)); break;
    case 2: v->largo = (uint16_t)((v->largo & 0xff00) | d); break;
    case 3: v->largo = (uint16_t)((v->largo & 0x00ff) | (d << 8)); break;
    case 4: v->inicio = (v->inicio & 0x1fff00u) | d; break;
    case 5: v->inicio = (v->inicio & 0x1f00ffu) | ((uint32_t)d << 8); break;
    case 6: v->inicio = (v->inicio & 0x00ffffu) | (((uint32_t)d << 16) & 0x1f0000u); break;
    case 7: v->volumen = d & 0x7f; actualizar_pan(v); break;
    }
}

static void voz_llave_on(K260Voz *v)
{
    v->posicion = v->kadpcm ? 1 : 0;       /* en ADPCM el bit bajo es el nibble: se empieza en 1 por el preincremento */
    v->contador = (uint16_t)(0x1000 - RELOJES_POR_MUESTRA);   /* fuerza actualizar en la próxima muestra */
    v->salida = 0;
    v->sonando = 1;
}

static void voz_llave_off(K260Voz *v)
{
    v->posicion = 0;
    v->salida = 0;
    v->sonando = 0;
}

void k260_escribir(K260 *k, uint8_t reg, uint8_t d)
{
    reg &= 0x3f;
    if (reg >= 0x08 && reg <= 0x27) {
        voz_registro(&k->voz[(reg - 8) / 8], reg, d);
        return;
    }
    switch (reg) {
    case 0x28: {                           /* tecla on/off e inversión */
        uint8_t subida = (uint8_t)(d & ~k->llaves);
        for (int i = 0; i < 4; i++) {
            k->voz[i].inverso = (d >> (i | 4)) & 1;
            if ((subida >> i) & 1) voz_llave_on(&k->voz[i]);
            else if (!((d >> i) & 1)) voz_llave_off(&k->voz[i]);
        }
        k->llaves = d;
        break;
    }
    case 0x2a:                             /* bucle y PCM/ADPCM */
        for (int i = 0; i < 4; i++) {
            k->voz[i].bucle = (d >> i) & 1;
            k->voz[i].kadpcm = (d >> (i | 4)) & 1;
        }
        break;
    case 0x2c:                             /* pan de las voces 0 y 1 */
        k->voz[0].pan = d & 7; actualizar_pan(&k->voz[0]);
        k->voz[1].pan = (d >> 3) & 7; actualizar_pan(&k->voz[1]);
        break;
    case 0x2d:                             /* pan de las voces 2 y 3 */
        k->voz[2].pan = d & 7; actualizar_pan(&k->voz[2]);
        k->voz[3].pan = (d >> 3) & 7; actualizar_pan(&k->voz[3]);
        break;
    case 0x2f:
        k->modo = d;                       /* bit 0: leer ROM por 0x2E; bit 1: salida de sonido */
        break;
    default:
        break;
    }
}

uint8_t k260_estado(const K260 *k)
{
    uint8_t r = 0;
    for (int i = 0; i < 4; i++) r |= (uint8_t)(k->voz[i].sonando << i);
    return r;
}

uint8_t k260_leer_rom(K260 *k, const uint8_t *rom, uint32_t rom_tam)
{
    K260Voz *v = &k->voz[0];
    uint32_t dir = v->inicio + v->posicion;
    v->posicion = (v->posicion + 1) & 0xffff;
    return byte_rom(rom, rom_tam, dir);
}

static void voz_mezclar(K260Voz *v, const uint8_t *rom, uint32_t rom_tam, int32_t *salida)
{
    static const int8_t tabla_kadpcm[16] = { 0, 1, 2, 4, 8, 16, 32, 64, -128, -64, -32, -16, -8, -4, -2, -1 };

    v->contador = (uint16_t)(v->contador + RELOJES_POR_MUESTRA);
    while (v->contador >= 0x1000) {
        v->contador = (uint16_t)(v->contador - 0x1000 + v->tono);

        uint32_t bytepos = ++v->posicion >> (v->kadpcm ? 1 : 0);
        /* el preincremento es intencionado: la reproducción empieza un byte después del inicio escrito */
        if (bytepos > v->largo) {
            if (v->bucle) {
                v->posicion = 0;
                v->salida = 0;
                bytepos = 0;
            } else {
                v->sonando = 0;
                return;
            }
        }

        uint32_t dir = v->inicio + (v->inverso ? (uint32_t)(0u - bytepos) : bytepos);
        uint8_t dato = byte_rom(rom, rom_tam, dir);

        if (v->kadpcm) {
            if (v->posicion & 1) dato >>= 4;
            v->salida = (int8_t)(v->salida + tabla_kadpcm[dato & 0xf]);
        } else {
            v->salida = (int8_t)dato;
        }
    }
    salida[0] += (v->salida * v->vol_pan[0]) >> 15;
    salida[1] += (v->salida * v->vol_pan[1]) >> 15;
}

void k260_muestra(K260 *k, const uint8_t *rom, uint32_t rom_tam, int32_t salida[2])
{
    int32_t b[2] = { 0, 0 };
    if (k->modo & 2) {
        for (int i = 0; i < 4; i++)
            if (k->voz[i].sonando) voz_mezclar(&k->voz[i], rom, rom_tam, b);
    }
    for (int i = 0; i < 2; i++) salida[i] = b[i] < -32768 ? -32768 : b[i] > 32767 ? 32767 : b[i];
}
