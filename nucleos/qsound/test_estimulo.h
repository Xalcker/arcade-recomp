/*
 * Lo que se le hace al QSound en sus pruebas, igual en test_qsound.c y en cmp_qsound.cpp: unas ROM inventadas y, entre muestra y muestra, escrituras al
 * azar en todos sus registros. Las de las voces llevan casi siempre valores con los que suenan.
 */
#ifndef TEST_ESTIMULO_H
#define TEST_ESTIMULO_H

#include <stdint.h>

#define EST_MUESTRAS 0x40000u

static uint8_t est_rom[EST_MUESTRAS], est_dsp[0x2000];
static uint32_t est_semilla;

static uint32_t est_azar(void)
{
    est_semilla = est_semilla * 1664525u + 1013904223u;
    return est_semilla >> 8;
}

static void est_empezar(uint32_t semilla)
{
    est_semilla = semilla * 2654435761u;
    int v = 0;
    for (uint32_t i = 0; i < EST_MUESTRAS; i++) {
        v += (int)(est_azar() % 33u) - 16;
        if (v > 127 || v < -128) v = 0;
        est_rom[i] = (uint8_t)v;
    }
    for (uint32_t i = 0; i < sizeof est_dsp; i += 2) {
        /* palabras de amplitud variada: las tablas de verdad son más bien pequeñas */
        const int16_t p = (int16_t)((int16_t)(est_azar() & 0xFFFFu) >> (est_azar() % 4u + 1u));
        est_dsp[i] = (uint8_t)(p & 0xFF);
        est_dsp[i + 1] = (uint8_t)((uint16_t)p >> 8);
    }
}

/* Lo que se escribe antes de la muestra n: devuelve 1 y deja el registro y su dato, o 0 si no hay más. `k` cuenta las de esta muestra */
static int est_escritura(long n, int k, uint8_t *registro, uint16_t *dato)
{
    static const uint16_t RUTINAS[] = { 0x288, 0x61A, 0x039, 0x04F, 0x314, 0x6B2 };
    if (n % 40 || k >= 6) return 0;
    const uint32_t que = est_azar() % 64u;
    uint16_t d = (uint16_t)(est_azar() & 0xFFFFu);
    uint8_t r;
    if (que < 36) {                             /* una voz */
        r = (uint8_t)(est_azar() % 0x80u);
        switch (r & 7) {
        case 0: d = (uint16_t)(0x8000u | (d & 3u)); break;
        case 2: d &= 0x3FFFu; break;
        case 4: d &= 0x0FFFu; break;
        case 5: d &= 0x7FFFu; break;
        default: break;
        }
    }
    else if (que < 42) { r = (uint8_t)(0x80u + est_azar() % 0x14u); if (r < 0x93) d = (uint16_t)(0x110u + d % 0x61u); }
    else if (que < 46) r = (uint8_t)(0xBAu + est_azar() % 0x10u);
    else if (que < 56) { r = (uint8_t)(0xCAu + est_azar() % 0x0Fu); if (r < 0xD6 && (r - 0xCA) % 4 == 2) d &= 0x8003u; }
    else if (que < 58) { r = 0xD9; d = (uint16_t)(0x53Cu + d % 0x500u); }
    else if (que < 60) { r = (uint8_t)(0xDAu + est_azar() % 4u); d &= 0x0FFFu; }
    else if (que < 63) { r = (uint8_t)(0xDEu + est_azar() % 10u); if (r == 0xE3) r = 0xE2; }
    else { r = 0xE3; d = RUTINAS[d % 6u]; if (est_azar() % 4u) r = (uint8_t)est_azar(); }
    if (r == 0xE3) d = RUTINAS[d % 6u];         /* con otra cosa se prepara de nuevo y no suena casi nunca */
    *registro = r;
    *dato = d;
    return 1;
}

#endif
