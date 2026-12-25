/*
 * Los formatos de archivo de Sunset Riders: el estado guardado (kt2_estado.h) y lo que declara el volcado del oráculo
 * (kt2_oraculo.h).
 *
 * El estado usa un formato anterior a nucleos/estado, que se conserva para que los estados ya guardados se sigan cargando:
 * cabecera de 5 palabras de 32 bits little-endian (magia «SSRS», versión, tamaño de la estructura, CRC-32 del programa y
 * tamaño comprimido) y el contenido por tandas [bytes distintos de cero: u32 n + datos][ceros: u32 n], alternando, hasta
 * cubrir la estructura.
 */
#include <stdio.h>
#include <string.h>

#include "kt2_estado.h"
#include "kt2_oraculo.h"

#define MAGIA    0x53525353u    /* «SSRS» */
#define VERSION  1u
#define CABECERA 20u

static void p32(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }
static u32 l32(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; }

/* Las ROM van a cero en el bloque y dejan sitio de sobra para lo que añaden las tandas */
static size_t cota(size_t n) { return n + 4096u; }

static size_t escribir(u8 *dst, size_t cabe, u32 programa, const u8 *datos, size_t n)
{
    if (cabe < cota(n)) return 0;
    size_t i = 0, o = CABECERA;
    for (;;) {
        size_t j = i;
        while (j < n && datos[j] != 0) j++;
        p32(dst + o, (u32)(j - i)); o += 4;
        memcpy(dst + o, datos + i, j - i); o += j - i;
        i = j;
        if (i >= n) break;
        while (j < n && datos[j] == 0) j++;
        p32(dst + o, (u32)(j - i)); o += 4;
        i = j;
        if (i >= n) break;
    }
    p32(dst, MAGIA); p32(dst + 4, VERSION); p32(dst + 8, (u32)n);
    p32(dst + 12, programa); p32(dst + 16, (u32)(o - CABECERA));
    return o;
}

static int leer(u8 *datos, size_t n, const u8 *src, size_t largo, u32 programa, char *err, size_t errn)
{
    if (largo < CABECERA || largo > cota(n) || l32(src) != MAGIA) {
        snprintf(err, errn, "el archivo no es un estado guardado"); return 1;
    }
    if (l32(src + 4) != VERSION || l32(src + 8) != (u32)n) {
        snprintf(err, errn, "el estado es de otra versión del emulador"); return 1;
    }
    if (l32(src + 12) != programa) { snprintf(err, errn, "el estado es de otro set"); return 1; }
    if ((size_t)l32(src + 16) != largo - CABECERA) { snprintf(err, errn, "el estado está truncado"); return 1; }

    size_t i = 0, o = CABECERA, fin = largo;
    int malo = 0;
    while (i < n && !malo) {
        if (o + 4 > fin) { malo = 1; break; }
        u32 a = l32(src + o); o += 4;
        if (a > n - i || o + a > fin) { malo = 1; break; }
        memcpy(datos + i, src + o, a); o += a; i += a;
        if (i >= n) break;
        if (o + 4 > fin) { malo = 1; break; }
        u32 z = l32(src + o); o += 4;
        if (z > n - i) { malo = 1; break; }
        memset(datos + i, 0, z); i += z;
    }
    if (malo || i != n || o != fin) { snprintf(err, errn, "el estado está dañado"); return 1; }
    return 0;
}

static const EstadoFormato SSRS = { cota, escribir, leer };
const Kt2Formato kt2_formato = { MAGIA, VERSION, &SSRS };

/* Las dos pilas del 68000 están en medio de la RAM principal (la de usuario acaba en 0x104C00 y la de supervisor en 0x104E00,
 * vector 0, con 0x200 bytes cada una): la RAM sin pilas son dos tramos */
static const Kt2Tramo TRAMOS[] = {
    { "ram_baja_sin_pila", 0x000u, 0xA00u },
    { "ram_alta_sin_pila", 0xE00u, KT2_RAM_TAM - 0xE00u },
};

static const OraculoObserva OBSERVA[] = {
    { 'W', "main",  0x5C0600, 0x5C0605, 0 },    /* el K053260 y el disparo de la IRQ del Z80 */
    { 'W', "audio", 0xF800,   0xF801,   0 },
    { 'W', "audio", 0xFA00,   0xFA2F,   0 },
    { 'W', "audio", 0xFC00,   0xFC00,   0 },
};

const Kt2Volcado kt2_volcado = {
    .programa = "ssrun", .sin_vector = 1,
    .tramos = TRAMOS, .n_tramos = sizeof TRAMOS / sizeof TRAMOS[0],
    .nota = "las pilas (USP 104c00 y SSP 104e00, 200 bytes cada una) quedan fuera de las dos regiones *_sin_pila: dependen del "
            "punto exacto donde llega la IRQ",
    .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
};
