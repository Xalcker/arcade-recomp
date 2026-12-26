/*
 * Vídeo de The Simpsons (ver simpsons_video.h).
 */
#include <string.h>

#include "simpsons_video.h"

#define PRIMERA 16              /* la primera línea que se ve, en la trama: donde termina el vblank */
#define ULTIMA  (PRIMERA + SI_ALTO)
#define SIN_ESCRIBIR 0x8000u

typedef struct {
    int base;
    int layerpri[3];
} Sprites;

/* Los sprites: su prioridad contra las capas, ya ordenadas, y su color */
static void sprite(const void *ctx, int attr, uint32_t *pmask, int *color)
{
    const Sprites *s = ctx;
    const int pri = (attr & 0x0F80) >> 6;
    if (pri <= s->layerpri[2]) *pmask = 0;
    else if (pri <= s->layerpri[1]) *pmask = 0xF0;
    else if (pri <= s->layerpri[0]) *pmask = 0xF0 | 0xCC;
    else *pmask = 0xF0 | 0xCC | 0xAA;
    *color = s->base + (attr & 0x001F);
}

void simpsons_video_dibujar(Simpsons *g)
{
    static const int CI_CAPA[3] = { K053251_CI2, K053251_CI3, K053251_CI4 };
    static const u8 PRIORIDAD[3] = { 1, 2, 4 };
    SimpsonsVideo *v = g->fijo.video;
    const u8 *p51 = g->k053251.regs;
    int base[3], pri[3], capa[3] = { 0, 1, 2 };
    for (int i = 0; i < 3; i++) {
        base[i] = k053251_base_de_color(p51, CI_CAPA[i]);
        pri[i] = k053251_prioridad(p51, CI_CAPA[i]);
    }
    k053251_ordenar3(capa, pri);                /* de atrás hacia delante; pri queda en ese orden */

    const u16 fondo = (u16)(16 * k053251_base_de_color(p51, K053251_CI0));
    for (int i = PRIMERA * SI_ANCHO; i < ULTIMA * SI_ANCHO; i++) v->pen[i] = fondo;
    memset(v->pri, 0, sizeof v->pri);

    const K052109 *k = &g->k052109;
    K052109Scroll scroll;
    k052109_leer_scroll(k->ram, &scroll);
    const K052109Vista tiles = { k->ram, k->bankreg, &scroll, k->rom, k->rom_mask, simpsons_tile, k->ram[0x1E80] & 1, NULL };
    for (int i = 0; i < 3; i++)
        k052109_dibujar(&tiles, capa[i], v->pen, v->pri, SI_ANCHO, PRIMERA, ULTIMA, SI_ANCHO, base[capa[i]], PRIORIDAD[i], 0, NULL, 0, 0);

    Sprites s = { .base = k053251_base_de_color(p51, K053251_CI1) };
    memcpy(s.layerpri, pri, sizeof s.layerpri);
    k053247_draw(&g->k053247, v->pen, v->pri, SI_ANCHO, 0, SI_ANCHO, PRIMERA, ULTIMA, sprite, &s, 0);
    for (int i = 0; i < 0x800; i++)
        v->pal[i] = (u16)((g->pal[2 * i] & 0x7F) << 8 | g->pal[2 * i + 1] | (g->pal_escrita[i] ? 0 : SIN_ESCRIBIR));
}

void simpsons_video_imagen(const SimpsonsVideo *v, u8 *rgb)
{
    for (int i = 0; i < SI_ANCHO * SI_ALTO; i++) {
        const u16 px = v->pen[PRIMERA * SI_ANCHO + i];
        const unsigned pen = px & 0x7FFu, w = v->pal[pen];
        for (int c = 0; c < 3; c++) {
            /* Un color que el juego todavía no escribe es el de fábrica de MAME: sus tres bits bajos son rojo, verde y azul */
            const int c5 = (int)(w & SIN_ESCRIBIR ? (pen >> c & 1u) * 31u : w >> 5 * c & 31u), c8 = c5 << 3 | c5 >> 2;
            rgb[3 * i + c] = (u8)(px & PEN_SHADOW ? (int)((float)c8 * 0.6f) : c8);     /* la sombra de MAME */
        }
    }
}
