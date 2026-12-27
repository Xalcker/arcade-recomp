/*
 * El circuito de vídeo de Pac-Man (ver pacman_video.h).
 */
#include <string.h>

#include "pacman_video.h"

typedef uint8_t Imagen[PACV_ALTO][PACV_ANCHO];

/* Lo que se ve de la placa, en el instante del corte */
typedef struct {
    const uint8_t *losetas, *sprites, *tabla;
    unsigned paleta, color;     /* los que suman sus bancos */
    uint8_t mem[PACV_VISTA];
} Vista;

static void mirar(const PacmanVideo *p, const PacmanCorte *corte, Vista *v)
{
    memcpy(v->mem + PACV_LOSETAS, p->losetas, 0x400);
    memcpy(v->mem + PACV_PALETAS, p->paletas, 0x400);
    memcpy(v->mem + PACV_FORMAS, p->formas, 16);
    memcpy(v->mem + PACV_LUGARES, p->lugares, 16);
    v->mem[PACV_CONTROL] = p->control;
    for (int i = corte->tardes - 1; i >= 0; i--) v->mem[corte->tarde[i].donde] = corte->tarde[i].antes;
    const uint8_t control = v->mem[PACV_CONTROL];
    const unsigned banco = control & PACV_GRAFICOS ? PACV_GFX_BANCO : 0;
    v->losetas = p->gfx_losetas + banco;
    v->sprites = p->gfx_sprites + banco;
    v->tabla = p->proms + 0x20;
    v->paleta = control & PACV_TABLA ? 0x20u : 0;
    v->color = control & PACV_COLORES ? 0x10u : 0;
}

/* Los píxeles de un gráfico van de cuatro en cuatro en cada byte: el bit alto de los cuatro en la mitad alta y el bajo en la otra */
static unsigned pixel(const uint8_t *b, int x) { return (unsigned)((*b >> (7 - x) & 1) << 1 | (*b >> (3 - x) & 1)); }

/* La tabla de paletas da 4 bits por entrada */
static uint8_t color(const Vista *v, unsigned paleta, unsigned p) { return v->tabla[(v->paleta | paleta) * 4 + p] & 0x0F; }

/* Cada color es un byte con 3 bits de rojo, 3 de verde y 2 de azul, y cada bit pesa lo que su resistencia */
static void colores(const uint8_t *proms, uint8_t rgb[32][3])
{
    static const uint8_t PESO[3] = { 0x21, 0x47, 0x97 }, AZUL[2] = { 0x51, 0xAE };
    for (int i = 0; i < 32; i++) {
        const uint8_t c = proms[i];
        rgb[i][0] = rgb[i][1] = rgb[i][2] = 0;
        for (int b = 0; b < 3; b++) {
            if (c >> b & 1) rgb[i][0] = (uint8_t)(rgb[i][0] + PESO[b]);
            if (c >> (3 + b) & 1) rgb[i][1] = (uint8_t)(rgb[i][1] + PESO[b]);
            if (b < 2 && c >> (6 + b) & 1) rgb[i][2] = (uint8_t)(rgb[i][2] + AZUL[b]);
        }
    }
}

/* Dónde está en la memoria la loseta de una columna y una fila. Las 32 columnas de en medio son filas seguidas; las dos de cada orilla,
 * que en el mueble son los marcadores de arriba y de abajo, van a lo largo de las dos filas que sobran */
static unsigned sitio(int col, int fila)
{
    const unsigned c = (unsigned)(col - 2) & 0x3Fu, f = (unsigned)fila + 2u;
    return c & 0x20u ? (c & 0x1Fu) << 5 | f : f << 5 | c;
}

static void losetas(const Vista *v, Imagen img)
{
    const int volteo = v->mem[PACV_CONTROL] & PACV_VOLTEO;
    for (int fila = 0; fila < PACV_ALTO / 8; fila++)
        for (int col = 0; col < PACV_ANCHO / 8; col++) {
            const unsigned d = sitio(col, fila), paleta = v->mem[PACV_PALETAS + d] & 0x1Fu;
            const uint8_t *b = v->losetas + 16 * v->mem[PACV_LOSETAS + d];
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++) {
                    const int px = col * 8 + x, py = fila * 8 + y;
                    const uint8_t c = color(v, paleta, pixel(b + y + (x < 4 ? 8 : 0), x & 3));
                    if (volteo) img[PACV_ALTO - 1 - py][PACV_ANCHO - 1 - px] = c;
                    else img[py][px] = c;
                }
        }
}

/* Un sprite con su esquina en (sx, sy). El color 0 es transparente, y en las dos columnas de losetas de cada orilla no se ven */
static void sprite(const Vista *v, Imagen img, const uint8_t *forma, int girados, int sx, int sy)
{
    static const uint8_t CUARTO[4] = { 8, 16, 24, 0 };          /* dónde está cada grupo de cuatro píxeles de una fila */
    const uint8_t *b = v->sprites + 64 * (forma[0] >> 2);
    const unsigned paleta = forma[1] & 0x1Fu, espejos = forma[0] ^ (girados ? 3u : 0);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            const int px = sx + x, py = sy + y;
            if (px < 16 || px >= PACV_ANCHO - 16 || py < 0 || py >= PACV_ALTO) continue;
            const int gx = espejos & 1 ? 15 - x : x, gy = espejos & 2 ? 15 - y : y;
            const uint8_t c = color(v, paleta, pixel(b + (gy & 7) + (gy & 8 ? 32 : 0) + CUARTO[gx >> 2], gx & 3));
            if (c) img[py][px] = c;
        }
}

/* El 0 va encima de todos */
static void sprites(const Vista *v, Imagen img, int corridos, int girados)
{
    for (int i = 7; i >= 0; i--) {
        const uint8_t *forma = v->mem + PACV_FORMAS + 2 * i, *lugar = v->mem + PACV_LUGARES + 2 * i;
        const int sx = girados ? lugar[1] : 272 - lugar[1], sy = girados ? 240 - lugar[0] : lugar[0] - 31 + (i < corridos);
        sprite(v, img, forma, girados, sx, sy);
        sprite(v, img, forma, girados, sx - 256, sy);   /* el que sale por una orilla entra por la otra */
    }
}

void pacv_dibujar(const PacmanVideo *p, const PacmanCorte *corte, uint8_t *rgb)
{
    Imagen img;
    uint8_t paleta[32][3];
    Vista v;
    mirar(p, corte, &v);
    colores(p->proms, paleta);
    losetas(&v, img);
    sprites(&v, img, p->corridos, p->girados);
    for (int y = 0; y < PACV_ALTO; y++)
        for (int x = 0; x < PACV_ANCHO; x++)
            for (int c = 0; c < 3; c++) *rgb++ = paleta[v.color | img[y][x]][c];
}
