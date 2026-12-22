/*
 * Konami K052109 + K051962 (generador de tilemaps), con el callback de
 * tiles de The Simpsons.
 *
 * Organización de la RAM (por capa 0=FIX, 1=A, 2=B):
 *   0x0000 + capa*0x800  atributo/color
 *   0x2000 + capa*0x800  código (byte bajo)
 *   0x1800/0x3800        tablas de scroll Y por columna (A/B), 0x180C/0x380C Y global
 *   0x1A00/0x3A00        tablas de scroll X (16 bits LE)
 *   0x1C00 modo de color, 0x1C80 modo de scroll, 0x1D00 IRQ, 0x1D80/0x1F00
 *   bancos de ROM, 0x1E00 sub-banco de lectura de ROM, 0x1E80 volteo.
 */
#include "k052109.h"
#include <string.h>

K052109 g_k052109;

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

void k052109_reset(void)
{
    K052109 *k = &g_k052109;
    const uint8_t *rom = k->rom;
    uint32_t mask = k->rom_mask;
    memset(k, 0, sizeof(*k));
    k->rom = rom;
    k->rom_mask = mask;
    k052109_shadow_reset();
}

static void tile_code(const K052109 *k, uint8_t attr, uint8_t code_lo, int *code, int *colsel, int *flipy)
{
    int slot = (attr >> 2) & 3;
    int nib = k->bankreg[slot];
    int color = attr;
    int bank;
    if (!(k->ram[0x1C00] & 0x40))
        color = (color & 0xF3) | ((nib & 3) << 2);
    bank = nib >> 2;
    *flipy = (color & 0x02) && (k->ram[0x1E80] & 0x04);
    /* callback de The Simpsons */
    *code = code_lo | ((color & 0x3F) << 8) | (bank << 14);
    *colsel = (color & 0xC0) >> 6;
}

uint8_t k052109_read(uint16_t off)
{
    K052109 *k = &g_k052109;
    if (k->rmrd) {
        int idx = (off & 0x1FFF) >> 5;
        int color = k->romsubbank;
        int slot = (color >> 2) & 3;
        int bank = k->bankreg[slot] >> 2;
        uint32_t code = (uint32_t)(idx | ((color & 0x3F) << 8) | (bank << 14));
        uint32_t addr = (code << 5) | (off & 0x1F);
        return k->rom ? k->rom[addr & k->rom_mask] : 0;
    }
    if (off < 0x6000)
        return k->ram[off];
    return 0;
}

void k052109_write(uint16_t off, uint8_t v)
{
    K052109 *k = &g_k052109;
    if (off >= 0x6000)
        return;
    k->ram[off] = v;
    shadow_write(off);
    if ((off & 0x1FFF) < 0x1800)
        return;
    switch (off) {
    case 0x1D00:
        k->irq_enable = (v >> 2) & 1;
        break;
    case 0x1D80:
        k->bankreg[0] = v & 0x0F;
        k->bankreg[1] = (v >> 4) & 0x0F;
        break;
    case 0x1E00:
    case 0x3E00:
        k->romsubbank = v;
        break;
    case 0x1E80:
        k->ram[0x1E80] = v & 7;
        break;
    case 0x1F00:
        k->bankreg[2] = v & 0x0F;
        k->bankreg[3] = (v >> 4) & 0x0F;
        break;
    default:
        break;
    }
}

/* Copia el estado de scroll (se llama al final del vblank). */
void k052109_latch_scroll(void)
{
    K052109 *k = &g_k052109;
    shadow_frame();
    for (int l = 0; l < 2; l++) {
        int ctrl = (k->ram[0x1C80] >> (l * 3)) & 7;
        int ybase = l ? 0x3800 : 0x1800;
        int xbase = l ? 0x3A00 : 0x1A00;
        int rowbits = ctrl & 3;
        k->mode_row[l] = rowbits == 2 ? 1 : rowbits == 3 ? 2 : 0;
        k->mode_col[l] = (ctrl >> 2) & 1;
        k->globy[l] = k->ram[ybase + 0x0C];
        k->globx[l] = (uint16_t)(k->ram[xbase] | k->ram[xbase + 1] << 8);
        for (int s = 0; s < 256; s++) {
            int e;
            switch (k->mode_row[l]) {
            case 1: e = xbase + 16 * (s >> 3); break;
            case 2: e = xbase + 2 * s; break;
            default: e = xbase; break;
            }
            k->rowx[l][s] = (uint16_t)(k->ram[e] | k->ram[e + 1] << 8);
        }
        for (int i = 0; i < 64; i++)
            k->coly[l][i] = k->ram[ybase + i];
    }
}

void k052109_draw(int layer, uint16_t *pens, uint8_t *prio, int stride,
                  int y0, int y1, int width, int colorbase, uint8_t pri, int xshift)
{
    K052109 *k = &g_k052109;
    int flipscreen = k->ram[0x1E80] & 1;
    int dx = (layer == 0 ? -96 : -90) + xshift;
    const uint8_t *rom = k->rom;
    /* columnas del búfer que son la imagen original (el resto son márgenes de la pantalla ancha) */
    const int mask_margins = layer != 0 && xshift > 0;
    const int cx0 = xshift + 16, cx1 = cx0 + 288;
    if (!rom)
        return;
    for (int sy = y0; sy < y1; sy++) {
        int line = flipscreen ? (255 - sy) : sy;
        int xs, ys_glob;
        int l = layer - 1;
        if (layer == 0) {
            xs = 0;
            ys_glob = 0;
        } else {
            xs = k->rowx[l][line & 255];
            ys_glob = k->globy[l];
        }
        uint16_t *dst = pens + sy * stride;
        uint8_t *pd = prio + sy * stride;
        for (int sx = 0; sx < width; sx++) {
            int px = flipscreen ? (width - 1 - sx) : sx;
            int tx = (px - dx + xs) & 511;
            int ty;
            if (layer != 0 && k->mode_col[l]) {
                int col = ((tx >> 3) - (k->mode_row[l] ? (xs >> 3) : (k->globx[l] >> 3))) & 63;
                ty = (line + k->coly[l][col]) & 255;
            } else {
                ty = (line + ys_glob) & 255;
            }
            int idx = (ty >> 3) * 64 + (tx >> 3);
            /* pantalla ancha: fuera de las columnas originales no se dibujan los tiles que el juego
             * no escribió en esta escena (son restos de la escena anterior) */
            if (mask_margins && (sx < cx0 || sx >= cx1) && !s_valid[l][idx])
                continue;
            uint8_t attr = k->ram[layer * 0x800 + idx];
            uint8_t lo = k->ram[0x2000 + layer * 0x800 + idx];
            int code, colsel, flipy;
            tile_code(k, attr, lo, &code, &colsel, &flipy);
            int r = ty & 7, cx = tx & 7;
            if (flipy)
                r = 7 - r;
            uint32_t base = ((uint32_t)code << 5) + (uint32_t)r * 4;
            int sh = 7 - cx;
            int pen = (((rom[(base + 3) & k->rom_mask] >> sh) & 1) << 3) |
                      (((rom[(base + 2) & k->rom_mask] >> sh) & 1) << 2) |
                      (((rom[(base + 1) & k->rom_mask] >> sh) & 1) << 1) |
                      ((rom[base & k->rom_mask] >> sh) & 1);
            if (pen) {
                dst[sx] = (uint16_t)(((colorbase + colsel) * 16 + pen) & 0x7FF);
                pd[sx] |= pri;
            }
        }
    }
}
