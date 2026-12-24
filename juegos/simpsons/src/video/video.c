/*
 * Composición de un cuadro como en la placa de The Simpsons:
 *   fondo -> 3 capas del K052109 ordenadas por el K053251 -> sprites con
 *   máscara de prioridad -> paleta xBGR555 con sombras.
 */
#include "video.h"
#include "chips.h"
#include <string.h>

#define BUF_W 320 /* ancho del búfer interno con la pantalla original */
#define BUF_H 256
#define BUF_WMAX (BUF_W + 2 * VIDEO_WIDE_MAX)

static uint16_t s_pens[BUF_WMAX * BUF_H];
static uint8_t s_prio[BUF_WMAX * BUF_H];

static uint32_t pal_rgb(const uint8_t *pal, int idx, int shadow)
{
    uint16_t w = (uint16_t)(pal[idx * 2] << 8 | pal[idx * 2 + 1]);
    int r = w & 0x1F, g = (w >> 5) & 0x1F, b = (w >> 10) & 0x1F;
    r = (r << 3) | (r >> 2);
    g = (g << 3) | (g >> 2);
    b = (b << 3) | (b >> 2);
    if (shadow) {
        /* factor de sombra por omisión de MAME (0.6) */
        r = r * 6 / 10;
        g = g * 6 / 10;
        b = b * 6 / 10;
    }
    return 0xFF000000u | (uint32_t)(r << 16 | g << 8 | b);
}

void (*g_video_hook)(const uint8_t *palette_ram) = NULL;

int g_video_wide;
uint32_t g_video_wide_frame[(SCREEN_W + 2 * VIDEO_WIDE_MAX) * SCREEN_H];

static void render(uint32_t *out, const uint8_t *pal, int extra);

void video_render(uint32_t *out, const uint8_t *pal)
{
    render(out, pal, 0);
}

void video_render_wide(uint32_t *out, const uint8_t *pal, int extra)
{
    if (extra < 0)
        extra = 0;
    if (extra > VIDEO_WIDE_MAX)
        extra = VIDEO_WIDE_MAX;
    if (extra && (g_k052109.ram[0x1E80] & 1)) {
        /* pantalla volteada: el cálculo de los márgenes no la contempla; se dibuja la
         * imagen original al centro con bordes negros */
        static uint32_t tmp[SCREEN_W * SCREEN_H];
        const int ow = SCREEN_W + 2 * extra;
        render(tmp, pal, 0);
        for (int y = 0; y < SCREEN_H; y++) {
            uint32_t *o = out + y * ow;
            for (int x = 0; x < extra; x++)
                o[x] = o[ow - 1 - x] = 0xFF000000u;
            memcpy(o + extra, tmp + y * SCREEN_W, SCREEN_W * sizeof *o);
        }
        return;
    }
    render(out, pal, extra);
}

void video_render_frame(uint32_t *frame, const uint8_t *pal)
{
    if (!g_video_wide) {
        render(frame, pal, 0);
        return;
    }
    /* las columnas centrales del cuadro ancho son exactamente el cuadro original */
    const int e = g_video_wide, ow = SCREEN_W + 2 * e;
    video_render_wide(g_video_wide_frame, pal, e);
    for (int y = 0; y < SCREEN_H; y++)
        memcpy(frame + y * SCREEN_W, g_video_wide_frame + y * ow + e, SCREEN_W * sizeof *frame);
}

static void render(uint32_t *out, const uint8_t *pal, int extra)
{
    K053251 *mix = &g_k053251;
    const int bw = BUF_W + 2 * extra, ow = SCREEN_W + 2 * extra;
    if (g_video_hook)
        g_video_hook(pal);
    int bg = mix->palidx[0];
    int layer[3] = { 0, 1, 2 };
    int lpri[3], lbase[3];
    for (int i = 0; i < 3; i++) {
        lbase[i] = mix->palidx[2 + i];
        lpri[i] = mix->regs[2 + i];
    }
    /* mayor valor (menor prioridad) primero */
    k053251_ordenar3(layer, lpri);

    K052109 *k = &g_k052109;
    const K052109Vista tiles = { k->ram, k->bankreg, &k->scroll, k->rom, k->rom_mask, simpsons_tile, k->ram[0x1E80] & 1, NULL };
    /* columnas del búfer que son la imagen original (el resto son márgenes de la pantalla ancha) */
    const int cx0 = extra + SCREEN_X0, cx1 = cx0 + SCREEN_W;

    int y0 = SCREEN_Y0, y1 = SCREEN_Y0 + SCREEN_H;
    for (int y = y0; y < y1; y++) {
        uint16_t *p = s_pens + y * bw;
        for (int x = 0; x < bw; x++)
            p[x] = (uint16_t)(bg * 16);
        memset(s_prio + y * bw, 0, (size_t)bw);
    }
    static const uint8_t pbits[3] = { 1, 2, 4 };
    for (int i = 0; i < 3; i++) {
        if (layer[i] == 0 && extra)
            /* la capa fija (marcador y textos) fuera del área original solo tiene basura:
             * se dibuja únicamente sobre las 288 columnas visibles originales (en las 16
             * ocultas de cada lado el juego pone tiles negros) */
            k052109_dibujar(&tiles, 0, s_pens + extra + SCREEN_X0, s_prio + extra + SCREEN_X0, bw, y0, y1, SCREEN_W,
                            lbase[0], pbits[i], -SCREEN_X0, NULL, 0, 0);
        else
            /* pantalla ancha: fuera de las columnas originales no se dibujan los tiles que el juego no escribió en esta
             * escena (son restos de la escena anterior) */
            k052109_dibujar(&tiles, layer[i], s_pens, s_prio, bw, y0, y1, bw, lbase[layer[i]], pbits[i], extra,
                            layer[i] != 0 && extra > 0 ? simpsons_sombra(layer[i]) : NULL, cx0, cx1);
    }

    SpriteCtx sc;
    sc.colorbase = mix->palidx[1];
    sc.layerpri[0] = lpri[0];
    sc.layerpri[1] = lpri[1];
    sc.layerpri[2] = lpri[2];
    k053247_draw(&g_k053247, s_pens, s_prio, bw, 0, bw, y0, y1, simpsons_sprite, &sc, extra);

    for (int y = 0; y < SCREEN_H; y++) {
        const uint16_t *p = s_pens + (y + y0) * bw;
        uint32_t *o = out + y * ow;
        for (int x = 0; x < ow; x++)
            o[x] = pal_rgb(pal, p[x + SCREEN_X0] & 0x7FF, (p[x + SCREEN_X0] & PEN_SHADOW) != 0);
    }
}
