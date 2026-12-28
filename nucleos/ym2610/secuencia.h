/*
 * La secuencia de escrituras al azar (siempre la misma para una semilla) de las pruebas del YM2610: la usan test_ym2610.c, que fija lo que
 * sale del núcleo, y cmp_ym2610.cpp, que lo compara con ymfm. Toca todos los registros y carga la mano en los que hacen sonar algo.
 */
#ifndef YM2610_SECUENCIA_H
#define YM2610_SECUENCIA_H

#include <stdint.h>

#define SEC_ROM_TAM     0x10000u    /* las muestras de cada ADPCM */
#define SEC_MAX_OPS     16          /* las escrituras antes de una muestra */

typedef struct { uint8_t puerto, dato; } SecOp;

/* FNV-1a de lo que sale, de 16 bits en 16 bits: lo mismo en las dos pruebas */
#define SEC_HASH0       2166136261u

static uint32_t sec_hash(uint32_t h, uint32_t v)
{
    h = (h ^ (v & 0xFFu)) * 16777619u;
    return (h ^ (v >> 8 & 0xFFu)) * 16777619u;
}

static uint32_t sec_azar(uint32_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 17;
    *x ^= *x << 5;
    return *x;
}

static void sec_rom(uint8_t *rom, uint32_t semilla)
{
    uint32_t x = semilla * 2654435761u + 1u;
    for (uint32_t i = 0; i < SEC_ROM_TAM; i++) rom[i] = (uint8_t)(sec_azar(&x) >> 11);
}

/* La dirección por el puerto de su mitad y el dato por el suyo */
static int sec_registro(SecOp *ops, int n, unsigned reg, unsigned dato)
{
    const uint8_t mitad = (uint8_t)(reg >> 8 & 1u);
    ops[n].puerto = (uint8_t)(2u * mitad);
    ops[n].dato = (uint8_t)reg;
    ops[n + 1].puerto = (uint8_t)(2u * mitad + 1u);
    ops[n + 1].dato = (uint8_t)dato;
    return n + 2;
}

/* Las escrituras antes de la muestra siguiente. `*reiniciar`: antes de ellas va un reset del chip */
static int sec_paso(uint32_t *x, SecOp *ops, int *reiniciar)
{
    static const uint8_t canales[6] = { 0, 1, 2, 4, 5, 6 };
    int n = 0;
    *reiniciar = sec_azar(x) % 60000u == 0;
    if (sec_azar(x) % 6u) return 0;
    const int cuantas = 1 + (int)(sec_azar(x) % 4u);
    for (int i = 0; i < cuantas; i++) {
        const uint32_t que = sec_azar(x) % 100u, v = sec_azar(x), mitad = (v >> 8 & 1u) << 8;
        unsigned dato = v >> 16 & 0xFF;
        if (que < 30) {                                             /* operadores */
            const unsigned reg = 0x30 + (v & 0xFF) % 0x70u;
            if ((reg & 0xF0) == 0x50 && (v & 0x600)) dato |= 0x1C;  /* ataques rápidos */
            if ((reg & 0xF0) == 0x40 && (v & 0x600)) dato &= 0x1F;  /* y que se oiga */
            n = sec_registro(ops, n, mitad | reg, dato);
        } else if (que < 38) {                                      /* frecuencias */
            n = sec_registro(ops, n, mitad | (0xA0 + (v & 15u)), dato);
        } else if (que < 44) {                                      /* algoritmo, lados y vibrato */
            n = sec_registro(ops, n, mitad | (0xB0 + (v & 7u)), (v & 0x200) ? dato | 0xC0 : dato);
        } else if (que < 56) {                                      /* teclas */
            n = sec_registro(ops, n, 0x28, ((v & 0x600) ? 0xF0 : dato & 0xF0) | canales[(v >> 24) % 6u]);
        } else if (que < 58) {
            n = sec_registro(ops, n, 0x22, dato & 0x0F);
        } else if (que < 62) {                                      /* temporizadores y modo */
            n = sec_registro(ops, n, 0x24 + (v & 3u), (v & 3u) == 2 ? dato | 0xF0 : dato);
        } else if (que < 74) {                                      /* SSG */
            const unsigned reg = v % 14u;
            if (reg == 1 || reg == 3 || reg == 5 || reg == 0x0C) dato &= (v & 0x200) ? 0 : 3;
            n = sec_registro(ops, n, reg, dato);
        } else if (que < 80) {                                      /* ADPCM-A: direcciones cortas, para que terminen */
            const unsigned canal = v % 6u, inicio = v >> 20 & 0x7F;
            n = sec_registro(ops, n, 0x110 + canal, inicio);
            n = sec_registro(ops, n, 0x118 + canal, 0);
            n = sec_registro(ops, n, 0x120 + canal, inicio + (v >> 28 & 3u));
            n = sec_registro(ops, n, 0x128 + canal, 0);
        } else if (que < 85) {
            n = sec_registro(ops, n, 0x100, (v & 0x200) ? dato & 0x3F : dato);
        } else if (que < 87) {
            n = sec_registro(ops, n, (v & 1u) ? 0x101 : 0x108 + (v >> 1) % 6u, (v & 0x200) ? dato | 0x1F : dato);
        } else if (que < 93) {                                      /* ADPCM-B */
            const unsigned reg = 0x10 + v % 12u;
            if (reg == 0x13 || reg == 0x15) dato = 0;
            if (reg == 0x12 || reg == 0x14) dato &= 0x3F;
            if (reg == 0x10 && (v & 0x200)) dato |= 0x80;
            if (reg == 0x10 && (v & 0xC00)) dato &= (unsigned)~1u;
            n = sec_registro(ops, n, reg, dato);
        } else if (que < 95) {
            n = sec_registro(ops, n, 0x1C, (v & 0x600) ? 0 : dato);
        } else if (que < 99) {                                      /* cualquiera */
            n = sec_registro(ops, n, mitad | (v & 0xFF), dato);
        } else {                                                    /* el dato por el puerto de la otra mitad: se ignora */
            ops[n].puerto = (uint8_t)(mitad ? 2 : 0);
            ops[n].dato = (uint8_t)v;
            ops[n + 1].puerto = (uint8_t)(mitad ? 1 : 3);
            ops[n + 1].dato = (uint8_t)dato;
            n += 2;
        }
        if (n > SEC_MAX_OPS - 8) break;
    }
    return n;
}

#endif
