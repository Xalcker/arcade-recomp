/*
 * Los chips de vídeo de The Simpsons (ver chips.h). Los núcleos están en nucleos/k052109, k053247 y k053251.
 */
#include <string.h>

#include "chips.h"

K052109 g_k052109;
K053247 g_k053247;
K053251 g_k053251;

/*
 * Sombra de escrituras, solo para la pantalla ancha (no forma parte del estado de la máquina:
 * no entra en los estados guardados ni en el rebobinado, y nada de la emulación la lee).
 *
 * El juego escribe las columnas del mapa de tiles de las capas A y B justo por delante del
 * borde visible, así que al empezar una escena las columnas que quedan fuera del área original
 * conservan tiles de la escena anterior. Para poder taparlas se anota qué tiles se escribieron
 * desde que empezó la escena. Una escena nueva empieza cuando el juego reescribe por completo
 * (atributo y código de los 2048 tiles) una capa en un solo cuadro: es la limpieza que hace
 * al cargar cada nivel. Entonces esa capa queda toda válida (el contenido es el que el juego
 * puso) y la otra solo conserva lo escrito en ese mismo cuadro.
 */
#define SH_TILES 2048
#define SH_ALL_BYTES (2 * SH_TILES) /* atributo + código de una capa completa */
static uint8_t s_valid[2][SH_TILES]; /* [capa A/B][tile]: escrito desde el inicio de la escena */
static uint8_t s_frm[2][SH_TILES];   /* bit 0 = atributo, bit 1 = código escritos en este cuadro */
static int s_nfrm[2];                /* bytes distintos escritos en este cuadro, por capa */

/* Sin información (arranque, estado cargado): se da todo por válido, es decir, los márgenes
 * se ven como antes de existir la sombra; es lo menos molesto si no se sabe nada. */
void k052109_shadow_reset(void)
{
    memset(s_valid, 1, sizeof s_valid);
    memset(s_frm, 0, sizeof s_frm);
    s_nfrm[0] = s_nfrm[1] = 0;
}

static void shadow_write(uint16_t off)
{
    int o = off & 0x1FFF;
    if (off >= 0x4000 || o < 0x800 || o >= 0x1800)
        return; /* solo atributos (0x0800-0x17FF) y códigos (0x2800-0x37FF) de las capas A y B */
    int l = o >= 0x1000, idx = o & 0x7FF;
    uint8_t bit = off >= 0x2000 ? 2 : 1;
    s_valid[l][idx] = 1;
    if (!(s_frm[l][idx] & bit)) {
        s_frm[l][idx] |= bit;
        s_nfrm[l]++;
    }
}

/* Al cerrar cada cuadro: detecta la limpieza completa de una capa (escena nueva). */
static void shadow_frame(void)
{
    int full[2] = { s_nfrm[0] >= SH_ALL_BYTES, s_nfrm[1] >= SH_ALL_BYTES };
    if (full[0] || full[1]) {
        for (int l = 0; l < 2; l++) {
            if (full[l]) {
                memset(s_valid[l], 1, SH_TILES);
            } else {
                for (int i = 0; i < SH_TILES; i++)
                    s_valid[l][i] = s_frm[l][i] != 0;
            }
        }
    }
    memset(s_frm, 0, sizeof s_frm);
    s_nfrm[0] = s_nfrm[1] = 0;
}

const uint8_t *simpsons_sombra(int layer)
{
    return s_valid[layer - 1];
}

void simpsons_k052109_reset(void)
{
    k052109_reset(&g_k052109);
    k052109_shadow_reset();
}

void simpsons_k052109_write(uint16_t off, uint8_t v)
{
    if (off >= 0x6000)
        return;
    shadow_write(off);
    k052109_write(&g_k052109, off, v);
}

void simpsons_k052109_latch(void)
{
    shadow_frame();
    k052109_latch_scroll(&g_k052109);
}

/* tile_callback de The Simpsons */
void simpsons_tile(int capa, int banco, int color, uint8_t codigo_bajo, uint32_t *codigo, int *colsel)
{
    (void)capa;
    *codigo = (uint32_t)(codigo_bajo | ((color & 0x3F) << 8) | (banco << 14));
    *colsel = (color & 0xC0) >> 6;
}

/* sprite_callback de The Simpsons */
void simpsons_sprite(const void *ctx, int attr, uint32_t *pmask, int *color)
{
    const SpriteCtx *c = ctx;
    int pri = (attr & 0x0F80) >> 6;
    if (pri <= c->layerpri[2]) *pmask = 0;
    else if (pri <= c->layerpri[1]) *pmask = 0xF0;
    else if (pri <= c->layerpri[0]) *pmask = 0xFC;
    else *pmask = 0xFE;
    *color = c->colorbase + (attr & 0x1F);
}
