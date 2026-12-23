#include <stdio.h>
#include <string.h>

#include "crc32.h"
#include "estado.h"

#define CABECERA 24u
#define RACHA    16u            /* solo se comprimen rachas de al menos estos ceros */

static void p32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

static uint32_t l32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

/* Cada tanda que se comprime quita al menos RACHA ceros y añade dos palabras, así que solo puede crecer en la primera */
size_t estado_cota(size_t n) { return CABECERA + n + 16u; }

/* Dónde acaba el tramo que empieza en i y va tal cual: en la primera racha de RACHA ceros, o al final */
static size_t fin_del_tramo(const uint8_t *s, size_t i, size_t n)
{
    size_t ceros = 0;
    for (size_t j = i; j < n; j++) {
        ceros = s[j] ? 0 : ceros + 1;
        if (ceros == RACHA) return j + 1 - RACHA;
    }
    return n;
}

size_t estado_empaquetar(uint8_t *dst, size_t cabe, uint32_t magia, uint32_t version, uint32_t crc_programa,
                         const void *datos, size_t n)
{
    if (cabe < estado_cota(n)) return 0;
    const uint8_t *src = datos;
    size_t i = 0, o = CABECERA;
    while (i < n) {
        size_t j = fin_del_tramo(src, i, n);
        p32(dst + o, (uint32_t)(j - i)); o += 4;
        memcpy(dst + o, src + i, j - i); o += j - i;
        i = j;
        if (i >= n) break;
        while (j < n && src[j] == 0) j++;
        p32(dst + o, (uint32_t)(j - i)); o += 4;
        i = j;
    }
    p32(dst, magia);
    p32(dst + 4, version);
    p32(dst + 8, (uint32_t)n);
    p32(dst + 12, crc_programa);
    p32(dst + 16, crc32_calcular(dst + CABECERA, o - CABECERA));
    p32(dst + 20, (uint32_t)(o - CABECERA));
    return o;
}

/* 0 si las tandas cubren justo los n bytes y usan justo los `tam` del contenido */
static int descomprimir(uint8_t *dst, size_t n, const uint8_t *c, size_t tam)
{
    size_t i = 0, o = 0;
    while (i < n) {
        if (tam - o < 4) return 1;
        uint32_t a = l32(c + o); o += 4;
        if (a > n - i || a > tam - o) return 1;
        memcpy(dst + i, c + o, a); o += a; i += a;
        if (i >= n) break;
        if (tam - o < 4) return 1;
        uint32_t z = l32(c + o); o += 4;
        if (z > n - i) return 1;
        memset(dst + i, 0, z); i += z;
    }
    return o != tam;
}

int estado_desempaquetar(void *datos, size_t n, const uint8_t *src, size_t tam, uint32_t magia, uint32_t version,
                         uint32_t crc_programa, char *err, size_t errn)
{
    const char *mal = NULL;
    if (tam < CABECERA || tam > estado_cota(n) || l32(src) != magia) mal = "el archivo no es un estado guardado de este juego";
    else if (l32(src + 4) != version || l32(src + 8) != (uint32_t)n) mal = "el estado es de otra versión del programa";
    else if (l32(src + 12) != crc_programa) mal = "el estado es de otro set";
    else if (l32(src + 20) != tam - CABECERA) mal = "el estado está truncado";
    else if (l32(src + 16) != crc32_calcular(src + CABECERA, tam - CABECERA)) mal = "el estado está dañado";
    else if (descomprimir(datos, n, src + CABECERA, tam - CABECERA)) mal = "el estado está dañado";
    if (mal) { snprintf(err, errn, "%s", mal); return 1; }
    return 0;
}
