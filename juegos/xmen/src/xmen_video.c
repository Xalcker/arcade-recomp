/*
 * Vídeo de X-Men (ver xmen_video.h). Las reglas de mezcla son las de MAME 0.289 (konami/xmen.cpp), comprobadas contra sus
 * capturas; los chips son los de nucleos/.
 */
#include <string.h>

#include "xmen_video.h"

#define TOTAL_ANCHO 384
#define TOTAL_ALTO  264
#define X0          8       /* primera columna visible de la trama */
#define Y0          16      /* primera línea visible */

/* Desplazamientos de los sprites para k053247_draw: los (53, -2) de la placa en MAME, con la columna 96 como origen de la
 * trama (medidos contra las capturas: con cualquier otro valor la imagen difiere) */
#define SPRITES_DX  (53 - 96)
#define SPRITES_DY  (-2)

/* Los campos del K053251 que alimenta cada cosa */
#define CI_SPRITES K053251_CI1
#define CI_FONDO   K053251_CI4

typedef struct {
    int base;
    int layerpri[3];
} Sprites;

/* El sprite_callback: prioridad contra las capas y color */
static void sprite(const void *ctx, int attr, uint32_t *pmask, int *color)
{
    const Sprites *s = ctx;
    const int pri = (attr & 0x00E0) >> 4;
    if (pri <= s->layerpri[2]) *pmask = 0;
    else if (pri <= s->layerpri[1]) *pmask = 0xF0;
    else if (pri <= s->layerpri[0]) *pmask = 0xF0 | 0xCC;
    else *pmask = 0xF0 | 0xCC | 0xAA;
    *color = s->base + (attr & 0x001F);
}

/* Un color de la paleta (xBGR555) a RGB, con la sombra de MAME (factor 0,6, truncando). La entrada que el 68000 todavía no
 * escribió se ve como la deja MAME al arrancar: un color puro según los tres bits bajos de su número */
static void pintar(const Xmen *g, int pen, int sombra, u8 *o)
{
    int c[3];
    if (g->pal_escrita[pen]) {
        const unsigned w = (unsigned)(g->pal[2 * pen] << 8 | g->pal[2 * pen + 1]);
        for (int i = 0; i < 3; i++) {
            const int c5 = (int)((w >> (5 * i)) & 31);
            c[i] = (c5 << 3) | (c5 >> 2);
        }
    } else {
        for (int i = 0; i < 3; i++) c[i] = (pen >> i) & 1 ? 0xFF : 0;
    }
    for (int i = 0; i < 3; i++) o[i] = (u8)(sombra ? (int)((float)c[i] * 0.6f) : c[i]);
}

void xmen_video_dibujar(const Xmen *g, u8 *rgb)
{
    static u16 pen[TOTAL_ANCHO * TOTAL_ALTO];
    static u8 pri[TOTAL_ANCHO * TOTAL_ALTO];
    const u8 *p51 = g->k053251.regs;

    static const int ci_capa[3] = { K053251_CI3, K053251_CI0, K053251_CI2 };
    int base_capa[3], pri_capa[3], capa[3] = { 0, 1, 2 };
    for (int i = 0; i < 3; i++) {
        base_capa[i] = k053251_base_de_color(p51, ci_capa[i]);
        pri_capa[i] = k053251_prioridad(p51, ci_capa[i]);
    }
    k053251_ordenar3(capa, pri_capa);      /* de atrás hacia delante; pri_capa queda en ese orden */

    const int fondo = 16 * k053251_base_de_color(p51, CI_FONDO) + 1;
    for (size_t i = 0; i < (size_t)TOTAL_ANCHO * TOTAL_ALTO; i++) {
        pen[i] = (u16)(fondo & 0x7FF);
        pri[i] = 0;
    }

    K052109Scroll scroll;
    k052109_leer_scroll(g->k052109.ram, &scroll);
    const K052109Vista tiles = { g->k052109.ram, g->k052109.bankreg, &scroll, g->k052109.rom, g->k052109.rom_mask, xmen_tile,
                                 g->k052109.ram[0x1E80] & 1, g->k052109.ram + 0x4000 };
    static const u8 prio_dibujo[3] = { 1, 2, 4 };
    for (int i = 0; i < 3; i++)
        k052109_dibujar(&tiles, capa[i], pen + X0, pri + X0, TOTAL_ANCHO, Y0, Y0 + XM_ALTO, XM_ANCHO, base_capa[capa[i]],
                        prio_dibujo[i], -X0, NULL, 0, 0);

    /* Los sprites se dibujan de la RAM que escribe el 68000, sin el DMA con filtro de Simpsons (ahí se perderían los de orden
     * 0, como la flecha de «MOVE ON») */
    K053247 k = g->k053247;
    for (unsigned i = 0; i < XM_SPR_TAM / 2; i++) k.objram[i] = (u16)(g->spr[2 * i] << 8 | g->spr[2 * i + 1]);
    k.dx = SPRITES_DX;
    k.dy = SPRITES_DY;
    k.muestreo_mame = 1;
    Sprites s;
    s.base = k053251_base_de_color(p51, CI_SPRITES);
    memcpy(s.layerpri, pri_capa, sizeof s.layerpri);
    k053247_draw(&k, pen, pri, TOTAL_ANCHO, X0, X0 + XM_ANCHO, Y0, Y0 + XM_ALTO, sprite, &s, 0);

    for (int y = 0; y < XM_ALTO; y++)
        for (int x = 0; x < XM_ANCHO; x++) {
            const u16 px = pen[(size_t)(y + Y0) * TOTAL_ANCHO + (size_t)(x + X0)];
            pintar(g, px & 0x7FF, (px & PEN_SHADOW) != 0, rgb + ((size_t)y * XM_ANCHO + (size_t)x) * 3);
        }
}
