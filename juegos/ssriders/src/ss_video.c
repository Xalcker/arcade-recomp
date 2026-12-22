/*
 * Vídeo de Sunset Riders (ver ss_video.h). Formatos y reglas de MAME: tmnt2.cpp (callbacks y mezcla),
 * k052109.cpp, k053244_k053245.cpp y k053251.cpp, escritos aquí de nuevo.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sha1.h"
#include "ss_load.h"
#include "ss_video.h"

#define TOTAL_ANCHO 384
#define TOTAL_ALTO  264
#define X0 16               /* la imagen visible empieza en la columna 16 y en la línea 16 */
#define Y0 16
#define N_TILES     0x8000u /* 1 MB de ROM / 32 bytes */
#define N_SPRITES   0x4000u /* 2 MB de ROM / 128 bytes */

#define SOMBRA     0x1000u  /* bits de la marca de sombra o resaltado en un píxel del búfer */
#define RESALTE    0x2000u
#define PEN_MASK   0x07FFu

typedef struct { const char *nombre; size_t tam; uint32_t crc; const char *sha1; } Arch;

/* ROM_LOAD32_WORD de MAME: el primer archivo da las palabras 0 y 2 de cada 4 bytes, el segundo las 1 y 3 */
static const Arch rom_tiles[2] = {
    { "064e12.16k", 0x80000u,  0xe2bdc619u, "04449deb267b0beacfa33640b593eb16194aa0d9" },
    { "064e11.12k", 0x80000u,  0x2d8ca8b0u, "7c882f79c2402cf75979c681071007d76e4db9ae" },
};
static const Arch rom_sprites[2] = {
    { "064e09.7l",  0x100000u, 0x4160c372u, "0b36181e5ccd785c7fb89b9f41e458066a42c3b0" },
    { "064e07.3l",  0x100000u, 0x64dd673cu, "bea4d17a71dd21c635866ee69b4892dc9d0ab455" },
};

struct SsVideo {
    u8  *tiles;                 /* N_TILES x 64 píxeles de 4 bits (un píxel por byte) */
    u8  *sprites;               /* N_SPRITES x 256 píxeles */
    u8  k_ini[0x4000];          /* K052109 al empezar el cuadro (de aquí sale el scroll) */
    u8  k_vbl[0x4000];          /* K052109 al empezar el vblank */
    u8  pal[0x1000];
    u16 buf[0x400];             /* búfer de sprites */
    u8  r44[0x20];              /* registros del K053244 */
    u8  p51[0x20];              /* K053251 */
    u8  c200, c300;             /* 0x1C0200 y 0x1C0300 (dimmer) */
    int valido;
    int f_activo, f_dim_v, f_dim_c, f_enable, f_sombra;   /* ss_video_forzar (solo pruebas) */
    unsigned est_sombra, est_resalte, est_atenuado;   /* de la última imagen: píxeles en sombra, en resalte y con atenuado (para medir cobertura) */
    u16 pen[TOTAL_ANCHO * TOTAL_ALTO];
    u8  pri[TOTAL_ANCHO * TOTAL_ALTO];
};

SsVideo *ss_video_nuevo(void)
{
    return calloc(1, sizeof(SsVideo));
}

void ss_video_libre(SsVideo *v)
{
    if (!v) return;
    free(v->tiles);
    free(v->sprites);
    free(v);
}

static int leer_verificado(const char *carpeta, const Arch *a, u8 *buf, char *err, size_t errn)
{
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/%s", carpeta, a->nombre);
    FILE *f = fopen(ruta, "rb");
    if (!f) { snprintf(err, errn, "no se pudo abrir %s", ruta); return 1; }
    size_t n = fread(buf, 1, a->tam + 1, f);
    fclose(f);
    if (n != a->tam) {
        snprintf(err, errn, "%s: tamaño %lu, se esperaba %lu", a->nombre, (unsigned long)n, (unsigned long)a->tam);
        return 1;
    }
    uint32_t crc = ss_crc32(buf, a->tam);
    if (crc != a->crc) {
        snprintf(err, errn, "%s: CRC-32 %08lx, se esperaba %08lx", a->nombre, (unsigned long)crc, (unsigned long)a->crc);
        return 1;
    }
    char hex[41];
    sha1_hex(buf, a->tam, hex);
    if (strcmp(hex, a->sha1) != 0) {
        snprintf(err, errn, "%s: SHA-1 %s, se esperaba %s", a->nombre, hex, a->sha1);
        return 1;
    }
    return 0;
}

/* Une los dos archivos como ROM_LOAD32_WORD: la región tiene [A0 A1 B0 B1][A2 A3 B2 B3]... */
static u8 *region(const u8 *a, const u8 *b, size_t tam_archivo)
{
    u8 *r = malloc(tam_archivo * 2);
    if (!r) return NULL;
    for (size_t i = 0; i < tam_archivo / 2; i++) {
        r[4 * i + 0] = a[2 * i];
        r[4 * i + 1] = a[2 * i + 1];
        r[4 * i + 2] = b[2 * i];
        r[4 * i + 3] = b[2 * i + 1];
    }
    return r;
}

/* Cuatro bytes de una fila: el primero es el plano de menos peso (planos 24, 16, 8 y 0 de MAME, el 24 el de más
 * peso) y el píxel x usa el bit 0x80 >> x de cada uno */
static u8 pixel4(const u8 *fila, int x)
{
    int s = 7 - x;
    return (u8)(((fila[3] >> s) & 1) << 3 | ((fila[2] >> s) & 1) << 2 | ((fila[1] >> s) & 1) << 1 | ((fila[0] >> s) & 1));
}

int ss_video_cargar(SsVideo *v, const char *carpeta, char *err, size_t errn)
{
    int malo = 0;
    u8 *ta = malloc(rom_tiles[0].tam), *tb = malloc(rom_tiles[1].tam);
    u8 *sa = malloc(rom_sprites[0].tam), *sb = malloc(rom_sprites[1].tam);
    u8 *rt = NULL, *rs = NULL;
    if (!ta || !tb || !sa || !sb) { snprintf(err, errn, "sin memoria"); malo = 1; }
    if (!malo) malo = leer_verificado(carpeta, &rom_tiles[0], ta, err, errn) ||
                      leer_verificado(carpeta, &rom_tiles[1], tb, err, errn) ||
                      leer_verificado(carpeta, &rom_sprites[0], sa, err, errn) ||
                      leer_verificado(carpeta, &rom_sprites[1], sb, err, errn);
    if (!malo) {
        rt = region(ta, tb, rom_tiles[0].tam);
        rs = region(sa, sb, rom_sprites[0].tam);
        free(v->tiles);
        free(v->sprites);
        v->tiles = malloc((size_t)N_TILES * 64);
        v->sprites = malloc((size_t)N_SPRITES * 256);
        if (!rt || !rs || !v->tiles || !v->sprites) { snprintf(err, errn, "sin memoria"); malo = 1; }
    }
    if (!malo) {
        /* Tiles de 8x8: 32 bytes, 4 por fila */
        for (size_t t = 0; t < N_TILES; t++)
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    v->tiles[t * 64 + (size_t)y * 8 + (size_t)x] = pixel4(rt + t * 32 + (size_t)y * 4, x);
        /* Sprites de 16x16: 128 bytes; cuatro bloques de 8x8 en el orden izquierda-arriba, derecha-arriba,
         * izquierda-abajo, derecha-abajo (xoffs 8*32, yoffs 16*32 de MAME) */
        for (size_t c = 0; c < N_SPRITES; c++)
            for (int y = 0; y < 16; y++)
                for (int x = 0; x < 16; x++) {
                    size_t b = c * 128 + (y < 8 ? (size_t)y * 4 : 64 + (size_t)(y - 8) * 4) + (x < 8 ? 0 : 32);
                    v->sprites[c * 256 + (size_t)y * 16 + (size_t)x] = pixel4(rs + b, x & 7);
                }
    }
    free(ta); free(tb); free(sa); free(sb); free(rt); free(rs);
    return malo;
}

void ss_video_inicio_cuadro(Ss *g)
{
    memcpy(g->video->k_ini, g->k52109, sizeof g->video->k_ini);
}

void ss_video_vblank(Ss *g)
{
    SsVideo *v = g->video;
    memcpy(v->k_vbl, g->k52109, sizeof v->k_vbl);
    memcpy(v->pal, g->pal, sizeof v->pal);
    memcpy(v->buf, g->k53245_buf, sizeof v->buf);
    memcpy(v->r44, g->k53244, sizeof v->r44);
    memcpy(v->p51, g->k53251, sizeof v->p51);
    v->c200 = g->reg_1c0200;
    v->c300 = g->reg_1c0300;
    if (v->f_activo) {
        v->c300 = (u8)((v->c300 & ~0x70) | (v->f_dim_v << 4));
        v->c200 = (u8)((v->c200 & ~0x18) | v->f_dim_c);
        v->p51[5] = (u8)v->f_enable;
        if (v->f_sombra)
            for (int o = 0; o < 0x400; o += 8) v->buf[o + 6] |= 0x0080;
    }
    v->valido = 1;
}

/* ---------- K053251: bases de color y prioridades ---------- */

enum { CI0, CI1, CI2, CI3, CI4 };

static int ci_color(const SsVideo *v, int ci)
{
    int r9 = v->p51[9] & 0x3F, r10 = v->p51[10] & 0x3F;
    switch (ci) {
    case CI0: return 32 * (r9 & 3);
    case CI1: return 32 * ((r9 >> 2) & 3);
    case CI2: return 32 * ((r9 >> 4) & 3);
    case CI3: return 16 * (r10 & 7);
    default:  return 16 * ((r10 >> 3) & 7);
    }
}

static int ci_pri(const SsVideo *v, int ci) { return v->p51[ci & 15] & 0x3F; }

/* Registro r del K053244: se guarda en el byte 2 * (r & ~1) + (r & 1) (A1 no está conectado; ver ss_io.c) */
static int reg44(const SsVideo *v, int r) { return v->r44[2 * (r & ~1) + (r & 1)]; }

/* ---------- K052109: tiles ---------- */

typedef struct {
    u32 codigo;
    int color;      /* número de color de 16 pens, ya con la base del K053251 */
    int flipy;
} Tile;

static Tile info_tile(const SsVideo *v, int capa, int idx, int base_color)
{
    static const int cram[3] = { 0x0000, 0x0800, 0x1000 }, vram[3] = { 0x2000, 0x2800, 0x3000 };
    const u8 *k = v->k_vbl;
    int orig = k[cram[capa] + idx];
    int banco = k[0x1D80 + (((orig & 0x0C) >> 2) >= 2 ? 0x180 : 0)];            /* 0x1D80 (bancos 0, 1) o 0x1F00 (2, 3) */
    int b = ((orig & 0x0C) >> 2);
    int nib = (b & 1) ? (banco >> 4) & 15 : banco & 15;
    int color = orig;
    if (!(k[0x1C00] & 0x40)) color = (color & 0xF3) | ((nib & 3) << 2);
    int bank = nib >> 2;
    Tile t;
    t.flipy = (color & 2) && (k[0x1E80] & 4);
    t.codigo = (u32)k[vram[capa] + idx];
    t.codigo |= (u32)(((color & 0x03) << 8) | ((color & 0x10) << 6) | ((color & 0x0C) << 9) | (bank << 13));
    t.codigo &= N_TILES - 1;
    t.color = base_color + ((color & 0xE0) >> 5);
    return t;
}

static void dibujar_capa(SsVideo *v, int capa, int base_color, u8 prioridad, unsigned *nimp)
{
    const u8 *ini = v->k_ini;
    if (v->k_vbl[0x1E80] & 1 && nimp) (*nimp)++;                  /* imagen volteada: no se dibuja */
    int rows = 1, cols = 1, mixto = 0;
    const u8 *sxr = NULL, *syr = NULL;
    int dx = -96;
    if (capa > 0) {
        int tm = capa - 1, ctrl = (ini[0x1C80] >> (tm * 3)) & 7, mask = tm ? 0x2000 : 0;
        static const int filas[4] = { 1, 1, 32, 256 };
        rows = filas[ctrl & 3];
        cols = (ctrl & 4) ? 64 : 1;
        sxr = ini + (0x1A00 | mask);
        syr = ini + (0x1800 | mask);
        dx = -90;
        mixto = rows > 1 && cols > 1;
        if (mixto && nimp) (*nimp)++;                              /* scroll por filas y columnas a la vez */
    }
    int xs = 0, ys = 0;
    if (capa > 0) { xs = sxr[0] + 256 * sxr[1]; ys = syr[12]; }
    for (int sy = Y0; sy < Y0 + SS_ALTO; sy++) {
        int xl = xs;
        if (capa > 0 && rows > 1) {
            int off = (sy & 255) & (rows == 256 ? 0xFF : 0xF8);
            xl = sxr[2 * off] + 256 * sxr[2 * off + 1];
        }
        for (int sx = X0; sx < X0 + SS_ANCHO; sx++) {
            int mx = (sx - dx + xl) & 511, yl = ys;
            if (capa > 0 && cols > 1 && !mixto) yl = syr[((mx >> 3) - (xs >> 3)) & 63];
            int my = (sy + yl) & 255;
            Tile t = info_tile(v, capa, (my >> 3) * 64 + (mx >> 3), base_color);
            int py = my & 7;
            if (t.flipy) py = 7 - py;
            u8 p = v->tiles[(size_t)t.codigo * 64 + (size_t)py * 8 + (size_t)(mx & 7)];
            if (!p) continue;
            size_t i = (size_t)sy * TOTAL_ANCHO + (size_t)sx;
            v->pen[i] = (u16)(t.color * 16 + p);
            v->pri[i] = prioridad;
        }
    }
}

/* ---------- K053245: sprites ---------- */

static void dibujar_sprites(SsVideo *v, int base_color, const int layerpri[3], unsigned *nimp)
{
    int lista[128];
    for (int i = 0; i < 128; i++) lista[i] = -1;
    for (int o = 0; o < 0x400; o += 8) {
        int pc = v->buf[o];
        if (!(pc & 0x8000)) continue;
        pc &= 0x7F;
        if (o && pc == 0) continue;                                /* z_rejection = 0 en ssriders */
        if (lista[pc] == -1) lista[pc] = o;
    }
    int flipx_pant = reg44(v, 5) & 1, flipy_pant = reg44(v, 5) & 2;
    int offx = (reg44(v, 0) << 8) | reg44(v, 1), offy = (reg44(v, 2) << 8) | reg44(v, 3);
    if ((flipx_pant || flipy_pant) && nimp) (*nimp)++;
    int modo_resalte = !((v->c200 >> 4) & 1);                       /* BIT(~dim_c, 4): 1 = resaltado, 0 = sombra */

    /* Orden de dibujo: de la prioridad de hardware más baja a la más alta, así que gana la más alta. Con las
     * prioridades que reparte la protección (ss_prot_wr) es lo que da la imagen idéntica a la de MAME 0.289 en el
     * nivel 1; el bucle de k053244_k053245.cpp que descargué recorre al revés (127 a 0) y no he averiguado por qué
     * la imagen de MAME no sale así. */
    for (int pc = 0; pc < 128; pc++) {
        int o = lista[pc];
        if (o < 0) continue;
        int code = v->buf[o + 1];
        code = (code & 0xFFE1) + ((code & 0x0010) >> 2) + ((code & 0x0008) << 1) + ((code & 0x0004) >> 1) +
               ((code & 0x0002) << 2);
        int color = v->buf[o + 6] & 0xFF;
        int pri = 0x20 | ((color & 0x60) >> 2);
        u32 pmask;
        if (pri <= layerpri[2]) pmask = 0;
        else if (pri <= layerpri[1]) pmask = 0xF0;
        else if (pri <= layerpri[0]) pmask = 0xF0 | 0xCC;
        else pmask = 0xF0 | 0xCC | 0xAA;
        color = base_color + (color & 0x1F);

        int size = (v->buf[o] & 0x0F00) >> 8, w = 1 << (size & 3), h = 1 << ((size >> 2) & 3);
        int zoomy = v->buf[o + 4], zoomx;
        if (zoomy > 0x2000) continue;
        zoomy = zoomy ? (0x400000 + zoomy / 2) / zoomy : 2 * 0x400000;
        if (!(v->buf[o] & 0x4000)) {
            zoomx = v->buf[o + 5];
            if (zoomx > 0x2000) continue;
            zoomx = zoomx ? (0x400000 + zoomx / 2) / zoomx : 2 * 0x400000;
        } else {
            zoomx = zoomy;
        }
        int ox = v->buf[o + 3] + offx, oy = v->buf[o + 2];
        ox -= 96;
        int flipx = (v->buf[o] & 0x1000) != 0, flipy = (v->buf[o] & 0x2000) != 0;
        int mirrorx = (v->buf[o + 6] & 0x0100) != 0, mirrory = (v->buf[o + 6] & 0x0200) != 0;
        int sombra = (v->buf[o + 6] & 0x0080) != 0;
        if (mirrorx) flipx = 0;
        if (flipx_pant) { ox = 320 - ox; if (!mirrorx) flipx = !flipx; }
        if (flipy_pant) { oy = -oy; if (!mirrory) flipy = !flipy; }
        ox = (ox + 0x5D) & 0x3FF;
        if (ox >= 768) ox -= 1024;
        oy = (-(oy + offy + 0x07)) & 0x3FF;
        if (oy >= 640) oy -= 1024;
        ox -= (zoomx * w) >> 13;
        oy -= (zoomy * h) >> 13;

        for (int y = 0; y < h; y++) {
            int sy0 = oy + ((zoomy * y + (1 << 11)) >> 12);
            int zh = (oy + ((zoomy * (y + 1) + (1 << 11)) >> 12)) - sy0;
            for (int x = 0; x < w; x++) {
                int sx0 = ox + ((zoomx * x + (1 << 11)) >> 12);
                int zw = (ox + ((zoomx * (x + 1) + (1 << 11)) >> 12)) - sx0;
                int c = code, fx, fy;
                if (mirrorx) {
                    if ((flipx == 0) ^ (2 * x < w)) { c += w - x - 1; fx = 1; } else { c += x; fx = 0; }
                } else {
                    c += flipx ? w - 1 - x : x;
                    fx = flipx;
                }
                if (mirrory) {
                    if ((flipy == 0) ^ (2 * y >= h)) { c += 8 * (h - y - 1); fy = 1; } else { c += 8 * y; fy = 0; }
                } else {
                    c += flipy ? 8 * (h - 1 - y) : 8 * y;
                    fy = flipy;
                }
                c = (c & 0x3F) | (code & ~0x3F);
                const u8 *src = v->sprites + (size_t)(c & (int)(N_SPRITES - 1)) * 256;
                if (zw <= 0 || zh <= 0) continue;
                int stepx = (16 << 16) / zw, stepy = (16 << 16) / zh;
                for (int dy = 0; dy < zh; dy++) {
                    int py = sy0 + dy;
                    if (py < Y0 || py >= Y0 + SS_ALTO) continue;
                    int srcy = (dy * stepy) >> 16;
                    if (fy) srcy = 15 - srcy;
                    for (int dxp = 0; dxp < zw; dxp++) {
                        int px = sx0 + dxp;
                        if (px < X0 || px >= X0 + SS_ANCHO) continue;
                        int srcx = (dxp * stepx) >> 16;
                        if (fx) srcx = 15 - srcx;
                        u8 p = src[srcy * 16 + srcx];
                        if (!p) continue;
                        size_t i = (size_t)py * TOTAL_ANCHO + (size_t)px;
                        if (((1u << v->pri[i]) & pmask) != 0) continue;
                        if (sombra && p == 15) {
                            v->pen[i] = (u16)((v->pen[i] & PEN_MASK) | (modo_resalte ? RESALTE : SOMBRA));
                        } else {
                            v->pen[i] = (u16)(color * 16 + p);
                            v->pri[i] = 31;
                        }
                    }
                }
            }
        }
    }
}

/* ---------- mezcla y salida ---------- */

static u8 limitar(float x) { int i = (int)x; return i < 0 ? 0 : i > 255 ? 255 : (u8)i; }   /* truncar, como rgb_t::clamp(int) de MAME */

int ss_video_dibujar(const SsVideo *cv, u8 *rgb, unsigned *nimp)
{
    SsVideo *v = (SsVideo *)cv;                 /* el dibujo usa los búferes internos del propio renderizador */
    if (!v->valido || !v->tiles) return 0;

    static const int ci_capa[3] = { CI2, CI4, CI3 };
    int base_capa[3], pri_capa[3], capa[3] = { 0, 1, 2 };
    int bg = ci_color(v, CI0), base_spr = ci_color(v, CI1);
    for (int i = 0; i < 3; i++) {
        base_capa[i] = ci_color(v, ci_capa[i]);
        pri_capa[i] = ci_pri(v, ci_capa[i]);
    }
    /* konami_sortlayers3: el orden de las comparaciones es (0,1), (0,2), (1,2); intercambia si pri[A] < pri[B] */
    static const int par[3][2] = { { 0, 1 }, { 0, 2 }, { 1, 2 } };
    for (int k = 0; k < 3; k++) {
        int a = par[k][0], b = par[k][1];
        if (pri_capa[a] < pri_capa[b]) {
            int t = pri_capa[a]; pri_capa[a] = pri_capa[b]; pri_capa[b] = t;
            t = capa[a]; capa[a] = capa[b]; capa[b] = t;
        }
    }

    for (size_t i = 0; i < (size_t)TOTAL_ANCHO * TOTAL_ALTO; i++) { v->pen[i] = (u16)(16 * bg); v->pri[i] = 0; }
    static const u8 prio_dibujo[3] = { 1, 2, 4 };
    for (int i = 0; i < 3; i++) dibujar_capa(v, capa[i], base_capa[capa[i]], prio_dibujo[i], nimp);
    dibujar_sprites(v, base_spr, pri_capa, nimp);

    /* Atenuación (tmnt2.cpp: ssriders_state::screen_update): qué bloques de 256 pens se oscurecen y cuánto */
    int enable = ci_pri(v, 5), dimpal = 0;
    int dim_c = v->c200 & 0x18, dim_v = (v->c300 & 0x70) >> 4;
    if (enable != 0x3E) {
        dimpal |= 1 << ((base_capa[1] >> 4) & 7);
        if (!((enable >> 4) & 1)) {
            for (int i = 0; i < 2; i++) dimpal |= 1 << (((base_spr >> 4) | i) & 7);
            dimpal |= 1 << ((base_capa[2] >> 4) & 7);
        }
    }
    int factor = dim_v | ((~dim_c & 0x10) >> 1);
    /* Misma aritmética que MAME (dipalette.h, palette.cpp, tmnt2.cpp), para que los colores salgan idénticos:
     * PALETTE_DEFAULT_SHADOW_FACTOR es un float (0,6f) y el de resaltado 1,0f / 0,6f; el brillo del atenuado se calcula
     * en double con ese 0,6f y pasa a float; el color final es clamp(int(float(color) * grupo * entrada)), o sea que
     * trunca en vez de redondear. */
    const float f_sombra = 0.6f, f_resalte = 1.0f / 0.6f;
    const float brt = (float)(1.0 - (1.0 - (double)f_sombra) * factor / 8);
    float dim[8];
    v->est_sombra = v->est_resalte = v->est_atenuado = 0;
    for (int i = 0; i < 8; i++) dim[i] = ((dimpal >> i) & 1) ? brt : 1.0f;

    for (int y = 0; y < SS_ALTO; y++)
        for (int x = 0; x < SS_ANCHO; x++) {
            u16 px = v->pen[(size_t)(y + Y0) * TOTAL_ANCHO + (size_t)(x + X0)];
            int pen = px & PEN_MASK;
            unsigned w = (unsigned)((v->pal[2 * pen] << 8) | v->pal[2 * pen + 1]);
            int r5 = w & 31, g5 = (w >> 5) & 31, b5 = (w >> 10) & 31;
            float grupo = 1.0f;
            if (px & SOMBRA) { grupo = f_sombra; v->est_sombra++; }
            if (px & RESALTE) { grupo = f_resalte; v->est_resalte++; }
            if (dim[(pen >> 8) & 7] != 1.0f) v->est_atenuado++;
            float contraste = grupo * dim[(pen >> 8) & 7] * 1.0f;
            u8 *o = rgb + ((size_t)y * SS_ANCHO + (size_t)x) * 3;
            o[0] = limitar((float)((r5 << 3) | (r5 >> 2)) * contraste);
            o[1] = limitar((float)((g5 << 3) | (g5 >> 2)) * contraste);
            o[2] = limitar((float)((b5 << 3) | (b5 >> 2)) * contraste);
        }
    return 1;
}

void ss_video_estadistica(const SsVideo *v, unsigned *sombra, unsigned *resalte, unsigned *atenuado)
{
    *sombra = v->est_sombra;
    *resalte = v->est_resalte;
    *atenuado = v->est_atenuado;
}

void ss_video_forzar(SsVideo *v, int activo, int dim_v, int dim_c, int enable, int sombra)
{
    v->f_activo = activo;
    v->f_dim_v = dim_v & 7;
    v->f_dim_c = dim_c & 0x18;
    v->f_enable = enable & 0x3F;
    v->f_sombra = sombra;
}
