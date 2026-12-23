/*
 * Los formatos de archivo de Sunset Riders: el estado guardado (kt2_estado.h) y la cabecera del volcado del oráculo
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

#define MAGIA 0x53525353u   /* «SSRS» */
#define VERSION 1u

void kt2_oraculo_cabecera(FILE *f, const Kt2 *g, const char *set)
{
    (void)g;
    fprintf(f,
            "# oraculo 1\n# juego ssriders\n# set %s\n# emisor recomp ssrun\n# hash adler32\n"
            "# region ram main 104000 4000\n# region spr main 180000 4000\n# region pal main 140000 1000\n"
            "# region zram audio f000 800\n"
            "# region ram_baja_sin_pila main 104000 a00\n# region ram_alta_sin_pila main 104e00 3200\n"
            "# nota las pilas (USP 104c00 y SSP 104e00, 200 bytes cada una) quedan fuera de las dos regiones *_sin_pila: "
            "dependen del punto exacto donde llega la IRQ\n"
            "# observa W main 5c0600 5c0605\n# observa W audio f800 f801\n# observa W audio fa00 fa2f\n"
            "# observa W audio fc00 fc00\n",
            set);
}

static void p32(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }
static u32 l32(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; }

/* Las ROM van a cero en `datos` y dejan sitio de sobra para lo que añaden las tandas (KT2_ESTADO_TAM) */
size_t kt2_formato_escribir(u8 *dst, size_t cabe, u32 crc_programa, const u8 *datos, size_t n)
{
    if (cabe < n + 4096u) return 0;
    size_t i = 0, o = 20;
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
    p32(dst + 12, crc_programa); p32(dst + 16, (u32)(o - 20));
    return o;
}

int kt2_formato_leer(u8 *datos, size_t n, const u8 *src, size_t largo, u32 crc_programa, char *err, size_t errn)
{
    if (largo < KT2_ESTADO_MINIMO || largo > n + 8192u || l32(src) != MAGIA) {
        snprintf(err, errn, "el archivo no es un estado guardado"); return 1;
    }
    if (l32(src + 4) != VERSION || l32(src + 8) != (u32)n) {
        snprintf(err, errn, "el estado es de otra versión del emulador"); return 1;
    }
    if (l32(src + 12) != crc_programa) { snprintf(err, errn, "el estado es de otro set"); return 1; }
    if ((size_t)l32(src + 16) != largo - 20) { snprintf(err, errn, "el estado está truncado"); return 1; }

    size_t i = 0, o = 20, fin = largo;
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
