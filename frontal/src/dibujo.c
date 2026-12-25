/*
 * Texto y rectángulos (dibujo.h). Parte del menú de simpsons-arcade-recomp (`src/app/menu.c`, del mismo titular).
 */
#include <string.h>

#include "dibujo.h"
#include "fuente8x8.h"

static int utf8(const char *s, uint32_t *salida, int max)
{
    const unsigned char *p = (const unsigned char *)s;
    int n = 0;
    while (*p && n < max) {
        uint32_t c = *p++;
        if (c >= 0xC0 && c < 0xE0 && (*p & 0xC0) == 0x80) c = (c & 0x1Fu) << 6 | (*p++ & 0x3Fu);
        else if (c >= 0x80) c = '?';
        salida[n++] = c;
    }
    return n;
}

/* Las diez filas de un carácter: las dos primeras son para el acento */
static void glifo(uint32_t c, uint8_t filas[10])
{
    static const uint8_t lo0[4] = { 0, 0x18, 0x26, 0x12 }, lo1[4] = { 0, 0x0C, 0x18, 0x00 };   /* agudo, tilde, diéresis */
    static const uint8_t alto[4] = { 0, 0x0C, 0x2E, 0x12 };
    uint32_t base = c;
    int acento = 0, mayuscula = 0;
    memset(filas, 0, 10);
    switch (c) {
    case 0xE1: base = 'a'; acento = 1; break;
    case 0xE9: base = 'e'; acento = 1; break;
    case 0xED: base = 'i'; acento = 1; break;
    case 0xF3: base = 'o'; acento = 1; break;
    case 0xFA: base = 'u'; acento = 1; break;
    case 0xF1: base = 'n'; acento = 2; break;
    case 0xFC: base = 'u'; acento = 3; break;
    case 0xC1: base = 'A'; acento = 1; mayuscula = 1; break;
    case 0xC9: base = 'E'; acento = 1; mayuscula = 1; break;
    case 0xCD: base = 'I'; acento = 1; mayuscula = 1; break;
    case 0xD3: base = 'O'; acento = 1; mayuscula = 1; break;
    case 0xDA: base = 'U'; acento = 1; mayuscula = 1; break;
    case 0xD1: base = 'N'; acento = 2; mayuscula = 1; break;
    case 0xBF: memcpy(filas + 2, font8x8_inv_question, 8); return;
    case 0xA1: memcpy(filas + 2, font8x8_inv_exclaim, 8); return;
    default: break;
    }
    if (base < FONT_FIRST || base > FONT_LAST) base = '?';
    memcpy(filas + 2, font8x8_basic[base - FONT_FIRST], 8);
    if (!acento) return;
    uint8_t *g = filas + 2;
    if (mayuscula) {
        for (int r = 7; r > 0; r--) g[r] = g[r - 1];
        g[0] = alto[acento];
    } else {
        if (base == 'i') g[0] = 0;                    /* el acento reemplaza al punto */
        g[0] |= lo0[acento];
        g[1] |= lo1[acento];
    }
}

static void punto(const Lienzo *l, int x, int y, uint32_t color)
{
    if (x >= 0 && y >= 0 && x < l->ancho && y < l->alto) l->pixel[y * l->ancho + x] = color;
}

void dibujo_rectangulo(const Lienzo *l, int x, int y, int w, int h, uint32_t color)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) punto(l, x + i, y + j, color);
}

void dibujo_marco(const Lienzo *l, int x, int y, int w, int h, uint32_t color)
{
    dibujo_rectangulo(l, x, y, w, 1, color);
    dibujo_rectangulo(l, x, y + h - 1, w, 1, color);
    dibujo_rectangulo(l, x, y, 1, h, color);
    dibujo_rectangulo(l, x + w - 1, y, 1, h, color);
}

int dibujo_largo(const char *s)
{
    uint32_t c[96];
    return utf8(s, c, 96) * 8;
}

void dibujo_texto(const Lienzo *l, int x, int y, const char *s, uint32_t color)
{
    uint32_t c[96];
    int n = utf8(s, c, 96);
    for (int k = 0; k < n; k++, x += 8) {
        uint8_t filas[10];
        glifo(c[k], filas);
        for (int sombra = 1; sombra >= 0; sombra--)
            for (int r = 0; r < 10; r++)
                for (int b = 0; b < 8; b++)
                    if ((filas[r] >> b) & 1) punto(l, x + b + sombra, y + r - 2 + sombra, sombra ? 0xFF000000u : color);
    }
}

void dibujo_centrado(const Lienzo *l, int y, const char *s, uint32_t color)
{
    dibujo_texto(l, (l->ancho - dibujo_largo(s)) / 2, y, s, color);
}
