/*
 * Vídeo de la placa konami-tmnt2 (ver kt2_video.h). Formatos y reglas de MAME: tmnt2.cpp (callbacks y mezcla), k052109.cpp,
 * k053244_k053245.cpp y k053251.cpp, escritos aquí de nuevo. El K052109 y el K053251 son los de nucleos/; el K053245, de aquí. Entre TMNT2 y Sunset Riders cambian el área visible (KT2_X0 y
 * KT2_ANCHO) y el tamaño de la región de sprites.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "k052109.h"
#include "k053251.h"
#include "kt2_load.h"
#include "kt2_video.h"

#define TOTAL_ANCHO 384
#define TOTAL_ALTO  264
/* La imagen visible empieza en la columna KT2_X0 (ver el kt2_juego.h de cada juego) y en la línea 16 del cuadro de la placa */
#define X0 KT2_X0
#define Y0 16
#define N_TILES     (KT2_TILES_TAM / 32u)        /* 1 MB / 32 bytes */
#define N_SPRITES   (KT2_SPRITES_TAM / 128u)     /* la región de MAME / 128 bytes */

#define SOMBRA     0x1000u  /* bits de la marca de sombra o resaltado en un píxel del búfer */
#define RESALTE    0x2000u
#define PEN_MASK   0x07FFu
#define OCUPADO    31       /* en el búfer de prioridad: ahí ya hay un sprite */
#define EN_SOMBRA  0x80u    /* y ahí, una sombra: no se oscurece dos veces */

/* Lo que el juego puso en los chips de vídeo */
typedef struct {
    u8  k[0x4000];              /* K052109 */
    u16 buf[0x400];             /* búfer de sprites */
    u8  r44[0x20];              /* registros del K053244 */
    u8  p51[0x20];              /* K053251 */
    u8  c200, c300;             /* 0x1C0200 y 0x1C0300 (dimmer) */
} Foto;

/* Y lo que cambió a media pantalla, con el haz en esa línea */
typedef struct {
    u16 linea;
    u16 i, v;
    u8  que;                    /* KT2_VE_* */
} Cambio;

struct Kt2Video {
    u8  *tiles;                 /* N_TILES x 64 píxeles de 4 bits (un píxel por byte) */
    u8  *rom_tiles;             /* la región de tiles tal como está en la ROM: la lee el K052109 */
    u8  *sprites;               /* N_SPRITES x 256 píxeles */
    Foto ini;                   /* al empezar el cuadro; el scroll sale siempre de aquí */
    Cambio *cambio;             /* los del cuadro, en orden */
    int n, caben;
    u8  pal[0x1000];            /* la del vblank: vale para toda la imagen */
    int valido;                 /* hay un cuadro entero */
    Foto f;                     /* al dibujar: `ini` con los cambios que ya se aplicaron */
    int f_activo, f_dim_v, f_dim_c, f_enable, f_sombra;   /* kt2_video_forzar (solo pruebas) */
    unsigned est_sombra, est_resalte, est_atenuado;   /* de la última imagen: píxeles en sombra, en resalte y con atenuado (para medir cobertura) */
    u16 pen[TOTAL_ANCHO * TOTAL_ALTO];
    u8  pri[TOTAL_ANCHO * TOTAL_ALTO];
};

Kt2Video *kt2_video_nuevo(void)
{
    return calloc(1, sizeof(Kt2Video));
}

void kt2_video_libre(Kt2Video *v)
{
    if (!v) return;
    free(v->tiles);
    free(v->rom_tiles);
    free(v->sprites);
    free(v->cambio);
    free(v);
}

/* Cuatro bytes de una fila: el primero es el plano de menos peso (planos 24, 16, 8 y 0 de MAME, el 24 el de más peso) y el píxel x
 * usa el bit 0x80 >> x de cada uno */
static u8 pixel4(const u8 *fila, int x)
{
    int s = 7 - x;
    return (u8)(((fila[3] >> s) & 1) << 3 | ((fila[2] >> s) & 1) << 2 | ((fila[1] >> s) & 1) << 1 | ((fila[0] >> s) & 1));
}

int kt2_video_cargar(Kt2Video *v, const char *carpeta, const char *set, char *err, size_t errn)
{
    int malo = 0;
    u8 *rt = malloc(KT2_TILES_TAM), *rs = malloc(KT2_SPRITES_TAM);
    u8 *tiles = malloc((size_t)N_TILES * 64), *sprites = malloc((size_t)N_SPRITES * 256);
    if (!rt || !rs || !tiles || !sprites) { snprintf(err, errn, "sin memoria"); malo = 1; }
    if (!malo) malo = kt2_cargar_graficos(carpeta, set, rt, rs, err, errn);
    if (!malo) {
        /* Tiles de 8x8: 32 bytes, 4 por fila */
        for (size_t t = 0; t < N_TILES; t++)
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    tiles[t * 64 + (size_t)y * 8 + (size_t)x] = pixel4(rt + t * 32 + (size_t)y * 4, x);
        /* Sprites de 16x16: 128 bytes; cuatro bloques de 8x8 en el orden izquierda-arriba, derecha-arriba, izquierda-abajo,
         * derecha-abajo (xoffs 8*32, yoffs 16*32 de MAME) */
        for (size_t c = 0; c < N_SPRITES; c++)
            for (int y = 0; y < 16; y++)
                for (int x = 0; x < 16; x++) {
                    size_t b = c * 128 + (y < 8 ? (size_t)y * 4 : 64 + (size_t)(y - 8) * 4) + (x < 8 ? 0 : 32);
                    sprites[c * 256 + (size_t)y * 16 + (size_t)x] = pixel4(rs + b, x & 7);
                }
        free(v->tiles);
        free(v->rom_tiles);
        free(v->sprites);
        v->tiles = tiles;
        v->rom_tiles = rt;
        v->sprites = sprites;
        tiles = sprites = rt = NULL;
    }
    free(rt); free(rs); free(tiles); free(sprites);
    return malo;
}

const u8 *kt2_video_tiles(const Kt2Video *v, size_t *n)
{
    if (n) *n = v->tiles ? (size_t)N_TILES * 64 : 0;
    return v->tiles;
}

const u8 *kt2_video_sprites(const Kt2Video *v, size_t *n)
{
    if (n) *n = v->sprites ? (size_t)N_SPRITES * 256 : 0;
    return v->sprites;
}

void kt2_video_inicio_cuadro(Kt2 *g)
{
    Kt2Video *v = g->video;
    Foto *f = &v->ini;
    v->n = 0;
    memcpy(f->k, g->k52109, sizeof f->k);
    memcpy(f->buf, g->k53245_buf, sizeof f->buf);
    memcpy(f->r44, g->k53244, sizeof f->r44);
    memset(f->p51, 0, sizeof f->p51);
    memcpy(f->p51, g->k53251, sizeof g->k53251);     /* TMNT2 solo tiene los 16 registros; el dibujo solo usa esos */
    f->c200 = g->reg_1c0200;
    f->c300 = g->reg_1c0300;
}

void kt2_video_vblank(Kt2 *g)
{
    memcpy(g->video->pal, g->pal, sizeof g->video->pal);
    g->video->valido = 1;
}

/* El acceso del 68000 empieza 4 ciclos antes de lo que ya cuenta g->cyc */
void kt2_video_cambio(Kt2 *g, int que, u32 i, u16 dato)
{
    Kt2Video *v = g->video;
    const int64_t t = (int64_t)(g->cyc - 4u - g->plan.inicio);
    if (t >= (int64_t)KT2_CICLOS_VBLANK) return;    /* la imagen ya acabó: lo recoge el cuadro siguiente */
    if (v->n == v->caben) {
        const int caben = v->caben ? 2 * v->caben : 1024;
        Cambio *mas = realloc(v->cambio, (size_t)caben * sizeof *mas);
        if (!mas) return;                           /* sin memoria: ese cambio no sale en esta imagen */
        v->cambio = mas;
        v->caben = caben;
    }
    v->cambio[v->n++] = (Cambio){ .linea = (u16)(t < 0 ? 0 : t / KT2_CICLOS_LINEA), .i = (u16)i, .v = dato, .que = (u8)que };
}

static void aplicar(Foto *f, const Cambio *c)
{
    switch (c->que) {
    case KT2_VE_TILES:   f->k[c->i] = (u8)c->v; break;
    case KT2_VE_SPRITES: f->buf[c->i] = c->v; break;
    case KT2_VE_K053244: f->r44[c->i] = (u8)c->v; break;
    case KT2_VE_K053251: f->p51[c->i] = (u8)c->v; break;
    case KT2_VE_1C0200:  f->c200 = (u8)c->v; break;
    case KT2_VE_1C0300:  f->c300 = (u8)c->v; break;
    }
}

/* En MAME solo los tiles hacen que se dibujen las líneas que el haz ya terminó; lo demás vale desde el último dibujo */
static int dibuja_antes(const Cambio *c) { return c->que == KT2_VE_TILES && (c->i & 0x1FFFu) < 0x1800u; }

/* Registro r del K053244: se guarda en el byte 2 * (r & ~1) + (r & 1) (A1 no está conectado; ver kt2_io.c) */
static int reg44(const Foto *f, int r) { return f->r44[2 * (r & ~1) + (r & 1)]; }

/* ---------- K052109: tiles (nucleos/k052109) ---------- */

/* El tile_callback de TMNT2 y Sunset Riders (tmnt2.cpp) */
static void kt2_tile(int capa, int banco, int color, uint8_t codigo_bajo, uint32_t *codigo, int *colsel)
{
    (void)capa;
    *codigo = (uint32_t)(codigo_bajo | ((color & 0x03) << 8) | ((color & 0x10) << 6) | ((color & 0x0C) << 9) | (banco << 13));
    *colsel = (color & 0xE0) >> 5;
}

/* Las líneas desde `y0` hasta `y1` (sin ella). El scroll es el del principio del cuadro */
static void dibujar_capa(Kt2Video *v, int y0, int y1, int capa, int base_color, u8 prioridad, unsigned *nimp)
{
    const Foto *f = &v->f;
    K052109Scroll scroll;
    u8 bancos[4];
    k052109_leer_scroll(v->ini.k, &scroll);
    k052109_leer_bancos(f->k, bancos);
    if (f->k[0x1E80] & 1 && nimp) (*nimp)++;                      /* imagen volteada: no se dibuja */
    if (capa > 0 && scroll.mode_row[capa - 1] && scroll.mode_col[capa - 1]) {
        if (nimp) (*nimp)++;                                       /* scroll por filas y columnas a la vez */
        scroll.mode_col[capa - 1] = 0;
    }
    const K052109Vista vista = { f->k, bancos, &scroll, v->rom_tiles, KT2_TILES_TAM - 1u, kt2_tile, 0, NULL };
    k052109_dibujar(&vista, capa, v->pen + X0, v->pri + X0, TOTAL_ANCHO, y0, y1, KT2_ANCHO, base_color, prioridad,
                    -X0, NULL, 0, 0);
}

/* ---------- K053245: sprites ---------- */

static void dibujar_sprites(Kt2Video *v, int y0, int y1, int base_color, const int layerpri[3], unsigned *nimp)
{
    const Foto *f = &v->f;
    int lista[128];
    for (int i = 0; i < 128; i++) lista[i] = -1;
    for (int o = 0; o < 0x400; o += 8) {
        int pc = f->buf[o];
        if (!(pc & 0x8000)) continue;
        pc &= 0x7F;
        if (o && pc == 0) continue;                                /* z_rejection = 0 */
        if (lista[pc] == -1) lista[pc] = o;
    }
    int flipx_pant = reg44(f, 5) & 1, flipy_pant = reg44(f, 5) & 2;
    int offx = (reg44(f, 0) << 8) | reg44(f, 1), offy = (reg44(f, 2) << 8) | reg44(f, 3);
    if ((flipx_pant || flipy_pant) && nimp) (*nimp)++;
    const u16 marca = (f->c200 >> 4) & 1 ? SOMBRA : RESALTE;        /* BIT(~dim_c, 4): 1 = resaltado, 0 = sombra */

    /* De adelante hacia atrás, como MAME: cada píxel de un sprite deja el lugar ocupado para los que siguen, también si lo tapa una
     * capa. La sombra no lo ocupa: si detrás viene otro sprite, su color la borra, salvo que también sea de los que dan sombra. */
    for (int pc = 127; pc >= 0; pc--) {
        int o = lista[pc];
        if (o < 0) continue;
        int code = f->buf[o + 1];
        code = (code & 0xFFE1) + ((code & 0x0010) >> 2) + ((code & 0x0008) << 1) + ((code & 0x0004) >> 1) +
               ((code & 0x0002) << 2);
        int color = f->buf[o + 6] & 0xFF;
        int pri = 0x20 | ((color & 0x60) >> 2);
        u32 pmask;
        if (pri <= layerpri[2]) pmask = 0;
        else if (pri <= layerpri[1]) pmask = 0xF0;
        else if (pri <= layerpri[0]) pmask = 0xF0 | 0xCC;
        else pmask = 0xF0 | 0xCC | 0xAA;
        pmask |= 1u << OCUPADO;
        color = base_color + (color & 0x1F);

        int size = (f->buf[o] & 0x0F00) >> 8, w = 1 << (size & 3), h = 1 << ((size >> 2) & 3);
        int zoomy = f->buf[o + 4], zoomx;
        if (zoomy > 0x2000) continue;
        zoomy = zoomy ? (0x400000 + zoomy / 2) / zoomy : 2 * 0x400000;
        if (!(f->buf[o] & 0x4000)) {
            zoomx = f->buf[o + 5];
            if (zoomx > 0x2000) continue;
            zoomx = zoomx ? (0x400000 + zoomx / 2) / zoomx : 2 * 0x400000;
        } else {
            zoomx = zoomy;
        }
        int ox = f->buf[o + 3] + offx, oy = f->buf[o + 2];
        ox -= 96;
        int flipx = (f->buf[o] & 0x1000) != 0, flipy = (f->buf[o] & 0x2000) != 0;
        int mirrorx = (f->buf[o + 6] & 0x0100) != 0, mirrory = (f->buf[o + 6] & 0x0200) != 0;
        int sombra = (f->buf[o + 6] & 0x0080) != 0;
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
                    if (py < y0 || py >= y1) continue;
                    /* con volteo se cuenta desde el otro extremo del destino, que con zoom no es lo mismo que 15 - srcy */
                    int srcy = ((fy ? zh - 1 - dy : dy) * stepy) >> 16;
                    for (int dxp = 0; dxp < zw; dxp++) {
                        int px = sx0 + dxp;
                        if (px < X0 || px >= X0 + KT2_ANCHO) continue;
                        int srcx = ((fx ? zw - 1 - dxp : dxp) * stepx) >> 16;
                        u8 p = src[srcy * 16 + srcx];
                        if (!p) continue;
                        size_t i = (size_t)py * TOTAL_ANCHO + (size_t)px;
                        const int libre = !((1u << (v->pri[i] & 0x1F)) & pmask);
                        if (!sombra || p != 15) {
                            if (libre) v->pen[i] = (u16)((color * 16 + p) | (sombra && v->pri[i] & EN_SOMBRA ? marca : 0));
                            v->pri[i] = OCUPADO;
                        } else if (libre && !(v->pri[i] & EN_SOMBRA)) {
                            v->pen[i] |= marca;
                            v->pri[i] |= EN_SOMBRA;
                        }
                    }
                }
            }
        }
    }
}

/* ---------- mezcla y salida ---------- */

static u8 limitar(float x) { int i = (int)x; return i < 0 ? 0 : i > 255 ? 255 : (u8)i; }   /* truncar, como rgb_t::clamp(int) de MAME */

static const int ci_capa[3] = { K053251_CI2, K053251_CI4, K053251_CI3 };

/* Los números de color de las líneas desde `y0` hasta `y1` (sin ella), con lo que hay en v->f */
static void dibujar_tramo(Kt2Video *v, int y0, int y1, unsigned *nimp)
{
    const Foto *f = &v->f;
    int base_capa[3], pri_capa[3], capa[3] = { 0, 1, 2 };
    int bg = k053251_base_de_color(f->p51, K053251_CI0), base_spr = k053251_base_de_color(f->p51, K053251_CI1);
    for (int i = 0; i < 3; i++) {
        base_capa[i] = k053251_base_de_color(f->p51, ci_capa[i]);
        pri_capa[i] = k053251_prioridad(f->p51, ci_capa[i]);
    }
    k053251_ordenar3(capa, pri_capa);

    for (int i = y0 * TOTAL_ANCHO; i < y1 * TOTAL_ANCHO; i++) { v->pen[i] = (u16)(16 * bg); v->pri[i] = 0; }
    static const u8 prio_dibujo[3] = { 1, 2, 4 };
    for (int i = 0; i < 3; i++) dibujar_capa(v, y0, y1, capa[i], base_capa[capa[i]], prio_dibujo[i], nimp);
    dibujar_sprites(v, y0, y1, base_spr, pri_capa, nimp);
}

/* Y sus colores, con la paleta y la atenuación del final del cuadro para toda la imagen */
static void colorear(Kt2Video *v, u8 *rgb)
{
    const Foto *f = &v->f;
    const int base_a = k053251_base_de_color(f->p51, ci_capa[1]), base_b = k053251_base_de_color(f->p51, ci_capa[2]);
    const int base_spr = k053251_base_de_color(f->p51, K053251_CI1);

    /* Atenuación (tmnt2.cpp: ssriders_state::screen_update): qué bloques de 256 pens se oscurecen y cuánto */
    int enable = k053251_prioridad(f->p51, 5), dimpal = 0;
    int dim_c = f->c200 & 0x18, dim_v = (f->c300 & 0x70) >> 4;
    if (enable != 0x3E) {
        dimpal |= 1 << ((base_a >> 4) & 7);
        if (!((enable >> 4) & 1)) {
            for (int i = 0; i < 2; i++) dimpal |= 1 << (((base_spr >> 4) | i) & 7);
            dimpal |= 1 << ((base_b >> 4) & 7);
        }
    }
    int factor = dim_v | ((~dim_c & 0x10) >> 1);
    /* Misma aritmética que MAME (dipalette.h, palette.cpp, tmnt2.cpp), para que los colores salgan idénticos: el factor de sombra es
     * un float (0,6f) y el de resaltado 1,0f / 0,6f; el brillo del atenuado se calcula en double con ese 0,6f y pasa a float; el
     * color final es clamp(int(float(color) * grupo * entrada)), o sea que trunca en vez de redondear. */
    const float f_sombra = 0.6f, f_resalte = 1.0f / 0.6f;
    const float brt = (float)(1.0 - (1.0 - (double)f_sombra) * factor / 8);
    float dim[8];
    for (int i = 0; i < 8; i++) dim[i] = ((dimpal >> i) & 1) ? brt : 1.0f;

    for (int y = 0; y < KT2_ALTO; y++)
        for (int x = 0; x < KT2_ANCHO; x++) {
            u16 px = v->pen[(size_t)(y + Y0) * TOTAL_ANCHO + (size_t)(x + X0)];
            int pen = px & PEN_MASK;
            unsigned w = (unsigned)((v->pal[2 * pen] << 8) | v->pal[2 * pen + 1]);
            int r5 = w & 31, g5 = (w >> 5) & 31, b5 = (w >> 10) & 31;
            float grupo = 1.0f;
            if (px & SOMBRA) { grupo = f_sombra; v->est_sombra++; }
            if (px & RESALTE) { grupo = f_resalte; v->est_resalte++; }
            if (dim[(pen >> 8) & 7] != 1.0f) v->est_atenuado++;
            float contraste = grupo * dim[(pen >> 8) & 7] * 1.0f;
            u8 *o = rgb + ((size_t)y * KT2_ANCHO + (size_t)x) * 3;
            o[0] = limitar((float)((r5 << 3) | (r5 >> 2)) * contraste);
            o[1] = limitar((float)((g5 << 3) | (g5 >> 2)) * contraste);
            o[2] = limitar((float)((b5 << 3) | (b5 >> 2)) * contraste);
        }
}

/* Lo que manda kt2_video_forzar, en lugar de lo que puso el juego */
static void forzar(const Kt2Video *v, Foto *f)
{
    f->c300 = (u8)((f->c300 & ~0x70) | (v->f_dim_v << 4));
    f->c200 = (u8)((f->c200 & ~0x18) | v->f_dim_c);
    f->p51[5] = (u8)v->f_enable;
    if (v->f_sombra)
        for (int o = 0; o < 0x400; o += 8) f->buf[o + 6] |= 0x0080;
}

int kt2_video_dibujar(Kt2Video *v, u8 *rgb, unsigned *nimp)
{
    if (!v->valido || !v->tiles) return 0;
    v->est_sombra = v->est_resalte = v->est_atenuado = 0;
    v->f = v->ini;
    int y0 = Y0;
    for (int i = 0; i <= v->n; i++) {
        const int y1 = i == v->n ? Y0 + KT2_ALTO : dibuja_antes(&v->cambio[i]) ? v->cambio[i].linea : 0;
        if (y1 > y0) {
            if (v->f_activo) forzar(v, &v->f);
            dibujar_tramo(v, y0, y1, nimp);
            y0 = y1;
        }
        if (i < v->n) aplicar(&v->f, &v->cambio[i]);
    }
    colorear(v, rgb);
    return 1;
}

void kt2_video_estadistica(const Kt2Video *v, unsigned *sombra, unsigned *resalte, unsigned *atenuado)
{
    *sombra = v->est_sombra;
    *resalte = v->est_resalte;
    *atenuado = v->est_atenuado;
}

void kt2_video_forzar(Kt2Video *v, int activo, int dim_v, int dim_c, int enable, int sombra)
{
    v->f_activo = activo;
    v->f_dim_v = dim_v & 7;
    v->f_dim_c = dim_c & 0x18;
    v->f_enable = enable & 0x3F;
    v->f_sombra = sombra;
}
