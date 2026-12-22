/*
 * Formato: cabecera de 6 palabras de 32 bits, little-endian (magia «TM2S», versión, tamaño de Tmnt2, CRC-32 del programa, CRC-32
 * del contenido y su tamaño) y el contenido: Tmnt2 sin las ROM ni los punteros, comprimido por tandas [u32 n + n bytes tal cual]
 * [u32 ceros], alternando, hasta cubrir sizeof(Tmnt2). Solo se comprimen rachas de al menos RACHA ceros, así que el archivo nunca
 * pasa del tamaño de la estructura más unos bytes.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tmnt2_estado.h"
#include "tmnt2_load.h"

#define MAGIA    0x53324D54u    /* «TM2S» */
#define VERSION  1u
#define CABECERA 24u
#define RACHA    16u

static void p32(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }
static u32 l32(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; }

/* Dónde acaba el tramo que empieza en i y va tal cual: en la primera racha de RACHA ceros, o al final */
static size_t fin_del_tramo(const u8 *s, size_t i, size_t n)
{
    size_t ceros = 0;
    for (size_t j = i; j < n; j++) {
        ceros = s[j] ? 0 : ceros + 1;
        if (ceros == RACHA) return j + 1 - RACHA;
    }
    return n;
}

size_t tmnt2_estado_tam(void)
{
    return CABECERA + sizeof(Tmnt2) + 64;
}

size_t tmnt2_estado_escribir(const Tmnt2 *g, u8 *buf, size_t cabe)
{
    if (cabe < tmnt2_estado_tam()) return 0;
    Tmnt2 *copia = malloc(sizeof *copia);
    if (!copia) return 0;
    memcpy(copia, g, sizeof *copia);
    /* Lo que el estado no lleva: las ROM (del set) y los punteros (de quien usa la placa) */
    memset(copia->rom, 0, sizeof copia->rom);
    memset(copia->zrom, 0, sizeof copia->zrom);
    memset(copia->kmuestras, 0, sizeof copia->kmuestras);
    copia->jb = NULL;
    copia->trace = NULL;
    copia->video = NULL;

    const u8 *src = (const u8 *)copia;
    size_t n = sizeof *copia, i = 0, o = CABECERA;
    while (i < n) {
        size_t j = fin_del_tramo(src, i, n);
        p32(buf + o, (u32)(j - i)); o += 4;
        memcpy(buf + o, src + i, j - i); o += j - i;
        i = j;
        if (i >= n) break;
        while (j < n && src[j] == 0) j++;
        p32(buf + o, (u32)(j - i)); o += 4;
        i = j;
    }
    p32(buf, MAGIA);
    p32(buf + 4, VERSION);
    p32(buf + 8, (u32)sizeof *copia);
    p32(buf + 12, tmnt2_crc32(g->rom, sizeof g->rom));
    p32(buf + 16, tmnt2_crc32(buf + CABECERA, o - CABECERA));
    p32(buf + 20, (u32)(o - CABECERA));
    free(copia);
    return o;
}

int tmnt2_estado_guardar(const Tmnt2 *g, const char *ruta, char *err, size_t errn)
{
    size_t cabe = tmnt2_estado_tam();
    u8 *buf = malloc(cabe);
    size_t o = buf ? tmnt2_estado_escribir(g, buf, cabe) : 0;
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

/* Descomprime el contenido en `dst` (n bytes). 0 si las tandas cubren justo los n bytes y usan justo los `tam` del contenido */
static int descomprimir(u8 *dst, size_t n, const u8 *c, size_t tam)
{
    size_t i = 0, o = 0;
    while (i < n) {
        if (tam - o < 4) return 1;
        u32 a = l32(c + o); o += 4;
        if (a > n - i || a > tam - o) return 1;
        memcpy(dst + i, c + o, a); o += a; i += a;
        if (i >= n) break;
        if (tam - o < 4) return 1;
        u32 z = l32(c + o); o += 4;
        if (z > n - i) return 1;
        memset(dst + i, 0, z); i += z;
    }
    return o != tam;
}

int tmnt2_estado_leer(Tmnt2 *g, const u8 *buf, size_t tam, char *err, size_t errn)
{
    const char *mal = NULL;
    if (tam < CABECERA || tam > tmnt2_estado_tam() || l32(buf) != MAGIA) mal = "el archivo no es un estado guardado";
    else if (l32(buf + 4) != VERSION || l32(buf + 8) != (u32)sizeof(Tmnt2)) mal = "el estado es de otra versión del emulador";
    else if (l32(buf + 12) != tmnt2_crc32(g->rom, sizeof g->rom)) mal = "el estado es de otro set";
    else if (l32(buf + 20) != tam - CABECERA) mal = "el estado está truncado";
    else if (l32(buf + 16) != tmnt2_crc32(buf + CABECERA, tam - CABECERA)) mal = "el estado está dañado";
    if (mal) { snprintf(err, errn, "%s", mal); return 1; }

    Tmnt2 *nuevo = malloc(sizeof *nuevo);
    if (!nuevo) { snprintf(err, errn, "sin memoria"); return 1; }
    if (descomprimir((u8 *)nuevo, sizeof *nuevo, buf + CABECERA, tam - CABECERA)) {
        snprintf(err, errn, "el estado está dañado");
        free(nuevo);
        return 1;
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

int tmnt2_estado_cargar(Tmnt2 *g, const char *ruta, char *err, size_t errn)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) { snprintf(err, errn, "no se pudo abrir %s", ruta); return 1; }
    fseek(f, 0, SEEK_END);
    long tam = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (tam < (long)CABECERA || tam > (long)tmnt2_estado_tam()) {
        fclose(f);
        snprintf(err, errn, "%s no es un estado guardado", ruta);
        return 1;
    }
    u8 *buf = malloc((size_t)tam);
    if (!buf || fread(buf, 1, (size_t)tam, f) != (size_t)tam) {
        free(buf);
        fclose(f);
        snprintf(err, errn, "no se pudo leer %s", ruta);
        return 1;
    }
    fclose(f);

    char mal[200];
    int resultado = tmnt2_estado_leer(g, buf, (size_t)tam, mal, sizeof mal);
    if (resultado) snprintf(err, errn, "%s: %s", ruta, mal);
    free(buf);
    return resultado;
}
