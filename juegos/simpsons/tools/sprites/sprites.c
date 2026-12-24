/*
 * simpsons-sprites: extractor de sprites (y tiles de fondo) de The Simpsons.
 *
 *   simpsons-sprites --rom-dir DIR --out DIR [--static]
 *                    [--live [--frames N] [--players K] [--no-bg]
 *                     [--state ARCHIVO --load-at N]]
 *
 * --static  vuelca todos los tiles de la ROM (sprites de 16x16 y tiles de fondo
 *           de 8x8), sin duplicados ni vacíos, en hojas PNG indexadas.
 * --live    corre el juego sin ventana y, en cada cuadro, recorre la lista de
 *           sprites igual que el renderizador (k053247_draw). Cada objeto
 *           distinto (código, tamaño) se guarda compuesto, con su paleta real.
 *
 * Los PNG se escriben sin compresión para no depender de bibliotecas.
 */
#include "../../src/machine/simpsons.h"
#include "../../src/machine/savestate.h"
#include "../../src/cpu/kruntime.h"
#include "../../src/video/video.h"
#include "../../src/video/chips.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir((p), 0755)
#endif

#define MAXVAR 32    /* variantes de paleta guardadas por sprite */
#define BGMAXVAR 16  /* variantes de paleta guardadas por tile de fondo */
#define BG_EVERY 2   /* el fondo se muestrea cada N cuadros */

static const char *s_out = ".";

/* ------------------------------------------------------------------ */
/* Utilidades: rutas, hash, PNG                                         */
/* ------------------------------------------------------------------ */

static void make_dirs(const char *path)
{
    char buf[1024];
    size_t n = strlen(path);
    if (n >= sizeof buf)
        return;
    memcpy(buf, path, n + 1);
    for (size_t i = 1; i <= n; i++) {
        if (buf[i] == '/' || buf[i] == '\\' || buf[i] == 0) {
            char c = buf[i];
            buf[i] = 0;
            if (!(i == 2 && buf[1] == ':'))
                MKDIR(buf);
            buf[i] = c;
        }
    }
}

static void out_path(char *dst, size_t n, const char *rel)
{
    snprintf(dst, n, "%s/%s", s_out, rel);
}

static uint64_t fnv64(const uint8_t *b, size_t n, uint64_t h)
{
    for (size_t i = 0; i < n; i++)
        h = (h ^ b[i]) * 1099511628211ull;
    return h;
}

static uint32_t s_crc_tab[256];
static int s_crc_ready;

static uint32_t crc_update(uint32_t c, const uint8_t *p, size_t n)
{
    if (!s_crc_ready) {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t v = i;
            for (int k = 0; k < 8; k++)
                v = (v >> 1) ^ (0xEDB88320u & (0u - (v & 1)));
            s_crc_tab[i] = v;
        }
        s_crc_ready = 1;
    }
    for (size_t i = 0; i < n; i++)
        c = s_crc_tab[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return c;
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static void png_chunk(FILE *f, const char *type, const uint8_t *data, uint32_t len)
{
    uint8_t b[8];
    put32(b, len);
    memcpy(b + 4, type, 4);
    fwrite(b, 1, 8, f);
    uint32_t c = crc_update(0xFFFFFFFFu, (const uint8_t *)type, 4);
    if (len) {
        fwrite(data, 1, len, f);
        c = crc_update(c, data, len);
    }
    put32(b, c ^ 0xFFFFFFFFu);
    fwrite(b, 1, 4, f);
}

/* ctype 3 = indexado de 8 bits (bpp 1); ctype 6 = RGBA de 8 bits (bpp 4). */
static int png_write(const char *path, int w, int h, int ctype, const uint8_t *img,
                     const uint8_t *plte, int nplte, const uint8_t *trns, int ntrns)
{
    int bpp = ctype == 6 ? 4 : 1;
    FILE *f = fopen(path, "wb");
    if (!f)
        return -1;
    static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    fwrite(sig, 1, 8, f);
    uint8_t ihdr[13];
    put32(ihdr, (uint32_t)w);
    put32(ihdr + 4, (uint32_t)h);
    ihdr[8] = 8;
    ihdr[9] = (uint8_t)ctype;
    ihdr[10] = ihdr[11] = ihdr[12] = 0;
    png_chunk(f, "IHDR", ihdr, 13);
    if (ctype == 3) {
        png_chunk(f, "PLTE", plte, (uint32_t)(nplte * 3));
        if (ntrns)
            png_chunk(f, "tRNS", trns, (uint32_t)ntrns);
    }
    size_t row = (size_t)w * (size_t)bpp;
    size_t raw_len = (size_t)h * (row + 1);
    uint8_t *raw = (uint8_t *)malloc(raw_len);
    size_t nblocks = (raw_len + 65534) / 65535;
    size_t zlen = 2 + raw_len + nblocks * 5 + 4;
    uint8_t *z = (uint8_t *)malloc(zlen);
    if (!raw || !z) {
        free(raw);
        free(z);
        fclose(f);
        return -1;
    }
    for (int y = 0; y < h; y++) {
        raw[(size_t)y * (row + 1)] = 0;
        memcpy(raw + (size_t)y * (row + 1) + 1, img + (size_t)y * row, row);
    }
    size_t zo = 0;
    z[zo++] = 0x78;
    z[zo++] = 0x01;
    uint32_t a = 1, b2 = 0;
    for (size_t i = 0; i < raw_len; i++) {
        a = (a + raw[i]) % 65521;
        b2 = (b2 + a) % 65521;
    }
    for (size_t pos = 0; pos < raw_len; pos += 65535) {
        size_t n = raw_len - pos < 65535 ? raw_len - pos : 65535;
        z[zo++] = (uint8_t)(pos + n >= raw_len ? 1 : 0);
        z[zo++] = (uint8_t)n;
        z[zo++] = (uint8_t)(n >> 8);
        z[zo++] = (uint8_t)~n;
        z[zo++] = (uint8_t)(~n >> 8);
        memcpy(z + zo, raw + pos, n);
        zo += n;
    }
    put32(z + zo, (b2 << 16) | a);
    zo += 4;
    png_chunk(f, "IDAT", z, (uint32_t)zo);
    png_chunk(f, "IEND", NULL, 0);
    free(raw);
    free(z);
    fclose(f);
    return 0;
}

static void json_str(FILE *f, const char *s)
{
    fputc('"', f);
    for (; *s; s++) {
        if (*s == '"' || *s == '\\')
            fputc('\\', f);
        fputc(*s, f);
    }
    fputc('"', f);
}

/* ------------------------------------------------------------------ */
/* Decodificación de tiles y paleta                                     */
/* ------------------------------------------------------------------ */

/* Igual que nucleos/k053247: posición del nibble de cada píxel en la fila de 8 bytes. */
static const uint8_t px_nibble[16] = { 2, 3, 0, 1, 6, 7, 4, 5, 10, 11, 8, 9, 14, 15, 12, 13 };
static const int XO[8] = { 0, 1, 4, 5, 16, 17, 20, 21 };
static const int YO[8] = { 0, 2, 8, 10, 32, 34, 40, 42 };

static const uint8_t *s_srom; /* ROM de sprites */
static uint32_t s_srom_mask;
static const uint8_t *s_trom; /* ROM de tiles de fondo */
static uint32_t s_trom_mask;

/* Tile de sprite de 16x16 sin voltear: out[y*16+x] = pluma 0..15. */
static void decode_spr_tile(uint32_t tile, uint8_t *out)
{
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            int n = px_nibble[x];
            uint8_t b = s_srom[(tile * 128 + (uint32_t)y * 8 + (uint32_t)(n >> 1)) & s_srom_mask];
            out[y * 16 + x] = (n & 1) ? (b & 0x0F) : (b >> 4);
        }
}

/* Tile de fondo de 8x8 (4 planos, igual que k052109_dibujar), sin voltear. */
static void decode_bg_tile(uint32_t code, uint8_t *out)
{
    for (int r = 0; r < 8; r++) {
        uint32_t base = (code << 5) + (uint32_t)r * 4;
        for (int cx = 0; cx < 8; cx++) {
            int sh = 7 - cx;
            out[r * 8 + cx] = (uint8_t)((((s_trom[(base + 3) & s_trom_mask] >> sh) & 1) << 3) |
                                        (((s_trom[(base + 2) & s_trom_mask] >> sh) & 1) << 2) |
                                        (((s_trom[(base + 1) & s_trom_mask] >> sh) & 1) << 1) |
                                        ((s_trom[base & s_trom_mask] >> sh) & 1));
        }
    }
}

static void pal_rgb16(const uint8_t *pal, int color, uint8_t rgb[16][3])
{
    for (int i = 0; i < 16; i++) {
        int idx = (color * 16 + i) & 0x7FF;
        uint16_t w = (uint16_t)(pal[idx * 2] << 8 | pal[idx * 2 + 1]);
        int r = w & 0x1F, g = (w >> 5) & 0x1F, b = (w >> 10) & 0x1F;
        rgb[i][0] = (uint8_t)((r << 3) | (r >> 2));
        rgb[i][1] = (uint8_t)((g << 3) | (g >> 2));
        rgb[i][2] = (uint8_t)((b << 3) | (b >> 2));
    }
}

static void hex_colors(FILE *f, uint8_t rgb[16][3])
{
    fputc('[', f);
    for (int i = 0; i < 16; i++)
        fprintf(f, "%s\"%02X%02X%02X\"", i ? "," : "", rgb[i][0], rgb[i][1], rgb[i][2]);
    fputc(']', f);
}

/* ------------------------------------------------------------------ */
/* Volcado estático                                                      */
/* ------------------------------------------------------------------ */

static int dump_static_set(FILE *js, const char *name, int ntiles, int tpx, int cols, int per_sheet,
                           void (*dec)(uint32_t, uint8_t *))
{
    size_t tsz = (size_t)tpx * (size_t)tpx;
    uint8_t *pix = (uint8_t *)malloc((size_t)ntiles * tsz);
    uint8_t *empty = (uint8_t *)calloc((size_t)ntiles, 1);
    int *first = (int *)malloc((size_t)ntiles * sizeof(int));
    int hsize = 1 << 17;
    int *ht = (int *)malloc((size_t)hsize * sizeof(int));
    int sheet_w = cols * tpx, sheet_h = (per_sheet / cols) * tpx;
    uint8_t *sheet = (uint8_t *)malloc((size_t)sheet_w * (size_t)sheet_h);
    if (!pix || !empty || !first || !ht || !sheet) {
        fprintf(stderr, "sin memoria\n");
        return -1;
    }
    memset(ht, 0xFF, (size_t)hsize * sizeof(int));
    int n_empty = 0, n_unique = 0, n_dup = 0;
    int nsheets = ntiles / per_sheet;
    uint8_t plte[16 * 3];
    for (int i = 0; i < 16; i++)
        plte[i * 3] = plte[i * 3 + 1] = plte[i * 3 + 2] = (uint8_t)(i * 17);
    static const uint8_t trns[1] = { 0 };

    for (int c = 0; c < ntiles; c++) {
        uint8_t *p = pix + (size_t)c * tsz;
        dec((uint32_t)c, p);
        int any = 0;
        for (size_t i = 0; i < tsz; i++)
            if (p[i]) {
                any = 1;
                break;
            }
        first[c] = c;
        if (!any) {
            empty[c] = 1;
            n_empty++;
            continue;
        }
        uint64_t h = fnv64(p, tsz, 1469598103934665603ull);
        int slot = (int)((h >> 20) & (uint64_t)(hsize - 1));
        for (;;) {
            if (ht[slot] < 0) {
                ht[slot] = c;
                n_unique++;
                break;
            }
            if (!memcmp(pix + (size_t)ht[slot] * tsz, p, tsz)) {
                first[c] = ht[slot];
                n_dup++;
                break;
            }
            slot = (slot + 1) & (hsize - 1);
        }
    }

    fprintf(js, "{\"name\":\"%s\",\"tile_px\":%d,\"total_codes\":%d,\"cols\":%d,\"codes_per_sheet\":%d,", name, tpx,
            ntiles, cols, per_sheet);
    fprintf(js, "\"layout\":\"hoja = codigo / %d; x = (codigo %% %d) * %d; y = ((codigo %% %d) / %d) * %d\",", per_sheet,
            cols, tpx, per_sheet, cols, tpx);
    fprintf(js, "\"empty\":%d,\"unique\":%d,\"duplicates\":%d,\"sheets\":[", n_empty, n_unique, n_dup);
    int wrote = 0;
    for (int s = 0; s < nsheets; s++) {
        memset(sheet, 0, (size_t)sheet_w * (size_t)sheet_h);
        int cnt = 0;
        for (int k = 0; k < per_sheet; k++) {
            int c = s * per_sheet + k;
            if (empty[c] || first[c] != c)
                continue;
            cnt++;
            int tx = (k % cols) * tpx, ty = (k / cols) * tpx;
            for (int y = 0; y < tpx; y++)
                memcpy(sheet + (size_t)(ty + y) * (size_t)sheet_w + (size_t)tx, pix + (size_t)c * tsz + (size_t)y * (size_t)tpx,
                       (size_t)tpx);
        }
        if (!cnt)
            continue;
        char rel[128], path[1024];
        snprintf(rel, sizeof rel, "static/%s_sheet_%02d.png", name, s);
        out_path(path, sizeof path, rel);
        if (png_write(path, sheet_w, sheet_h, 3, sheet, plte, 16, trns, 1)) {
            fprintf(stderr, "no se pudo escribir %s\n", path);
            return -1;
        }
        fprintf(js, "%s{\"file\":\"%s\",\"first_code\":%d,\"unique\":%d}", wrote ? "," : "", rel, s * per_sheet, cnt);
        wrote++;
    }
    fprintf(js, "],\"duplicate_of\":[");
    int firstd = 1;
    for (int c = 0; c < ntiles; c++)
        if (!empty[c] && first[c] != c) {
            fprintf(js, "%s[%d,%d]", firstd ? "" : ",", c, first[c]);
            firstd = 0;
        }
    fprintf(js, "]}");
    printf("estatico %s: %d codigos, %d vacios, %d unicos, %d duplicados, %d hojas\n", name, ntiles, n_empty, n_unique,
           n_dup, wrote);
    free(pix);
    free(empty);
    free(first);
    free(ht);
    free(sheet);
    return 0;
}

static int run_static(void)
{
    char path[1024];
    make_dirs(s_out);
    snprintf(path, sizeof path, "%s/static", s_out);
    make_dirs(path);
    out_path(path, sizeof path, "static/manifest_static.json");
    FILE *js = fopen(path, "wb");
    if (!js) {
        fprintf(stderr, "no se pudo crear %s\n", path);
        return 1;
    }
    fprintf(js, "{\"format\":\"simpsons-sprites-static/1\",\"sets\":[");
    int r = dump_static_set(js, "sprites", 32768, 16, 64, 4096, decode_spr_tile);
    fprintf(js, ",");
    if (!r)
        r = dump_static_set(js, "bg", 32768, 8, 128, 16384, decode_bg_tile);
    fprintf(js, "]}\n");
    fclose(js);
    return r ? 1 : 0;
}

/* ------------------------------------------------------------------ */
/* Captura en vivo: sprites                                              */
/* ------------------------------------------------------------------ */

typedef struct Var {
    int color, shadow;
    uint8_t rgb[16][3];
    uint32_t draws, first;
} Var;

typedef struct Spr {
    uint16_t code;
    int wl, hl, w, h;
    int empty;
    uint16_t tiles[64];
    uint8_t *pix;
    int pw, ph;
    uint32_t first, last, frames, draws;
    uint32_t flipx, flipy, mirx, miry;
    int zxmin, zxmax, zymin, zymax;
    int shadowmask, has15;
    Var *vars;
    int nvars, dropped;
} Spr;

static Spr *s_spr;
static int s_nspr, s_capspr;
#define HT_BITS 18
static int32_t *s_ht;

typedef struct BgVar {
    int color, layers;
    uint8_t rgb[16][3];
} BgVar;

typedef struct Bg {
    int code, empty;
    uint8_t pix[64];
    uint32_t first, frames, lastany, last[3], lframes[3], flipy;
    BgVar vars[BGMAXVAR];
    int nvars, dropped;
} Bg;

static Bg *s_bg[32768];
static int s_live, s_bgcap;
static uint32_t s_frame;
static uint64_t s_total_draws;
static uint32_t s_empty_draws;

static int recip(int raw)
{
    if (!raw)
        return 0x800000;
    return (0x400000 + raw / 2) / raw;
}

static int spr_find(int code, int wl, int hl)
{
    uint32_t key = ((uint32_t)code << 4) | (uint32_t)(wl << 2) | (uint32_t)hl;
    uint32_t h = (key * 2654435761u) >> (32 - HT_BITS);
    for (;;) {
        int32_t i = s_ht[h];
        if (i < 0) {
            /* alta del objeto nuevo: se compone una vez, sin voltear */
            if (s_nspr == s_capspr) {
                s_capspr = s_capspr ? s_capspr * 2 : 1024;
                s_spr = (Spr *)realloc(s_spr, (size_t)s_capspr * sizeof(Spr));
                if (!s_spr) {
                    fprintf(stderr, "sin memoria\n");
                    exit(1);
                }
            }
            Spr *s = &s_spr[s_nspr];
            memset(s, 0, sizeof *s);
            s->code = (uint16_t)code;
            s->wl = wl;
            s->hl = hl;
            s->w = 1 << wl;
            s->h = 1 << hl;
            s->pw = s->w * 16;
            s->ph = s->h * 16;
            s->pix = (uint8_t *)calloc((size_t)s->pw * (size_t)s->ph, 1);
            s->zxmin = s->zymin = 1023;
            if (!s->pix) {
                fprintf(stderr, "sin memoria\n");
                exit(1);
            }
            int c = code & 0x3F, base = code & ~0x3F;
            int xa = (c & 1) + 2 * ((c >> 2) & 1) + 4 * ((c >> 4) & 1);
            int ya = ((c >> 1) & 1) + 2 * ((c >> 3) & 1) + 4 * ((c >> 5) & 1);
            int any = 0;
            for (int j = 0; j < s->h; j++)
                for (int i2 = 0; i2 < s->w; i2++) {
                    uint32_t tile = (uint32_t)(base + XO[(i2 + xa) & 7] + YO[(j + ya) & 7]) & 0x7FFF;
                    s->tiles[j * s->w + i2] = (uint16_t)tile;
                    uint8_t t[256];
                    decode_spr_tile(tile, t);
                    for (int y = 0; y < 16; y++)
                        for (int x = 0; x < 16; x++) {
                            uint8_t p = t[y * 16 + x];
                            s->pix[(size_t)(j * 16 + y) * (size_t)s->pw + (size_t)(i2 * 16 + x)] = p;
                            if (p)
                                any = 1;
                            if (p == 15)
                                s->has15 = 1;
                        }
                }
            s->empty = !any;
            s->first = s_frame;
            s_ht[h] = s_nspr;
            return s_nspr++;
        }
        if (s_spr[i].code == code && s_spr[i].wl == wl && s_spr[i].hl == hl)
            return i;
        h = (h + 1) & ((1u << HT_BITS) - 1);
    }
}

static void spr_add_var(Spr *s, int color, int shadow, const uint8_t *pal)
{
    uint8_t rgb[16][3];
    pal_rgb16(pal, color, rgb);
    for (int i = 0; i < s->nvars; i++) {
        Var *v = &s->vars[i];
        if (v->color == color && v->shadow == shadow && !memcmp(v->rgb, rgb, sizeof rgb)) {
            v->draws++;
            return;
        }
    }
    if (s->nvars >= MAXVAR) {
        s->dropped++;
        return;
    }
    if (!s->vars)
        s->vars = (Var *)calloc(MAXVAR, sizeof(Var));
    if (!s->vars) {
        fprintf(stderr, "sin memoria\n");
        exit(1);
    }
    Var *v = &s->vars[s->nvars++];
    v->color = color;
    v->shadow = shadow;
    memcpy(v->rgb, rgb, sizeof rgb);
    v->draws = 1;
    v->first = s_frame;
}

static void capture_sprites(const uint8_t *pal)
{
    const K053247 *k = &g_k053247;
    int colorbase = g_k053251.palidx[1];
    int offx = (int16_t)(k->regs[0] << 8 | k->regs[1]);
    int offy = (int16_t)(k->regs[2] << 8 | k->regs[3]);
    for (int n = 0; n < 256; n++) {
        const uint16_t *w = &k->objram[n * 8];
        if (!(w[0] & 0x8000))
            continue;
        /* misma lógica de posición, volteo y zoom que k053247_draw */
        int code = w[1], attr = w[6];
        int shadow = (attr >> 10) & 3;
        int color = (colorbase + (attr & 0x1F)) & 0x7F;
        int ox = w[3] & 0x3FF, oy = w[2] & 0x3FF;
        int zy = w[4] & 0x3FF, zx;
        int zoomy = recip(zy), zoomx;
        if (!(w[0] & 0x4000)) {
            zx = w[5] & 0x3FF;
            zoomx = recip(zx);
        } else {
            zx = zy;
            zoomx = zoomy;
        }
        int flipx = (w[0] & 0x1000) != 0, flipy = (w[0] & 0x2000) != 0;
        int mirrorx = (attr & 0x4000) != 0, mirrory = (attr & 0x8000) != 0;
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
        if (ox >= 640)
            ox -= 1024;
        if (oy >= 512)
            oy -= 1024;
        int wl = (w[0] >> 8) & 3, hl = (w[0] >> 10) & 3;
        int width = 1 << wl, height = 1 << hl;
        ox += k->dx;
        oy -= k->dy;
        ox -= (zoomx * width) >> 13;
        oy -= (zoomy * height) >> 13;
        long long pxw = ((long long)zoomx * width + 0x800) >> 12;
        long long pxh = ((long long)zoomy * height + 0x800) >> 12;
        if (pxw > 4096 || pxh > 4096)
            continue;
        /* solo lo que cae dentro del área visible */
        if (ox + pxw <= SCREEN_X0 || ox >= SCREEN_X0 + SCREEN_W || oy + pxh <= SCREEN_Y0 || oy >= SCREEN_Y0 + SCREEN_H)
            continue;

        int idx = spr_find(code, wl, hl);
        Spr *s = &s_spr[idx];
        if (s->empty) {
            s_empty_draws++;
            continue;
        }
        s_total_draws++;
        s->draws++;
        if (s->last != s_frame + 1) {
            s->last = s_frame + 1;
            s->frames++;
        }
        s->flipx += (uint32_t)flipx;
        s->flipy += (uint32_t)flipy;
        s->mirx += (uint32_t)mirrorx;
        s->miry += (uint32_t)mirrory;
        if (zx < s->zxmin) s->zxmin = zx;
        if (zx > s->zxmax) s->zxmax = zx;
        if (zy < s->zymin) s->zymin = zy;
        if (zy > s->zymax) s->zymax = zy;
        s->shadowmask |= 1 << shadow;
        spr_add_var(s, color, shadow != 0 && s->has15, pal);
    }
}

/* ------------------------------------------------------------------ */
/* Captura en vivo: fondo (K052109)                                      */
/* ------------------------------------------------------------------ */

/* Igual que el K052109 con la función de tiles de The Simpsons (chips.c). */
static void bg_tile_code(const K052109 *k, uint8_t attr, uint8_t code_lo, int *code, int *colsel, int *flipy)
{
    int slot = (attr >> 2) & 3;
    int nib = k->bankreg[slot];
    int color = attr;
    if (!(k->ram[0x1C00] & 0x40))
        color = (color & 0xF3) | ((nib & 3) << 2);
    int bank = nib >> 2;
    *flipy = (color & 0x02) && (k->ram[0x1E80] & 0x04);
    *code = code_lo | ((color & 0x3F) << 8) | (bank << 14);
    *colsel = (color & 0xC0) >> 6;
}

static void bg_note(int layer, int code, int colsel, int flipy, int colorbase, const uint8_t *pal)
{
    code &= 0x7FFF;
    Bg *b = s_bg[code];
    if (!b) {
        b = (Bg *)calloc(1, sizeof(Bg));
        if (!b) {
            fprintf(stderr, "sin memoria\n");
            exit(1);
        }
        b->code = code;
        decode_bg_tile((uint32_t)code, b->pix);
        int any = 0;
        for (int i = 0; i < 64; i++)
            if (b->pix[i])
                any = 1;
        b->empty = !any;
        b->first = s_frame;
        s_bg[code] = b;
    }
    if (b->empty)
        return;
    if (b->lastany != s_frame + 1) {
        b->lastany = s_frame + 1;
        b->frames++;
    }
    if (b->last[layer] != s_frame + 1) {
        b->last[layer] = s_frame + 1;
        b->lframes[layer]++;
        b->flipy += (uint32_t)flipy;
    }
    int color = (colorbase + colsel) & 0x7F;
    uint8_t rgb[16][3];
    pal_rgb16(pal, color, rgb);
    for (int i = 0; i < b->nvars; i++)
        if (b->vars[i].color == color && !memcmp(b->vars[i].rgb, rgb, sizeof rgb)) {
            b->vars[i].layers |= 1 << layer;
            return;
        }
    if (b->nvars >= BGMAXVAR) {
        b->dropped++;
        return;
    }
    BgVar *v = &b->vars[b->nvars++];
    v->color = color;
    v->layers = 1 << layer;
    memcpy(v->rgb, rgb, sizeof rgb);
}

/* Muestrea las tres capas como k052109_dibujar (misma geometría de scroll). */
static void capture_bg(const uint8_t *pal)
{
    const K052109 *k = &g_k052109;
    int flipscreen = k->ram[0x1E80] & 1;
    for (int layer = 0; layer < 3; layer++) {
        int dx = layer == 0 ? -96 : -90;
        int l = layer - 1;
        int colorbase = g_k053251.palidx[2 + layer];
        for (int sy = SCREEN_Y0; sy < SCREEN_Y0 + SCREEN_H; sy += 4) {
            int line = flipscreen ? (255 - sy) : sy;
            int xs = 0, ys_glob = 0;
            if (layer != 0) {
                xs = k->scroll.rowx[l][line & 255];
                ys_glob = k->scroll.globy[l];
            }
            for (int sx = SCREEN_X0; sx < SCREEN_X0 + SCREEN_W; sx += 4) {
                int px = flipscreen ? (320 - 1 - sx) : sx;
                int tx = (px - dx + xs) & 511;
                int ty;
                if (layer != 0 && k->scroll.mode_col[l]) {
                    int col = ((tx >> 3) - (k->scroll.mode_row[l] ? (xs >> 3) : (k->scroll.globx[l] >> 3))) & 63;
                    ty = (line + k->scroll.coly[l][col]) & 255;
                } else {
                    ty = (line + ys_glob) & 255;
                }
                int idx = (ty >> 3) * 64 + (tx >> 3);
                int code, colsel, flipy;
                bg_tile_code(k, k->ram[layer * 0x800 + idx], k->ram[0x2000 + layer * 0x800 + idx], &code, &colsel, &flipy);
                bg_note(layer, code, colsel, flipy, colorbase, pal);
            }
        }
    }
}

static void on_render(const uint8_t *pal)
{
    if (!s_live)
        return;
    capture_sprites(pal);
    if (s_bgcap && (s_frame % BG_EVERY) == 0)
        capture_bg(pal);
}

/* ------------------------------------------------------------------ */
/* Salida de la captura                                                   */
/* ------------------------------------------------------------------ */

static int spr_cmp(const void *a, const void *b)
{
    const Spr *x = &s_spr[*(const int *)a], *y = &s_spr[*(const int *)b];
    if (x->code != y->code)
        return x->code < y->code ? -1 : 1;
    if (x->wl != y->wl)
        return x->wl - y->wl;
    return x->hl - y->hl;
}

/* RGBA de un variante: pluma 0 transparente; pluma 15 con sombra = negro al 40%. */
static void make_rgba(const uint8_t *pix, int n, const Var *v, uint8_t *out)
{
    for (int i = 0; i < n; i++) {
        int p = pix[i];
        uint8_t *o = out + (size_t)i * 4;
        if (!p) {
            o[0] = o[1] = o[2] = o[3] = 0;
        } else if (p == 15 && v->shadow) {
            o[0] = o[1] = o[2] = 0;
            o[3] = 102;
        } else {
            o[0] = v->rgb[p][0];
            o[1] = v->rgb[p][1];
            o[2] = v->rgb[p][2];
            o[3] = 255;
        }
    }
}

static int write_live(int frames, int players, const char *state_path, int load_at)
{
    char path[1024], rel[256];
    int nfiles = 0;
    snprintf(path, sizeof path, "%s/sprites/rgba", s_out);
    make_dirs(path);
    snprintf(path, sizeof path, "%s/sprites/indexed", s_out);
    make_dirs(path);
    if (s_bgcap) {
        snprintf(path, sizeof path, "%s/bg/rgba", s_out);
        make_dirs(path);
        snprintf(path, sizeof path, "%s/bg/indexed", s_out);
        make_dirs(path);
    }
    out_path(path, sizeof path, "manifest.json");
    FILE *js = fopen(path, "wb");
    if (!js) {
        fprintf(stderr, "no se pudo crear %s\n", path);
        return 1;
    }

    int *order = (int *)malloc((size_t)(s_nspr ? s_nspr : 1) * sizeof(int));
    int ncand = 0;
    for (int i = 0; i < s_nspr; i++)
        if (!s_spr[i].empty)
            order[ncand++] = i;
    qsort(order, (size_t)ncand, sizeof(int), spr_cmp);

    /* duplicados por contenido de píxeles */
    int hsize = 1 << 17;
    int *dht = (int *)malloc((size_t)hsize * sizeof(int));
    int *dup = (int *)malloc((size_t)(ncand ? ncand : 1) * sizeof(int));
    memset(dht, 0xFF, (size_t)hsize * sizeof(int));
    int n_unique = 0, n_dup = 0, n_vars = 0;
    for (int o = 0; o < ncand; o++) {
        const Spr *s = &s_spr[order[o]];
        size_t sz = (size_t)s->pw * (size_t)s->ph;
        uint64_t h = fnv64(s->pix, sz, 1469598103934665603ull);
        h = (h ^ (uint64_t)(s->wl * 4 + s->hl)) * 1099511628211ull;
        int slot = (int)((h >> 20) & (uint64_t)(hsize - 1));
        dup[o] = -1;
        for (;;) {
            if (dht[slot] < 0) {
                dht[slot] = o;
                n_unique++;
                break;
            }
            const Spr *f = &s_spr[order[dht[slot]]];
            if (f->wl == s->wl && f->hl == s->hl && !memcmp(f->pix, s->pix, sz)) {
                dup[o] = dht[slot];
                n_dup++;
                break;
            }
            slot = (slot + 1) & (hsize - 1);
        }
    }

    fprintf(js, "{\n\"format\":\"simpsons-sprites/1\",\n");
    fprintf(js, "\"key_format\":\"spr_<codigo en 4 hex>_<ancho>x<alto>; ancho y alto en tiles de 16x16\",\n");
    fprintf(js, "\"bg_key_format\":\"bgt_<codigo en 4 hex>; tile de 8x8\",\n");
    fprintf(js, "\"capture\":{\"frames\":%d,\"players\":%d,\"state\":", frames, players);
    if (state_path)
        json_str(js, state_path);
    else
        fprintf(js, "null");
    fprintf(js, ",\"load_at\":%d,\"objects_drawn\":%llu,\"empty_objects_skipped\":%u},\n", state_path ? load_at : -1,
            (unsigned long long)s_total_draws, s_empty_draws);
    fprintf(js, "\"sprites\":[\n");
    for (int o = 0; o < ncand; o++) {
        Spr *s = &s_spr[order[o]];
        char key[64];
        snprintf(key, sizeof key, "spr_%04X_%dx%d", s->code, s->w, s->h);
        size_t npx = (size_t)s->pw * (size_t)s->ph;
        char irel[256], ipath[1024];
        irel[0] = 0;
        if (dup[o] < 0) {
            uint8_t plte[16 * 3], trns[1] = { 0 };
            const Var *v0 = &s->vars[0];
            for (int i = 0; i < 16; i++) {
                plte[i * 3] = v0->rgb[i][0];
                plte[i * 3 + 1] = v0->rgb[i][1];
                plte[i * 3 + 2] = v0->rgb[i][2];
            }
            snprintf(irel, sizeof irel, "sprites/indexed/%s.png", key);
            out_path(ipath, sizeof ipath, irel);
            if (png_write(ipath, s->pw, s->ph, 3, s->pix, plte, 16, trns, 1)) {
                fprintf(stderr, "no se pudo escribir %s\n", ipath);
                return 1;
            }
            nfiles++;
        }
        fprintf(js, "%s{\"key\":\"%s\",\"code\":%d,\"code_hex\":\"%04X\",\"tiles_w\":%d,\"tiles_h\":%d,\"px_w\":%d,\"px_h\":%d,",
                o ? ",\n" : "", key, s->code, s->code, s->w, s->h, s->pw, s->ph);
        fprintf(js, "\"tile_codes\":[");
        for (int i = 0; i < s->w * s->h; i++)
            fprintf(js, "%s%d", i ? "," : "", s->tiles[i]);
        fprintf(js, "],\"same_as\":");
        if (dup[o] >= 0) {
            const Spr *f = &s_spr[order[dup[o]]];
            fprintf(js, "\"spr_%04X_%dx%d\"", f->code, f->w, f->h);
        } else {
            fprintf(js, "null");
        }
        fprintf(js, ",\"indexed\":");
        if (dup[o] < 0)
            fprintf(js, "\"%s\"", irel);
        else
            fprintf(js, "null");
        fprintf(js, ",\"first_frame\":%u,\"frames_seen\":%u,\"draws\":%u,", s->first, s->frames, s->draws);
        fprintf(js, "\"flip_x\":%u,\"flip_y\":%u,\"mirror_x\":%u,\"mirror_y\":%u,", s->flipx, s->flipy, s->mirx, s->miry);
        fprintf(js, "\"zoom_raw\":{\"x\":[%d,%d],\"y\":[%d,%d],\"unity\":64},", s->zxmin, s->zxmax, s->zymin, s->zymax);
        fprintf(js, "\"has_pen15\":%s,\"shadow_modes_seen\":[", s->has15 ? "true" : "false");
        int fs = 1;
        for (int m = 0; m < 4; m++)
            if (s->shadowmask & (1 << m)) {
                fprintf(js, "%s%d", fs ? "" : ",", m);
                fs = 0;
            }
        fprintf(js, "],\"palettes_dropped\":%d,\"palettes\":[", s->dropped);
        uint8_t *rgba = dup[o] < 0 ? (uint8_t *)malloc(npx * 4) : NULL;
        for (int i = 0; i < s->nvars; i++) {
            const Var *v = &s->vars[i];
            char rrel[256], rpath[1024];
            rrel[0] = 0;
            if (dup[o] < 0 && rgba) {
                if (i == 0)
                    snprintf(rrel, sizeof rrel, "sprites/rgba/%s.png", key);
                else
                    snprintf(rrel, sizeof rrel, "sprites/rgba/%s_pal%02d.png", key, i);
                make_rgba(s->pix, (int)npx, v, rgba);
                out_path(rpath, sizeof rpath, rrel);
                if (png_write(rpath, s->pw, s->ph, 6, rgba, NULL, 0, NULL, 0)) {
                    fprintf(stderr, "no se pudo escribir %s\n", rpath);
                    return 1;
                }
                nfiles++;
            }
            n_vars++;
            fprintf(js, "%s{\"index\":%d,\"color\":%d,\"shadow\":%d,\"draws\":%u,\"first_frame\":%u,\"file\":", i ? "," : "", i,
                    v->color, v->shadow, v->draws, v->first);
            if (rrel[0])
                fprintf(js, "\"%s\"", rrel);
            else
                fprintf(js, "null");
            fprintf(js, ",\"colors\":");
            hex_colors(js, (uint8_t(*)[3])v->rgb);
            fprintf(js, "}");
        }
        free(rgba);
        fprintf(js, "]}");
    }
    fprintf(js, "\n],\n\"bg_tiles\":[\n");

    int n_bg = 0, n_bgvars = 0;
    if (s_bgcap) {
        int first = 1;
        for (int c = 0; c < 32768; c++) {
            Bg *b = s_bg[c];
            if (!b || b->empty || !b->nvars)
                continue;
            char key[32], irel[128], ipath[1024];
            snprintf(key, sizeof key, "bgt_%04X", c);
            uint8_t plte[16 * 3], trns[1] = { 0 };
            for (int i = 0; i < 16; i++) {
                plte[i * 3] = b->vars[0].rgb[i][0];
                plte[i * 3 + 1] = b->vars[0].rgb[i][1];
                plte[i * 3 + 2] = b->vars[0].rgb[i][2];
            }
            snprintf(irel, sizeof irel, "bg/indexed/%s.png", key);
            out_path(ipath, sizeof ipath, irel);
            png_write(ipath, 8, 8, 3, b->pix, plte, 16, trns, 1);
            nfiles++;
            fprintf(js, "%s{\"key\":\"%s\",\"code\":%d,\"px\":8,\"indexed\":\"%s\",\"first_frame\":%u,\"frames_seen\":%u,",
                    first ? "" : ",\n", key, c, irel, b->first, b->frames);
            fprintf(js, "\"frames_by_layer\":{\"fix\":%u,\"a\":%u,\"b\":%u},\"flip_y_frames\":%u,\"palettes_dropped\":%d,\"palettes\":[",
                    b->lframes[0], b->lframes[1], b->lframes[2], b->flipy, b->dropped);
            for (int i = 0; i < b->nvars; i++) {
                const BgVar *v = &b->vars[i];
                char rrel[128], rpath[1024];
                rrel[0] = 0;
                if (i == 0) {
                    uint8_t rgba[64 * 4];
                    Var tv;
                    memset(&tv, 0, sizeof tv);
                    memcpy(tv.rgb, v->rgb, sizeof tv.rgb);
                    make_rgba(b->pix, 64, &tv, rgba);
                    snprintf(rrel, sizeof rrel, "bg/rgba/%s.png", key);
                    out_path(rpath, sizeof rpath, rrel);
                    png_write(rpath, 8, 8, 6, rgba, NULL, 0, NULL, 0);
                    nfiles++;
                }
                n_bgvars++;
                fprintf(js, "%s{\"index\":%d,\"color\":%d,\"layers\":[", i ? "," : "", i, v->color);
                int fl = 1;
                static const char *ln[3] = { "fix", "a", "b" };
                for (int l = 0; l < 3; l++)
                    if (v->layers & (1 << l)) {
                        fprintf(js, "%s\"%s\"", fl ? "" : ",", ln[l]);
                        fl = 0;
                    }
                fprintf(js, "],\"file\":");
                if (rrel[0])
                    fprintf(js, "\"%s\"", rrel);
                else
                    fprintf(js, "null");
                fprintf(js, ",\"colors\":");
                hex_colors(js, (uint8_t(*)[3])v->rgb);
                fprintf(js, "}");
            }
            fprintf(js, "]}");
            first = 0;
            n_bg++;
        }
    }
    fprintf(js, "\n]\n}\n");
    fclose(js);
    (void)rel;
    printf("captura: %d objetos de sprite unicos (%d con imagen propia, %d repetidos por contenido), %d paletas, %llu dibujos\n",
           ncand, n_unique, n_dup, n_vars, (unsigned long long)s_total_draws);
    if (s_bgcap)
        printf("captura: %d tiles de fondo distintos, %d paletas\n", n_bg, n_bgvars);
    printf("captura: %d archivos PNG escritos en %s\n", nfiles, s_out);
    free(order);
    free(dht);
    free(dup);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Entradas automáticas (mismas que simpsons-cli --autoplay)             */
/* ------------------------------------------------------------------ */

static void gen_inputs(Inputs *in, int f, unsigned *rng, int players)
{
    memset(in, 0, sizeof *in);
    if (f > 300) {
        if ((f % 600) < 6)
            in->coin = (uint8_t)((1 << players) - 1);
        if ((f % 600) >= 30 && (f % 600) < 36)
            for (int p = 0; p < players; p++)
                in->player[p] |= IN_START;
        for (int p = 0; p < 4; p++) {
            if ((f % 8) == 0) {
                *rng = *rng * 1103515245u + 12345u;
                in->player[p] = (uint8_t)((in->player[p] & IN_START) | ((*rng >> 16) & 0x3F));
            }
        }
    }
}

static void usage(void)
{
    fprintf(stderr,
            "Uso: simpsons-sprites --rom-dir DIR --out DIR [--static] [--live]\n"
            "       [--frames N] [--players K] [--no-bg] [--state ARCHIVO --load-at N]\n"
            "  --static    vuelca todos los tiles de la ROM en hojas PNG\n"
            "  --live      juega sin ventana y guarda cada sprite distinto que se dibuja\n"
            "  --frames N  cuadros de la captura en vivo (3000 por omision)\n"
            "  --players K jugadores de la partida automatica, de 1 a 4 (2 por omision)\n"
            "  --no-bg     no captura los tiles de fondo\n"
            "  --state F   carga un estado guardado antes de capturar (con --load-at N)\n");
}

int main(int argc, char **argv)
{
    const char *romdir = NULL;
    const char *out = NULL, *state_path = NULL;
    int do_static = 0, do_live = 0, frames = 3000, players = 2, load_at = -1, bg = 1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--rom-dir") && i + 1 < argc) romdir = argv[++i];
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) out = argv[++i];
        else if (!strcmp(argv[i], "--static")) do_static = 1;
        else if (!strcmp(argv[i], "--live")) do_live = 1;
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--players") && i + 1 < argc) players = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--state") && i + 1 < argc) state_path = argv[++i];
        else if (!strcmp(argv[i], "--load-at") && i + 1 < argc) load_at = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--no-bg")) bg = 0;
        else {
            fprintf(stderr, "argumento desconocido o incompleto: %s\n", argv[i]);
            usage();
            return 2;
        }
    }
    if (!romdir || !out || (!do_static && !do_live)) {
        usage();
        return 2;
    }
    if (players < 1) players = 1;
    if (players > 4) players = 4;
    if (state_path && load_at < 0)
        load_at = 0;
    s_out = out;

    static Machine m;
    char err[512];
    g_m = &m;
    if (machine_load_roms(&m, romdir, err, sizeof err)) {
        fprintf(stderr, "error: %s\n", err);
        return 1;
    }
    s_srom = m.sprites;
    s_srom_mask = 0x3FFFFF;
    s_trom = m.tiles;
    s_trom_mask = 0xFFFFF;

    if (do_static && run_static())
        return 1;
    if (!do_live)
        return 0;

    int nb = kruntime_init(KMODE_RECOMP);
    printf("bloques recompilados: %d\n", nb);
    eeprom_init(&m.eeprom, m.eeprom_default);
    machine_reset(&m);
    s_ht = (int32_t *)malloc(sizeof(int32_t) << HT_BITS);
    if (!s_ht)
        return 1;
    memset(s_ht, 0xFF, sizeof(int32_t) << HT_BITS);
    s_bgcap = bg;
    s_live = 1;
    g_video_hook = on_render;

    unsigned rng = 12345;
    int ran = 0;
    for (int f = 0; f < frames; f++) {
        Inputs in;
        gen_inputs(&in, f, &rng, players);
        m.in = in;
        if (load_at >= 0 && f < load_at)
            continue; /* solo se avanza el generador de entradas */
        if (state_path && f == load_at) {
            int lr = state_load_file(&m, state_path);
            if (lr) {
                fprintf(stderr, "no se pudo cargar %s (%d)\n", state_path, lr);
                return 1;
            }
            kruntime_resync();
            printf("estado cargado en el cuadro %d\n", f);
        }
        s_frame = (uint32_t)f;
        machine_run_frame(&m);
        ran++;
        if (kruntime_error()) {
            fprintf(stderr, "cuadro %d: %s\n", f, kruntime_error());
            break;
        }
        if ((f % 500) == 499)
            printf("cuadro %d: %d objetos distintos\n", f + 1, s_nspr);
    }
    g_video_hook = NULL;
    s_live = 0;
    printf("cuadros ejecutados: %d\n", ran);
    return write_live(frames, players, state_path, load_at);
}
