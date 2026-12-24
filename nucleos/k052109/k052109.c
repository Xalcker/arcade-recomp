/*
 * Konami K052109 + K051962 (ver k052109.h). Sale de juegos/simpsons/src/video/k052109.c (mismo titular y licencia) y del
 * dibujo de tiles de placas/konami-tmnt2/src/kt2_video.c, que decodificaban el mismo chip.
 */
#include "k052109.h"

#include <string.h>

void k052109_reset(K052109 *k)
{
    const uint8_t *rom = k->rom;
    uint32_t mask = k->rom_mask;
    memset(k, 0, sizeof(*k));
    k->rom = rom;
    k->rom_mask = mask;
}

/* La parte del chip: el color con la sustitución de banco, el banco y el volteo vertical */
static void tile_chip(const uint8_t *ram, const uint8_t *bankreg, uint8_t attr, int *color, int *banco, int *flipy)
{
    int slot = (attr >> 2) & 3;
    int nib = bankreg[slot];
    int c = attr;
    if (!(ram[0x1C00] & 0x40))
        c = (c & 0xF3) | ((nib & 3) << 2);
    *color = c;
    *banco = nib >> 2;
    *flipy = (c & 0x02) && (ram[0x1E80] & 0x04);
}

uint8_t k052109_read(const K052109 *k, uint16_t off, K052109Tile tile)
{
    if (k->rmrd) {
        int idx = (off & 0x1FFF) >> 5;
        int color = k->romsubbank;
        int slot = (color >> 2) & 3;
        int bank = k->bankreg[slot] >> 2;
        uint32_t code;
        int colsel;
        tile(0, bank, color, (uint8_t)idx, &code, &colsel);
        uint32_t addr = (code << 5) | (off & 0x1F);
        return k->rom ? k->rom[addr & k->rom_mask] : 0;
    }
    if (off < 0x6000)
        return k->ram[off];
    return 0;
}

void k052109_write(K052109 *k, uint16_t off, uint8_t v)
{
    if (off >= 0x6000)
        return;
    k->ram[off] = v;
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

void k052109_leer_bancos(const uint8_t *ram, uint8_t bankreg[4])
{
    bankreg[0] = ram[0x1D80] & 0x0F;
    bankreg[1] = (ram[0x1D80] >> 4) & 0x0F;
    bankreg[2] = ram[0x1F00] & 0x0F;
    bankreg[3] = (ram[0x1F00] >> 4) & 0x0F;
}

void k052109_leer_scroll(const uint8_t *ram, K052109Scroll *s)
{
    for (int l = 0; l < 2; l++) {
        int ctrl = (ram[0x1C80] >> (l * 3)) & 7;
        int ybase = l ? 0x3800 : 0x1800;
        int xbase = l ? 0x3A00 : 0x1A00;
        int rowbits = ctrl & 3;
        s->mode_row[l] = rowbits == 2 ? 1 : rowbits == 3 ? 2 : 0;
        s->mode_col[l] = (ctrl >> 2) & 1;
        s->globy[l] = ram[ybase + 0x0C];
        s->globx[l] = (uint16_t)(ram[xbase] | ram[xbase + 1] << 8);
        for (int n = 0; n < 256; n++) {
            int e;
            switch (s->mode_row[l]) {
            case 1: e = xbase + 16 * (n >> 3); break;
            case 2: e = xbase + 2 * n; break;
            default: e = xbase; break;
            }
            s->rowx[l][n] = (uint16_t)(ram[e] | ram[e + 1] << 8);
        }
        for (int i = 0; i < 64; i++)
            s->coly[l][i] = ram[ybase + i];
    }
}

void k052109_latch_scroll(K052109 *k)
{
    k052109_leer_scroll(k->ram, &k->scroll);
}

void k052109_dibujar(const K052109Vista *v, int layer, uint16_t *pens, uint8_t *prio, int stride, int y0, int y1, int width,
                     int colorbase, uint8_t pri, int xshift, const uint8_t *valido, int vx0, int vx1)
{
    const uint8_t *ram = v->ram, *rom = v->rom;
    const K052109Scroll *s = v->scroll;
    const int volteo = v->volteo;
    int dx = (layer == 0 ? -96 : -90) + xshift;
    if (!rom)
        return;
    for (int sy = y0; sy < y1; sy++) {
        int line = volteo ? (255 - sy) : sy;
        int xs, ys_glob;
        int l = layer - 1;
        if (layer == 0) {
            xs = 0;
            ys_glob = 0;
        } else {
            xs = s->rowx[l][line & 255];
            ys_glob = s->globy[l];
        }
        uint16_t *dst = pens + sy * stride;
        uint8_t *pd = prio + sy * stride;
        for (int sx = 0; sx < width; sx++) {
            int px = volteo ? (width - 1 - sx) : sx;
            int tx = (px - dx + xs) & 511;
            int ty;
            if (layer != 0 && s->mode_col[l]) {
                int col = ((tx >> 3) - (s->mode_row[l] ? (xs >> 3) : (s->globx[l] >> 3))) & 63;
                ty = (line + s->coly[l][col]) & 255;
            } else {
                ty = (line + ys_glob) & 255;
            }
            int idx = (ty >> 3) * 64 + (tx >> 3);
            if (valido && (sx < vx0 || sx >= vx1) && !valido[idx])
                continue;
            uint8_t attr = ram[layer * 0x800 + idx];
            uint8_t lo = ram[0x2000 + layer * 0x800 + idx];
            int color, banco, flipy, colsel;
            uint32_t code;
            tile_chip(ram, v->bankreg, attr, &color, &banco, &flipy);
            v->tile(layer, banco, color, lo, &code, &colsel);
            if (v->codigo_alto)
                code |= (uint32_t)v->codigo_alto[layer * 0x800 + idx] << 8;
            int r = ty & 7, cx = tx & 7;
            if (flipy)
                r = 7 - r;
            uint32_t base = (code << 5) + (uint32_t)r * 4;
            int sh = 7 - cx;
            int pen = (((rom[(base + 3) & v->rom_mask] >> sh) & 1) << 3) |
                      (((rom[(base + 2) & v->rom_mask] >> sh) & 1) << 2) |
                      (((rom[(base + 1) & v->rom_mask] >> sh) & 1) << 1) |
                      ((rom[base & v->rom_mask] >> sh) & 1);
            if (pen) {
                dst[sx] = (uint16_t)(((colorbase + colsel) * 16 + pen) & 0x7FF);
                pd[sx] |= pri;
            }
        }
    }
}
