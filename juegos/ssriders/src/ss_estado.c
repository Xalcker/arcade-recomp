/*
 * Formato: cabecera de 5 palabras de 32 bits (magia «SSRS», versión, tamaño de Ss, CRC-32 del programa, tamaño
 * comprimido) y el contenido de Ss sin las ROMs ni los punteros, comprimido por tandas: [bytes distintos de cero:
 * u32 n + datos] [ceros: u32 n], alternando, hasta cubrir sizeof(Ss).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ss_estado.h"
#include "ss_load.h"

#define MAGIA 0x53525353u   /* «SSRS» */
#define VERSION 1u

static void p32(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }
static u32 l32(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; }

/* Lo que el estado no lleva: las ROMs (del set) y los punteros (de quien usa la placa) */
static void sin_roms_ni_punteros(Ss *copia)
{
    memset(copia->rom, 0, sizeof copia->rom);
    memset(copia->zrom, 0, sizeof copia->zrom);
    memset(copia->kmuestras, 0, sizeof copia->kmuestras);
    copia->jb = NULL;
    copia->trace = NULL;
    copia->video = NULL;
}

/* Lo más que puede ocupar: las ROMs van a cero y dejan sitio de sobra para lo que añaden las tandas */
size_t ss_estado_tam(void) { return sizeof(Ss) + 4096; }

size_t ss_estado_escribir(const Ss *g, u8 *buf, size_t cabe)
{
    if (cabe < ss_estado_tam()) return 0;
    Ss *copia = malloc(sizeof *copia);
    if (!copia) return 0;
    memcpy(copia, g, sizeof *copia);
    sin_roms_ni_punteros(copia);

    const u8 *src = (const u8 *)copia;
    size_t n = sizeof *copia, i = 0, o = 20;
    for (;;) {
        size_t j = i;
        while (j < n && src[j] != 0) j++;
        p32(buf + o, (u32)(j - i)); o += 4;
        memcpy(buf + o, src + i, j - i); o += j - i;
        i = j;
        if (i >= n) break;
        while (j < n && src[j] == 0) j++;
        p32(buf + o, (u32)(j - i)); o += 4;
        i = j;
        if (i >= n) break;
    }
    p32(buf, MAGIA); p32(buf + 4, VERSION); p32(buf + 8, (u32)sizeof *copia);
    p32(buf + 12, ss_crc32(g->rom, sizeof g->rom)); p32(buf + 16, (u32)(o - 20));
    free(copia);
    return o;
}

int ss_estado_guardar(const Ss *g, const char *ruta, char *err, size_t errn)
{
    size_t cabe = ss_estado_tam();
    u8 *buf = malloc(cabe);
    size_t o = buf ? ss_estado_escribir(g, buf, cabe) : 0;
    if (!o) { free(buf); snprintf(err, errn, "sin memoria"); return 1; }

    FILE *f = fopen(ruta, "wb");
    int malo = 0;
    if (!f) { snprintf(err, errn, "no se pudo crear %s", ruta); malo = 1; }
    else {
        if (fwrite(buf, 1, o, f) != o) { snprintf(err, errn, "error al escribir %s", ruta); malo = 1; }
        if (fclose(f) != 0 && !malo) { snprintf(err, errn, "error al cerrar %s", ruta); malo = 1; }
    }
    free(buf);
    return malo;
}

int ss_estado_leer(Ss *g, const u8 *buf, size_t largo, char *err, size_t errn)
{
    if (largo < 20 || largo > sizeof(Ss) + 8192 || l32(buf) != MAGIA) {
        snprintf(err, errn, "el archivo no es un estado guardado"); return 1;
    }
    if (l32(buf + 4) != VERSION || l32(buf + 8) != (u32)sizeof(Ss)) {
        snprintf(err, errn, "el estado es de otra versión del emulador"); return 1;
    }
    if (l32(buf + 12) != ss_crc32(g->rom, sizeof g->rom)) { snprintf(err, errn, "el estado es de otro set"); return 1; }
    if ((size_t)l32(buf + 16) != largo - 20) { snprintf(err, errn, "el estado está truncado"); return 1; }

    Ss *nuevo = malloc(sizeof *nuevo);
    if (!nuevo) { snprintf(err, errn, "sin memoria"); return 1; }
    u8 *dst = (u8 *)nuevo;
    size_t n = sizeof *nuevo, i = 0, o = 20, fin = largo;
    int malo = 0;
    while (i < n && !malo) {
        if (o + 4 > fin) { malo = 1; break; }
        u32 a = l32(buf + o); o += 4;
        if (a > n - i || o + a > fin) { malo = 1; break; }
        memcpy(dst + i, buf + o, a); o += a; i += a;
        if (i >= n) break;
        if (o + 4 > fin) { malo = 1; break; }
        u32 z = l32(buf + o); o += 4;
        if (z > n - i) { malo = 1; break; }
        memset(dst + i, 0, z); i += z;
    }
    if (malo || i != n || o != fin) {
        free(nuevo); snprintf(err, errn, "el estado está dañado"); return 1;
    }

    /* Lo que no se carga: se conserva el de g */
    memcpy(nuevo->rom, g->rom, sizeof g->rom);
    memcpy(nuevo->zrom, g->zrom, sizeof g->zrom);
    memcpy(nuevo->kmuestras, g->kmuestras, sizeof g->kmuestras);
    nuevo->jb = g->jb;
    nuevo->trace = g->trace;
    nuevo->video = g->video;
    memcpy(g, nuevo, sizeof *g);
    free(nuevo);
    return 0;
}

int ss_estado_cargar(Ss *g, const char *ruta, char *err, size_t errn)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) { snprintf(err, errn, "no se pudo abrir %s", ruta); return 1; }
    fseek(f, 0, SEEK_END);
    long tam = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (tam < 20 || tam > (long)sizeof(Ss) + 8192) { fclose(f); snprintf(err, errn, "%s no es un estado guardado", ruta); return 1; }
    u8 *buf = malloc((size_t)tam);
    if (!buf || fread(buf, 1, (size_t)tam, f) != (size_t)tam) { free(buf); fclose(f); snprintf(err, errn, "no se pudo leer %s", ruta); return 1; }
    fclose(f);

    char mal[200];
    int resultado = ss_estado_leer(g, buf, (size_t)tam, mal, sizeof mal);
    if (resultado) snprintf(err, errn, "%s: %s", ruta, mal);
    free(buf);
    return resultado;
}
