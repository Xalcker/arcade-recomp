/*
 * PNG sin compresión (ver png.h). Sale del escritor de capturas de tmnt2run (mismo titular, MIT).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crc32.h"
#include "png.h"

static void poner32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

/* Un trozo: longitud, tipo, datos y el CRC-32 de tipo y datos. `t` es el trozo ya armado desde el tipo (4 + n bytes) */
static int trozo(FILE *f, const uint8_t *t, size_t n)
{
    uint8_t b[4];
    poner32(b, (uint32_t)n);
    if (fwrite(b, 1, 4, f) != 4 || fwrite(t, 1, n + 4, f) != n + 4) return 1;
    poner32(b, crc32_calcular(t, n + 4));
    return fwrite(b, 1, 4, f) != 4;
}

int png_escribir_rgb(const char *ruta, const uint8_t *rgb, int ancho, int alto)
{
    if (ancho <= 0 || alto <= 0) return 1;
    size_t fila = (size_t)ancho * 3 + 1;            /* cada fila lleva delante su filtro (0: ninguno) */
    size_t crudo = fila * (size_t)alto;
    size_t bloques = (crudo + 65534) / 65535;
    size_t zn = 2 + crudo + 5 * bloques + 4;
    uint8_t *m = malloc(crudo), *z = malloc(4 + zn);
    if (!m || !z) { free(m); free(z); return 1; }
    for (int y = 0; y < alto; y++) {
        m[(size_t)y * fila] = 0;
        memcpy(m + (size_t)y * fila + 1, rgb + (size_t)y * (fila - 1), fila - 1);
    }

    uint8_t *p = z;
    memcpy(p, "IDAT", 4);
    p += 4;
    *p++ = 0x78;
    *p++ = 0x01;
    uint32_t a = 1, b = 0;                          /* Adler-32 */
    for (size_t i = 0; i < crudo; i += 65535) {
        size_t n = crudo - i < 65535 ? crudo - i : 65535;
        *p++ = i + n == crudo;                      /* último bloque */
        *p++ = (uint8_t)n;
        *p++ = (uint8_t)(n >> 8);
        *p++ = (uint8_t)~n;
        *p++ = (uint8_t)(~n >> 8);
        memcpy(p, m + i, n);
        p += n;
        for (size_t k = 0; k < n; k++) {
            a = (a + m[i + k]) % 65521u;
            b = (b + a) % 65521u;
        }
    }
    poner32(p, b << 16 | a);

    uint8_t cab[17];
    memcpy(cab, "IHDR", 4);
    poner32(cab + 4, (uint32_t)ancho);
    poner32(cab + 8, (uint32_t)alto);
    cab[12] = 8;                                    /* bits por canal */
    cab[13] = 2;                                    /* RGB */
    cab[14] = cab[15] = cab[16] = 0;

    FILE *f = fopen(ruta, "wb");
    int mal = !f;
    if (f) {
        mal = fwrite("\x89PNG\r\n\x1a\n", 1, 8, f) != 8 || trozo(f, cab, 13) || trozo(f, z, zn) ||
              trozo(f, (const uint8_t *)"IEND", 0);
        mal |= fclose(f) != 0;
    }
    free(m);
    free(z);
    return mal;
}
