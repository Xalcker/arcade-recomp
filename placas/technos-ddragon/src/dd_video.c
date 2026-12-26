/*
 * Vídeo de la placa technos-ddragon (ver dd_video.h).
 *
 * Los colores: 128 del texto, 128 de los sprites y 128 del fondo, en grupos de 16. En el texto y en los sprites, el primero de cada grupo es
 * transparente.
 */
#include <string.h>

#include "dd_video.h"

enum { DEL_TEXTO = 0, DE_LOS_SPRITES = 128, DEL_FONDO = 256 };

/* La primera línea que se ve es la 8 del circuito */
#define PRIMERA 8

/* Un píxel del texto: 8x8, dos por byte y por columnas, con sus cuatro bits salteados */
static unsigned del_texto(const Dd *g, unsigned codigo, unsigned x, unsigned y)
{
    const unsigned b = g->chars[(codigo * 32u + (x >> 1) * 8u + y) % DD_CHARS_TAM] >> (x & 1);
    return (b >> 3 & 8) | (b >> 2 & 4) | (b >> 1 & 2) | (b & 1);
}

/* Un píxel de 16x16, de los sprites o del fondo: cuatro por byte y por columnas. Cada mitad de la ROM lleva dos de sus cuatro bits, uno en cada
 * mitad del byte */
static unsigned de_16(const u8 *rom, u32 tam, unsigned codigo, unsigned x, unsigned y)
{
    const u32 mitad = tam / 2, donde = (codigo * 64u + (x >> 2) * 16u + y) % mitad;
    const unsigned bajos = rom[donde] >> (x & 3), altos = rom[mitad + donde] >> (x & 3);
    return (altos >> 1 & 8) | (altos << 2 & 4) | (bajos >> 3 & 2) | (bajos & 1);
}

/* Cuatro pantallas de 16x16 tiles, una tras otra */
static void fondo(const Dd *g, u16 *fila, int linea)
{
    const unsigned y = (unsigned)(linea + PRIMERA + (g->scroll_y9 << 8 | g->scroll_y)) & 511u, scroll = (unsigned)g->scroll_x9 << 8 | g->scroll_x;
    for (unsigned i = 0; i < DD_ANCHO; i++) {
        const unsigned x = (i + scroll) & 511u, col = x >> 4, fil = y >> 4;
        const u8 *t = &g->fondo[2u * ((col & 15) | (fil & 15) << 4 | (col & 16) << 4 | (fil & 16) << 5)];
        const unsigned px = t[0] & 0x40 ? ~x & 15 : x & 15, py = t[0] & 0x80 ? ~y & 15 : y & 15;
        fila[i] = (u16)(DEL_FONDO + (t[0] >> 3 & 7) * 16 + de_16(g->tiles, DD_TILES_TAM, (t[0] & 7u) << 8 | t[1], px, py));
    }
}

/* Cinco bytes: y, atributos, color y lo alto del código, código y x. Los atributos: 0x01 y 0x02, el noveno bit de y y de x; 0x04 y 0x08, volteado
 * en vertical y en horizontal; 0x10 y 0x20, el doble de alto y de ancho, hacia arriba y hacia la izquierda, y 0x80, se ve. Cada trozo de uno
 * grande tiene su lugar aunque el sprite esté volteado */
static void sprites(const Dd *g, u16 *fila, int linea)
{
    for (unsigned i = 0; i + 5 <= sizeof g->spr; i += 5) {
        const u8 *s = &g->spr[i];
        const int alto = s[1] >> 4 & 1, ancho = s[1] >> 5 & 1;
        const int arriba = 232 - s[0] + ((s[1] & 1) << 8) - 16 * alto, izquierda = 240 - s[4] + ((s[1] & 2) << 7) - 16 * ancho;
        const int y = linea - arriba;
        if (!(s[1] & 0x80) || y < 0 || y >= 16 * (alto + 1)) continue;
        const unsigned codigo = (((s[2] & ((1u << DD_SPR_BITS) - 1u)) << 8 | s[3]) & ~(unsigned)(alto | ancho << 1)) + (unsigned)(y >> 4);
        const unsigned py = s[1] & 0x04 ? ~(unsigned)y & 15 : (unsigned)y & 15, color = DE_LOS_SPRITES + (s[2] >> DD_SPR_BITS & 7u) * 16u;
        for (int x = 0; x < 16 * (ancho + 1); x++) {
            if ((unsigned)(izquierda + x) >= DD_ANCHO) continue;
            const unsigned px = s[1] & 0x08 ? ~(unsigned)x & 15 : (unsigned)x & 15;
            const unsigned p = de_16(g->sprites, DD_SPRITES_TAM, codigo + 2u * (unsigned)(x >> 4), px, py);
            if (p) fila[izquierda + x] = (u16)(color + p);
        }
    }
}

static void texto(const Dd *g, u16 *fila, int linea)
{
    const unsigned y = (unsigned)(linea + PRIMERA);
    for (unsigned x = 0; x < DD_ANCHO; x++) {
        const u8 *t = &g->texto[2u * ((y >> 3 & 31) * 32u + (x >> 3))];
        const unsigned p = del_texto(g, (t[0] & 7u) << 8 | t[1], x & 7, y & 7);
        if (p) fila[x] = (u16)(DEL_TEXTO + (t[0] >> 5) * 16 + p);
    }
}

void dd_video_linea(const Dd *g, int linea)
{
    u16 *fila = g->fijo.video->color[linea];
    /* La pantalla volteada es la misma, girada media vuelta */
    if (g->volteada) linea = DD_ALTO - 1 - linea;
    fondo(g, fila, linea);
    sprites(g, fila, linea);
    texto(g, fila, linea);
    if (!g->volteada) return;
    for (int i = 0; i < DD_ANCHO / 2; i++) {
        const u16 v = fila[i];
        fila[i] = fila[DD_ANCHO - 1 - i];
        fila[DD_ANCHO - 1 - i] = v;
    }
}

void dd_video_terminar(const Dd *g)
{
    DdVideo *v = g->fijo.video;
    u8 rgb[0x200][3], *p = v->rgb;
    for (unsigned i = 0; i < 0x200; i++) {
        rgb[i][0] = (u8)((g->pal[i] & 15) * 0x11);
        rgb[i][1] = (u8)((g->pal[i] >> 4) * 0x11);
        rgb[i][2] = (u8)((g->pal[0x200 + i] & 15) * 0x11);
    }
    for (int y = 0; y < DD_ALTO; y++)
        for (int x = 0; x < DD_ANCHO; x++, p += 3) memcpy(p, rgb[v->color[y][x]], 3);
}

void dd_video_dibujar(const Dd *g)
{
    for (int y = 0; y < DD_ALTO; y++) dd_video_linea(g, y);
    dd_video_terminar(g);
}
