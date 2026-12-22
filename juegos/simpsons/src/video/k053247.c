/*
 * Konami K053246/K053247 (sprites con zoom) y K053251 (codificador de
 * prioridades). Implementación propia según el modelo de MAME.
 */
#include "k053247.h"
#include <string.h>

K053247 g_k053247;
K053251 g_k053251;

void k053247_reset(void)
{
    K053247 *k = &g_k053247;
    const uint8_t *rom = k->rom;
    uint32_t mask = k->rom_mask;
    int dx = k->dx, dy = k->dy;
    memset(k, 0, sizeof(*k));
    k->rom = rom;
    k->rom_mask = mask;
    k->dx = dx;
    k->dy = dy;
}

void k053246_write(int off, uint8_t v)
{
    g_k053247.regs[off & 7] = v;
}

uint8_t k053246_read(int off)
{
    K053247 *k = &g_k053247;
    if (!k->objcha || !k->rom)
        return 0;
    uint32_t a = ((uint32_t)k->regs[6] << 17) | ((uint32_t)k->regs[7] << 9) | ((uint32_t)k->regs[4] << 1);
    return k->rom[(a | ((off & 1) ^ 1)) & k->rom_mask];
}

int k053246_irq_enabled(void)
{
    return (g_k053247.regs[5] & 0x10) != 0;
}

void k053247_dma(const uint8_t *spriteram)
{
    K053247 *k = &g_k053247;
    int dst = 0;
    for (int i = 0; i < 256; i++) {
        const uint8_t *s = spriteram + i * 16;
        uint16_t w0 = (uint16_t)(s[0] << 8 | s[1]);
        if ((w0 & 0x8000) && (w0 & 0xFF)) {
            for (int w = 0; w < 8; w++)
                k->objram[dst * 8 + w] = (uint16_t)(s[w * 2] << 8 | s[w * 2 + 1]);
            dst++;
        }
    }
    for (; dst < 256; dst++)
        k->objram[dst * 8] = 0;
}

/* Posición del nibble de cada píxel dentro de la fila de 8 bytes. */
static const uint8_t px_nibble[16] = { 2, 3, 0, 1, 6, 7, 4, 5, 10, 11, 8, 9, 14, 15, 12, 13 };

static inline int sprite_pen(const K053247 *k, uint32_t tile, int x, int y)
{
    int n = px_nibble[x];
    uint8_t b = k->rom[(tile * 128 + (uint32_t)y * 8 + (uint32_t)(n >> 1)) & k->rom_mask];
    return (n & 1) ? (b & 0x0F) : (b >> 4);
}

static void draw_tile(const K053247 *k, uint16_t *pens, uint8_t *prio, int stride,
                      int cx0, int cx1, int cy0, int cy1,
                      uint32_t tile, int color, int flipx, int flipy,
                      int x0, int y0, int w, int h, uint32_t pmask, int shadow)
{
    if (w <= 0 || h <= 0)
        return;
    pmask |= 0x80000000u;
    for (int yy = 0; yy < h; yy++) {
        int sy = y0 + yy;
        if (sy < cy0 || sy >= cy1)
            continue;
        int srcy = (yy * 16) / h;
        if (flipy)
            srcy = 15 - srcy;
        uint16_t *d = pens + sy * stride;
        uint8_t *pd = prio + sy * stride;
        for (int xx = 0; xx < w; xx++) {
            int sx = x0 + xx;
            if (sx < cx0 || sx >= cx1)
                continue;
            int srcx = (xx * 16) / w;
            if (flipx)
                srcx = 15 - srcx;
            int pen = sprite_pen(k, tile, srcx, srcy);
            if (!pen)
                continue;
            uint8_t pr = pd[sx];
            if (pen == 15 && shadow) {
                if (!(pr & 0x80) && !((1u << (pr & 0x1F)) & pmask)) {
                    d[sx] |= PEN_SHADOW;
                    pd[sx] = (uint8_t)(pr | 0x80);
                }
            } else {
                if (!((1u << (pr & 0x1F)) & pmask))
                    d[sx] = (uint16_t)((color * 16 + pen) & 0x7FF);
                pd[sx] = 31;
            }
        }
    }
}

static int recip(int raw)
{
    if (!raw)
        return 0x800000;
    return (0x400000 + raw / 2) / raw;
}

static const int XO[8] = { 0, 1, 4, 5, 16, 17, 20, 21 };
static const int YO[8] = { 0, 2, 8, 10, 32, 34, 40, 42 };

void k053247_draw(uint16_t *pens, uint8_t *prio, int stride, int cx0, int cx1,
                  int cy0, int cy1, const SpriteCtx *ctx, int xshift)
{
    K053247 *k = &g_k053247;
    int list[256], n = 0;
    if (!k->rom)
        return;
    for (int i = 0; i < 256; i++)
        if (k->objram[i * 8] & 0x8000)
            list[n++] = i;
    /* orden igual al del hardware modelado (PRI = 0) */
    for (int y = 0; y < n - 1; y++)
        for (int x = y + 1; x < n; x++)
            if ((k->objram[list[y] * 8] & 0xFF) <= (k->objram[list[x] * 8] & 0xFF)) {
                int t = list[y];
                list[y] = list[x];
                list[x] = t;
            }

    int offx = (int16_t)(k->regs[0] << 8 | k->regs[1]);
    int offy = (int16_t)(k->regs[2] << 8 | k->regs[3]);

    for (int li = n - 1; li >= 0; li--) {
        const uint16_t *w = &k->objram[list[li] * 8];
        int code = w[1];
        int attr = w[6];
        int shadow = (attr >> 10) & 3;

        /* callback de The Simpsons */
        int pri = (attr & 0x0F80) >> 6;
        uint32_t pmask;
        if (pri <= ctx->layerpri[2]) pmask = 0;
        else if (pri <= ctx->layerpri[1]) pmask = 0xF0;
        else if (pri <= ctx->layerpri[0]) pmask = 0xFC;
        else pmask = 0xFE;
        int color = ctx->colorbase + (attr & 0x1F);

        int ox = w[3] & 0x3FF;
        int oy = w[2] & 0x3FF;
        int zy = w[4] & 0x3FF;
        int zoomy = recip(zy), zoomx, zx;
        if (!(w[0] & 0x4000)) {
            zx = w[5] & 0x3FF;
            zoomx = recip(zx);
        } else {
            zoomx = zoomy;
            zx = zy;
        }
        (void)zx;
        int flipx = (w[0] & 0x1000) != 0;
        int flipy = (w[0] & 0x2000) != 0;
        int mirrorx = (attr & 0x4000) != 0;
        int mirrory = (attr & 0x8000) != 0;
        if (mirrorx)
            flipx = 0;
        if (k->regs[5] & 1) {
            ox = -ox;
            if (!mirrorx)
                flipx = !flipx;
        }
        if (k->regs[5] & 2) {
            oy = -oy;
            if (!mirrory)
                flipy = !flipy;
        }
        ox = (ox - offx) & 1023;
        oy = (-oy - offy) & 1023;
        if (ox >= 640) ox -= 1024;
        if (oy >= 512) oy -= 1024;
        int width = 1 << ((w[0] >> 8) & 3);
        int height = 1 << ((w[0] >> 10) & 3);
        ox += k->dx + xshift;
        oy -= k->dy;
        ox -= (zoomx * width) >> 13;
        oy -= (zoomy * height) >> 13;

        int c = code & 0x3F, base = code & ~0x3F;
        int xa = (c & 1) + 2 * ((c >> 2) & 1) + 4 * ((c >> 4) & 1);
        int ya = ((c >> 1) & 1) + 2 * ((c >> 3) & 1) + 4 * ((c >> 5) & 1);

        for (int j = 0; j < height; j++) {
            int ty0 = oy + ((zoomy * j + 0x800) >> 12);
            int ty1 = oy + ((zoomy * (j + 1) + 0x800) >> 12);
            int rowterm, fy;
            if (mirrory) {
                if ((!flipy) ^ (2 * j >= height)) {
                    rowterm = YO[(height - 1 - j + ya) & 7];
                    fy = 1;
                } else {
                    rowterm = YO[(j + ya) & 7];
                    fy = 0;
                }
            } else {
                rowterm = flipy ? YO[(height - 1 - j + ya) & 7] : YO[(j + ya) & 7];
                fy = flipy;
            }
            for (int i = 0; i < width; i++) {
                int tx0 = ox + ((zoomx * i + 0x800) >> 12);
                int tx1 = ox + ((zoomx * (i + 1) + 0x800) >> 12);
                int colterm, fx;
                if (mirrorx) {
                    if ((!flipx) ^ (2 * i < width)) {
                        colterm = XO[(width - 1 - i + xa) & 7];
                        fx = 1;
                    } else {
                        colterm = XO[(i + xa) & 7];
                        fx = 0;
                    }
                } else {
                    colterm = flipx ? XO[(width - 1 - i + xa) & 7] : XO[(i + xa) & 7];
                    fx = flipx;
                }
                uint32_t tile = (uint32_t)(base + colterm + rowterm);
                draw_tile(k, pens, prio, stride, cx0, cx1, cy0, cy1, tile, color, fx, fy,
                          tx0, ty0, tx1 - tx0, ty1 - ty0, pmask, shadow);
                if (mirrory && height == 1)
                    draw_tile(k, pens, prio, stride, cx0, cx1, cy0, cy1, tile, color, fx, !fy,
                              tx0, ty0, tx1 - tx0, ty1 - ty0, pmask, shadow);
            }
        }
    }
}

/* ---------------- K053251 ---------------- */

static void k053251_recalc(void)
{
    K053251 *k = &g_k053251;
    k->palidx[0] = 32 * (k->regs[9] & 3);
    k->palidx[1] = 32 * ((k->regs[9] >> 2) & 3);
    k->palidx[2] = 32 * ((k->regs[9] >> 4) & 3);
    k->palidx[3] = 16 * (k->regs[10] & 7);
    k->palidx[4] = 16 * ((k->regs[10] >> 3) & 7);
}

void k053251_reset(void)
{
    memset(&g_k053251, 0, sizeof(g_k053251));
    k053251_recalc();
}

void k053251_write(int off, uint8_t v)
{
    off &= 15;
    g_k053251.regs[off] = v & 0x3F;
    if (off == 9 || off == 10)
        k053251_recalc();
}
