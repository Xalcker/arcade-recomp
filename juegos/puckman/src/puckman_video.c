/*
 * El vídeo (ver puckman_video.h): un plano de 36x28 losetas y 8 sprites de 16x16. Cada píxel es un número de 2 bits que, con la
 * paleta de su loseta o su sprite, da uno de 16 colores.
 */
#include <string.h>

#include "puckman_video.h"

/* Lo que se ve de la placa, en el instante del corte */
typedef struct {
    const u8 *gfx, *proms;
    u8 mem[PM_VISTA_LATCH + 1u];
} Vista;

void puckman_video_escribir(Puckman *g, unsigned donde, u8 antes, u64 ciclo)
{
    if (ciclo < g->plan.fin || g->tardes == 2) return;
    g->tarde[g->tardes].donde = (u16)donde;
    g->tarde[g->tardes++].antes = antes;
}

static void mirar(const Puckman *g, Vista *v)
{
    v->gfx = g->gfx;
    v->proms = g->proms;
    memcpy(v->mem, g->ram, PM_RAM_TAM);
    memcpy(v->mem + PM_VISTA_XY, g->sprites_xy, sizeof g->sprites_xy);
    v->mem[PM_VISTA_LATCH] = g->latch;
    for (int i = g->tardes - 1; i >= 0; i--) v->mem[g->tarde[i].donde] = g->tarde[i].antes;
}

/* Los píxeles de un gráfico van de cuatro en cuatro en cada byte: el bit alto de los cuatro en la mitad alta y el bajo en la otra */
static unsigned pixel(const u8 *b, int x) { return (unsigned)((*b >> (7 - x) & 1) << 1 | (*b >> (3 - x) & 1)); }

/* La tabla de paletas, tras los 32 bytes de colores: 4 bits por entrada */
static u8 color(const Vista *v, unsigned paleta, unsigned p) { return v->proms[0x20 + paleta * 4 + p] & 0x0F; }

/* Cada color es un byte con 3 bits de rojo, 3 de verde y 2 de azul, y cada bit pesa lo que su resistencia */
static void colores(const Vista *v, u8 rgb[16][3])
{
    static const u8 PESO[3] = { 0x21, 0x47, 0x97 }, AZUL[2] = { 0x51, 0xAE };
    for (int i = 0; i < 16; i++) {
        const u8 c = v->proms[i];
        rgb[i][0] = rgb[i][1] = rgb[i][2] = 0;
        for (int b = 0; b < 3; b++) {
            if (c >> b & 1) rgb[i][0] = (u8)(rgb[i][0] + PESO[b]);
            if (c >> (3 + b) & 1) rgb[i][1] = (u8)(rgb[i][1] + PESO[b]);
            if (b < 2 && c >> (6 + b) & 1) rgb[i][2] = (u8)(rgb[i][2] + AZUL[b]);
        }
    }
}

/* Dónde está en la RAM la loseta de una columna y una fila. Las 32 columnas de en medio son filas seguidas de la memoria; las dos de
 * cada orilla, que en el mueble son los marcadores de arriba y de abajo, van a lo largo de las dos filas que sobran */
static unsigned donde(int col, int fila)
{
    const unsigned c = (unsigned)(col - 2) & 0x3Fu, f = (unsigned)fila + 2u;
    return c & 0x20u ? (c & 0x1Fu) << 5 | f : f << 5 | c;
}

static void losetas(const Vista *v, u8 img[PM_ALTO][PM_ANCHO])
{
    const int volteo = v->mem[PM_VISTA_LATCH] >> PM_L_VOLTEO & 1;
    for (int fila = 0; fila < PM_ALTO / 8; fila++)
        for (int col = 0; col < PM_ANCHO / 8; col++) {
            const unsigned d = donde(col, fila), paleta = v->mem[PM_COLOR + d] & 0x1Fu;
            const u8 *b = v->gfx + 16 * v->mem[PM_VIDEO + d];
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    const int px = col * 8 + x, py = fila * 8 + y;
                    const u8 c = color(v, paleta, pixel(b + y + (x < 4 ? 8 : 0), x & 3));
                    if (volteo) img[PM_ALTO - 1 - py][PM_ANCHO - 1 - px] = c;
                    else img[py][px] = c;
                }
        }
}

/* Un sprite con su esquina en (sx, sy). El color 0 es transparente, y en las dos columnas de losetas de cada orilla no se ven */
static void sprite(const Vista *v, u8 img[PM_ALTO][PM_ANCHO], const u8 *forma, int sx, int sy)
{
    static const u8 CUARTO[4] = { 8, 16, 24, 0 };       /* dónde está cada grupo de cuatro píxeles de una fila */
    const u8 *b = v->gfx + 0x1000 + 64 * (forma[0] >> 2);
    const unsigned paleta = forma[1] & 0x1Fu;
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            const int px = sx + x, py = sy + y;
            if (px < 16 || px >= PM_ANCHO - 16 || py < 0 || py >= PM_ALTO) continue;
            const int gx = forma[0] & 1 ? 15 - x : x, gy = forma[0] & 2 ? 15 - y : y;
            const u8 c = color(v, paleta, pixel(b + (gy & 7) + (gy & 8 ? 32 : 0) + CUARTO[gx >> 2], gx & 3));
            if (c) img[py][px] = c;
        }
}

/* El 0 va encima de todos. Los tres primeros salen un píxel más allá que los demás */
static void sprites(const Vista *v, u8 img[PM_ALTO][PM_ANCHO])
{
    for (int i = 7; i >= 0; i--) {
        const u8 *forma = v->mem + PM_SPRITES + 2 * i, *xy = v->mem + PM_VISTA_XY + 2 * i;
        const int sx = 272 - xy[1], sy = xy[0] - 31 + (i < 3);
        sprite(v, img, forma, sx, sy);
        sprite(v, img, forma, sx - 256, sy);            /* el que sale por una orilla entra por la otra */
    }
}

void puckman_video_dibujar(const Puckman *g, u8 *rgb)
{
    u8 img[PM_ALTO][PM_ANCHO], paleta[16][3];
    Vista v;
    mirar(g, &v);
    colores(&v, paleta);
    losetas(&v, img);
    sprites(&v, img);
    for (int y = 0; y < PM_ALTO; y++)
        for (int x = 0; x < PM_ANCHO; x++)
            for (int c = 0; c < 3; c++) *rgb++ = paleta[img[y][x]][c];
}
