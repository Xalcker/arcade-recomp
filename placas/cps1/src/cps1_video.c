// license:BSD-3-Clause
// copyright-holders:Paul Leaman
/*
 * El dibujo de CPS1 (cps1_video.h). Port a C de lo que necesitan estos juegos de cps1_v.cpp de MAME 0.289 (tablas del CPS-B
 * y de los mapeadores, capas, sprites, paleta y las particularidades de los piratas); la forma de dibujar parte de
 * runtime/video.c de Xalcker/SF2Recomp (mismo titular), sin sus modos anchos. Ver la ficha de cada juego (Procedencia).
 *
 * BSD 3-Clause License. Copyright (c) Paul Leaman (el titular que anota el encabezado de cps1_v.cpp). All rights reserved.
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
 * following conditions are met: (1) redistributions of source code must retain the above copyright notice, this list of
 * conditions and the following disclaimer; (2) redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided
 * with the distribution; (3) neither the name of the copyright holder nor the names of its contributors may be used
 * to endorse or promote products derived from this software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include <stdlib.h>
#include <string.h>

#include "cps1_video.h"

#define FONDO 0xBFF             /* la imagen se rellena con el último color de la paleta */

/* --- El CPS-B de cada tirada (CPS_B_* de cps1_v.cpp): desplazamientos en bytes desde el principio del CPS-B --- */

struct Cps1CpsB {
    u8  capas_ctl;              /* control de capas: qué capa se dibuja en cada lugar y cuáles están encendidas */
    u8  prioridad[4];           /* por grupo de tile: los pens que quedan delante de los sprites */
    u8  paleta_ctl;             /* qué páginas de la paleta se copian */
    u16 encendida[3];           /* bits del control de capas que encienden SCROLL1, SCROLL2 y SCROLL3 */
};

static const struct Cps1CpsB
    B01 = { 0x26, { 0x28, 0x2A, 0x2C, 0x2E }, 0x30, { 0x02, 0x04, 0x08 } },
    B02 = { 0x2C, { 0x2A, 0x28, 0x26, 0x24 }, 0x22, { 0x02, 0x04, 0x08 } },
    B03 = { 0x30, { 0x2E, 0x2C, 0x2A, 0x28 }, 0x26, { 0x20, 0x10, 0x08 } },
    B04 = { 0x2E, { 0x26, 0x30, 0x28, 0x32 }, 0x2A, { 0x02, 0x04, 0x08 } },
    B05 = { 0x28, { 0x2A, 0x2C, 0x2E, 0x30 }, 0x32, { 0x02, 0x08, 0x20 } },
    B11 ={ 0x26, { 0x28, 0x2A, 0x2C, 0x2E }, 0x30, { 0x08, 0x10, 0x20 } },
    B12 = { 0x2C, { 0x2A, 0x28, 0x26, 0x24 }, 0x22, { 0x02, 0x04, 0x08 } },
    B13 = { 0x22, { 0x24, 0x26, 0x28, 0x2A }, 0x2C, { 0x20, 0x02, 0x04 } },
    B14 = { 0x12, { 0x14, 0x16, 0x18, 0x1A }, 0x1C, { 0x08, 0x20, 0x10 } },
    B15 = { 0x02, { 0x04, 0x06, 0x08, 0x0A }, 0x0C, { 0x04, 0x02, 0x20 } },
    B17 = { 0x14, { 0x12, 0x10, 0x0E, 0x0C }, 0x0A, { 0x08, 0x14, 0x02 } },
    B18 = { 0x1C, { 0x1A, 0x18, 0x16, 0x14 }, 0x12, { 0x10, 0x08, 0x02 } },
    B21 = { 0x26, { 0x28, 0x2A, 0x2C, 0x2E }, 0x30, { 0x02, 0x04, 0x08 } },
    HACK1 = { 0x14, { 0x12, 0x10, 0x0E, 0x0C }, 0x0A, { 0x0E, 0x0E, 0x0E } };

/* --- Mapeadores de la placa B (mapper_* de cps1_v.cpp) ---
 * Un código de tile se pasa a unidades de 8x8 (los de 16x16 valen 2 y los de 32x32, 8), se busca el rango de su tipo y se
 * lleva a la posición de su banco en la ROM; fuera de todos los rangos, el tile es transparente */

enum { SPR = 1, S1 = 2, S2 = 4, S3 = 8, TODOS = SPR | S1 | S2 | S3 };

typedef struct { u8 tipos; u32 ini, fin; u8 banco; } Rango;

struct Cps1Mapa {
    u32 bancos[4];              /* tamaños en unidades de 8x8 */
    int n;
    Rango r[6];
};

/* STF29 (sf2) y S9263B (sf2ce y sf2hf): dos PAL distintas con los mismos rangos */
static const struct Cps1Mapa MAPA_STF29 = {
    { 0x8000, 0x8000, 0x8000, 0 }, 6,
    { { SPR, 0x00000, 0x07FFF, 0 }, { SPR, 0x08000, 0x0FFFF, 1 }, { SPR, 0x10000, 0x11FFF, 2 },
      { S3, 0x02000, 0x03FFF, 2 }, { S1, 0x04000, 0x04FFF, 2 }, { S2, 0x05000, 0x07FFF, 2 } }
};
static const struct Cps1Mapa MAPA_SFZ63B = {
    { 0x8000, 0x8000, 0x8000, 0x8000 }, 4,
    { { TODOS, 0x00000, 0x07FFF, 0 }, { TODOS, 0x08000, 0x0FFFF, 1 }, { TODOS, 0x10000, 0x17FFF, 2 },
      { TODOS, 0x18000, 0x1FFFF, 3 } }
};
/* S224B y S222B (ffight y sus clones): los mismos rangos, en un banco de 0x8000 o en dos de 0x4000 */
static const struct Cps1Mapa MAPA_S224B = {
    { 0x8000, 0, 0, 0 }, 4,
    { { SPR, 0x00000, 0x043FF, 0 }, { S1, 0x04400, 0x04BFF, 0 }, { S3, 0x04C00, 0x05FFF, 0 }, { S2, 0x06000, 0x07FFF, 0 } }
};
static const struct Cps1Mapa MAPA_S222B = {
    { 0x4000, 0x4000, 0, 0 }, 5,
    { { SPR, 0x00000, 0x03FFF, 0 }, { SPR, 0x04000, 0x043FF, 1 }, { S1, 0x04400, 0x04BFF, 1 }, { S3, 0x04C00, 0x05FFF, 1 },
      { S2, 0x06000, 0x07FFF, 1 } }
};

/* --- Cada set (cps1_config_table de cps1_v.cpp; las ventanas de más, de los mapas de cps1.cpp) --- */

static const Cps1VideoCfg CFG[] = {
    { "sf2 sf2ug", &B11, &MAPA_STF29, 0, 0, 0, 0 },
    { "sf2ed sf2ud", &B05, &MAPA_STF29, 0, 0, 0, 0 },
    { "sf2uc sf2jc", &B12, &MAPA_STF29, 0, 0, 0, 0 },
    { "sf2uh sf2j sf2jh", &B13, &MAPA_STF29, 0, 0, 0, 0 },
    { "sf2ui sf2qp2", &B14, &MAPA_STF29, 0, 0, 0, 0 },
    { "sf2ef sf2uf sf2jf", &B15, &MAPA_STF29, 0, 0, 0, 0 },
    { "sf2ee sf2ue", &B18, &MAPA_STF29, 0, 0, 0, 0 },
    { "sf2ea sf2eb sf2em sf2en sf2ua sf2ub sf2uk sf2um sf2j17 sf2ja sf2jl sf2qp1 sf2thndr sf2thndr2",
      &B17, &MAPA_STF29, 0, 0, 0, 0 },
    { "sf2ebbl sf2ebbl2 sf2ebbl3 sf2stt sf2rk", &B17, &MAPA_STF29, 0x41, 0, 0, 0 },

    { "sf2ce sf2acc sf2acca sf2accp2 sf2bhh sf2cebltw sf2ceea sf2ceec sf2ceja sf2cejb sf2cejc sf2cet sf2ceua sf2ceub "
      "sf2ceuc sf2dkot2 sf2dongb sf2rb sf2rb2 sf2rb3 sf2red sf2reda sf2redp2 sf2v004 sf2hf sf2hfj sf2hfu",
      &B21, &MAPA_STF29, 0, 0, 0, 0 },
    { "sf2amf sf2amf2 sf2koryu sf2m2 sf2m5 sf2m6 sf2m7 sf2yyc", &B21, &MAPA_STF29, 0x41, 0, 0, 0 },
    { "sf2m4 sf2rules", &HACK1, &MAPA_STF29, 0x41, 0, 0, 0 },
    { "sf2m10 sf2ceupl", &HACK1, &MAPA_STF29, 0x41, 0x1A2, 0x12, 0 },
    { "sf2level sf2m3 sf2m8 sf2re", &HACK1, &MAPA_STF29, 0x42, 0x1A0, 0x24, 0x1C4 },

    { "sfzch sfach sfzbch", &B21, &MAPA_SFZ63B, 0, 0, 0, 0 },

    { "ffight ffighta ffightu ffightu1", &B04, &MAPA_S224B, 0, 0, 0, 0 },
    { "ffightua ffightjh", &B01, &MAPA_S224B, 0, 0, 0, 0 },
    { "ffightub", &B03, &MAPA_S224B, 0, 0, 0, 0 },
    { "ffightuc", &B05, &MAPA_S224B, 0, 0, 0, 0 },
    { "ffightj", &B04, &MAPA_S222B, 0, 0, 0, 0 },
    { "ffightj1", &B01, &MAPA_S222B, 0, 0, 0, 0 },
    { "ffightj2", &B02, &MAPA_S222B, 0, 0, 0, 0 },
    { "ffightj3", &B03, &MAPA_S222B, 0, 0, 0, 0 },
    { "ffightj4", &B05, &MAPA_S222B, 0, 0, 0, 0 },
};

const Cps1VideoCfg *cps1_video_cfg(const char *set)
{
    size_t n = strlen(set);
    for (size_t i = 0; i < sizeof CFG / sizeof CFG[0]; i++) {
        const char *p = CFG[i].sets;
        while (*p) {
            size_t k = strcspn(p, " ");
            if (k == n && memcmp(p, set, n) == 0) return &CFG[i];
            p += k;
            p += strspn(p, " ");
        }
    }
    return NULL;
}

/* --- Estado de la placa --- */

/* Palabra de la RAM de vídeo; más allá de sus 192 KiB se lee 0 */
static u16 palabra(const Cps1 *g, u32 desp)
{
    if (desp + 1 >= CPS1_VRAM_TAM) return 0;
    return (u16)(g->vram[desp] << 8 | g->vram[desp + 1]);
}

/* La base que pone un registro del CPS-A: su valor por 256, alineado al tamaño de lo que señala */
static u32 base_de(const Cps1 *g, int reg, u32 alineado)
{
    return (u32)g->cps_a[reg] * 256u & ~(alineado - 1) & 0x3FFFFu;
}

void cps1_video_encender(Cps1 *g)
{
    /* los valores con que MAME arranca los registros (video_start); el juego los escribe antes de mostrar nada */
    g->cps_a[CPSA_OBJ] = 0x9200;
    g->cps_a[CPSA_SCROLL1] = 0x9000;
    g->cps_a[CPSA_SCROLL2] = 0x9040;
    g->cps_a[CPSA_SCROLL3] = 0x9080;
    g->cps_a[CPSA_OTHER] = 0x9100;
    memset(g->paleta, 0, sizeof g->paleta);
    memset(g->obj, 0, sizeof g->obj);
}

/* Seis páginas de 512 colores. Las que el control no habilita conservan lo que tenían; en la RAM de vídeo su hueco solo se
 * salta si antes se copió alguna (cps1_build_palette) */
void cps1_video_paleta(Cps1 *g)
{
    if (!g->video) return;
    u32 ini = base_de(g, CPSA_PALETA, 0x400), o = ini;
    u16 ctl = g->cps_b[g->video->cpsb->paleta_ctl / 2];
    for (int pag = 0; pag < CPS1_PALETA_TAM / 0x200; pag++) {
        if (ctl >> pag & 1) {
            for (int i = 0; i < 0x200; i++, o += 2) g->paleta[pag * 0x200 + i] = palabra(g, o);
        } else if (o != ini) {
            o += 0x400;
        }
    }
}

void cps1_video_vblank(Cps1 *g)
{
    const Cps1VideoCfg *v = g->video;
    if (!v) return;
    if (v->pirata) g->cps_a[CPSA_OBJ] = 0x9100;        /* estos piratas solo tienen la tabla de sprites en 0x910000 */
    u32 b = base_de(g, CPSA_OBJ, 0x800);
    for (int i = 0; i < CPS1_OBJ_PALABRAS; i++) g->obj[i] = palabra(g, b + 2u * (u32)i);
}

/* --- Gráficos --- */

Cps1Imagen *cps1_imagen_crear(const Cps1 *g)
{
    if (!g->gfx || g->gfx_tam < 512) return NULL;                /* al menos un tile de 32x32 */
    Cps1Imagen *im = calloc(1, sizeof *im);
    if (!im) return NULL;
    im->unidades = g->gfx_tam / 8u;
    im->pens = malloc((size_t)im->unidades * 16);
    if (!im->pens) { free(im); return NULL; }
    /* cada 8 bytes son 16 píxeles de una fila: los 4 primeros, los 8 de la izquierda (un plano por byte, el bit 7 es el
     * de más a la izquierda, y el byte 3 es el bit alto del pen) */
    for (u32 u = 0; u < im->unidades; u++) {
        const u8 *b = g->gfx + (size_t)u * 8;
        u8 *out = im->pens + (size_t)u * 16;
        for (int x = 0; x < 8; x++) {
            int d = 7 - x;
            out[x] = (u8)((b[3] >> d & 1) << 3 | (b[2] >> d & 1) << 2 | (b[1] >> d & 1) << 1 | (b[0] >> d & 1));
            out[8 + x] = (u8)((b[7] >> d & 1) << 3 | (b[6] >> d & 1) << 2 | (b[5] >> d & 1) << 1 | (b[4] >> d & 1));
        }
    }
    return im;
}

void cps1_imagen_liberar(Cps1Imagen *im)
{
    if (!im) return;
    free(im->pens);
    free(im);
}

/* El tile (en unidades de su tamaño) que corresponde a un código, o -1 */
static int mapear(const struct Cps1Mapa *m, int tipo, int salto, u32 codigo)
{
    codigo <<= salto;
    for (int i = 0; i < m->n; i++) {
        const Rango *r = &m->r[i];
        if (codigo >= r->ini && codigo <= r->fin && (r->tipos & tipo)) {
            u32 ini = 0;
            for (int b = 0; b < r->banco; b++) ini += m->bancos[b];
            return (int)((ini + (codigo & (m->bancos[r->banco] - 1))) >> salto);
        }
    }
    return -1;
}

/* --- Capas de scroll --- */

/* Dónde está en la RAM de la capa el tile de una columna y una fila (tilemapN_scan) */
static u32 posicion(int capa, u32 col, u32 fila)
{
    if (capa == 1) return (fila & 0x1F) + (col << 5) + ((fila & 0x20) << 6);
    if (capa == 2) return (fila & 0x0F) + (col << 4) + ((fila & 0x30) << 6);
    return (fila & 0x07) + (col << 3) + ((fila & 0x38) << 6);
}

/*
 * Dibuja una capa (1 a 3). Con `delante`, en vez de pintar marca en `pri` los pens que la prioridad de su grupo pone
 * delante de los sprites (el pen 15 también cuenta si la máscara lo trae; al pintar es transparente).
 */
static void capa_scroll(const Cps1 *g, Cps1Imagen *im, int capa, int delante, const u16 mascara[4])
{
    static const int TIPO[4] = { 0, S1, S2, S3 };
    const int bits = capa + 2, lado = 1 << bits;                /* tiles de 8, 16 o 32 píxeles */
    const u32 vuelta = (64u << bits) - 1;                       /* el mapa es de 64 x 64 tiles */
    const u32 elementos = im->unidades >> (capa == 1 ? 3 : capa == 2 ? 4 : 6);
    const u32 b = base_de(g, capa, 0x4000);
    int desp_x = g->cps_a[CPSA_SCROLL1_X + 2 * (capa - 1)];
    const int desp_y = g->cps_a[CPSA_SCROLL1_X + 2 * (capa - 1) + 1];
    if (g->video->pirata == 0x41) desp_x -= capa == 1 ? 0x0C : capa == 2 ? 0x0E : 0x10;
    if (g->video->pirata == 0x42) desp_x -= 0x10;
    const int por_linea = capa == 2 && (g->cps_a[CPSA_CONTROL] & 1);
    const u32 otra = base_de(g, CPSA_OTHER, 0x800);

    for (int py = 0; py < CPS1_ALTO; py++) {
        const int y = py + CPS1_Y0;
        const u32 ty = (u32)(y + desp_y) & vuelta;
        const u32 fila = ty >> bits, yin = ty & (u32)(lado - 1);
        int sx = desp_x;
        if (por_linea) sx += palabra(g, otra + 2u * (((u32)y + g->cps_a[CPSA_FILAS]) & 0x3FFu));
        u16 *pix = im->pix + py * CPS1_ANCHO;
        u8 *pri = im->pri + py * CPS1_ANCHO;
        for (int px = 0; px < CPS1_ANCHO;) {
            const u32 tx = (u32)(px + CPS1_X0 + sx) & vuelta;
            const u32 col = tx >> bits, xin = tx & (u32)(lado - 1);
            int n = lado - (int)xin;
            if (px + n > CPS1_ANCHO) n = CPS1_ANCHO - px;
            const u32 i = posicion(capa, col, fila);
            u32 codigo = palabra(g, b + 4 * i);
            const u16 atr = palabra(g, b + 4 * i + 2);
            if (capa == 3) codigo &= 0x3FFF;
            const int t = mapear(g->video->mapa, TIPO[capa], capa == 1 ? 0 : capa == 2 ? 1 : 3, codigo);
            const u16 m = mascara[atr >> 7 & 3];
            if (t < 0) {                                        /* transparente entero */
                if (delante && (m >> 15 & 1))
                    for (int k = 0; k < n; k++) pri[px + k] |= 1;
                px += n;
                continue;
            }
            const u32 tile = (u32)t % elementos;
            const u32 yt = atr & 0x40 ? (u32)(lado - 1) - yin : yin;
            const u8 *pens;
            if (capa == 1)          /* las columnas impares del mapa usan la mitad derecha de la unidad (bit 5 del índice) */
                pens = im->pens + (size_t)(tile * 8 + yt) * 16 + (i & 0x20 ? 8 : 0);
            else if (capa == 2)
                pens = im->pens + (size_t)(tile * 16 + yt) * 16;
            else
                pens = im->pens + (size_t)(tile * 64 + yt * 2) * 16;
            const int flipx = atr & 0x20;
            const u16 color = (u16)(0x200 * capa + (atr & 0x1F) * 16);
            for (int k = 0; k < n; k++) {
                const int pen = pens[flipx ? lado - 1 - (int)xin - k : (int)xin + k];
                if (delante) pri[px + k] |= (u8)(m >> pen & 1);
                else if (pen != 15) pix[px + k] = (u16)(color + pen);
            }
            px += n;
        }
    }
}

/* --- Sprites --- */

/* Un tile de 16x16 en (sx, sy) del cuadro de la placa. Los sprites dibujados antes quedan encima, y los tiles marcados
 * también (prio_transpen con la máscara 0x02) */
static void sprite_16(Cps1Imagen *im, u32 tile, int color, int flipx, int flipy, int sx, int sy)
{
    tile %= im->unidades >> 4;
    for (int ty = 0; ty < 16; ty++) {
        const int y = sy + ty - CPS1_Y0;
        if (y < 0 || y >= CPS1_ALTO) continue;
        const u8 *pens = im->pens + (size_t)(tile * 16 + (u32)(flipy ? 15 - ty : ty)) * 16;
        for (int tx = 0; tx < 16; tx++) {
            const int x = sx + tx - CPS1_X0;
            if (x < 0 || x >= CPS1_ANCHO) continue;
            const int pen = pens[flipx ? 15 - tx : tx];
            if (pen == 15) continue;
            const int o = y * CPS1_ANCHO + x;
            if (!im->pri[o]) im->pix[o] = (u16)(color * 16 + pen);
            im->pri[o] = 31;
        }
    }
}

static void sprites(const Cps1 *g, Cps1Imagen *im)
{
    const u16 *o = g->obj;
    int ultimo = CPS1_OBJ_PALABRAS - 4;
    for (int i = 0; i < CPS1_OBJ_PALABRAS; i += 4)
        if ((o[i + 3] & 0xFF00) == 0xFF00) { ultimo = i - 4; break; }      /* la marca de fin de la tabla */
    for (int k = 0; k <= ultimo; k += 4) {
        const int i = g->video->pirata ? ultimo - k : k;       /* los piratas los dibujan de atrás hacia adelante */
        const int x = o[i], y = o[i + 1], atr = o[i + 3];
        const int t = mapear(g->video->mapa, SPR, 1, o[i + 2]);
        if (t < 0) continue;
        const int color = atr & 0x1F, flipx = atr >> 5 & 1, flipy = atr >> 6 & 1;
        if (!(atr & 0xFF00)) {
            sprite_16(im, (u32)t, color, flipx, flipy, x & 0x1FF, y & 0x1FF);
            continue;
        }
        /* un bloque de tiles: la columna da la vuelta dentro de su grupo de 16 y cada fila avanza 16 códigos */
        const int nx = (atr >> 8 & 15) + 1, ny = (atr >> 12 & 15) + 1;
        for (int f = 0; f < ny; f++)
            for (int c = 0; c < nx; c++) {
                const int tile = (t & ~15) + ((t + (flipx ? nx - 1 - c : c)) & 15) + 16 * (flipy ? ny - 1 - f : f);
                sprite_16(im, (u32)tile, color, flipx, flipy, (x + c * 16) & 0x1FF, (y + f * 16) & 0x1FF);
            }
    }
}

/* --- El cuadro --- */

void cps1_video_dibujar(const Cps1 *g, Cps1Imagen *im)
{
    const Cps1VideoCfg *v = g->video;
    if (!v) return;
    const struct Cps1CpsB *b = v->cpsb;
    const u16 capas = g->cps_b[b->capas_ctl / 2], control = g->cps_a[CPSA_CONTROL];
    u16 mascara[4];
    for (int i = 0; i < 4; i++) mascara[i] = g->cps_b[b->prioridad[i] / 2];
    int encendida[4] = { 1,
                         (capas & b->encendida[0]) != 0,
                         (capas & b->encendida[1]) && (control & 0x04),
                         (capas & b->encendida[2]) && (control & 0x08) };

    for (int i = 0; i < CPS1_ANCHO * CPS1_ALTO; i++) im->pix[i] = FONDO;
    memset(im->pri, 0, sizeof im->pri);
    /* de atrás hacia adelante (0 = sprites). La capa que va justo antes de los sprites marca lo que queda delante */
    int orden[4];
    for (int k = 0; k < 4; k++) orden[k] = capas >> (6 + 2 * k) & 3;
    for (int k = 0; k < 4; k++) {
        const int c = orden[k];
        if (c == 0) sprites(g, im);
        else if (encendida[c]) capa_scroll(g, im, c, 0, mascara);
        if (k < 3 && orden[k + 1] == 0 && c != 0 && encendida[c]) capa_scroll(g, im, c, 1, mascara);
    }

    /* paleta: 4 bits de brillo y 4 de cada color; el brillo 0 deja un tercio. Con el volteo, el cuadro sale girado 180° */
    const int voltear = im->voltear || (control & 0x8000);
    for (int i = 0; i < CPS1_ANCHO * CPS1_ALTO; i++) {
        const u16 c = g->paleta[im->pix[i]];
        const int brillo = 0x0F + ((c >> 12) << 1);
        u8 *p = im->rgb + 3 * (voltear ? CPS1_ANCHO * CPS1_ALTO - 1 - i : i);
        p[0] = (u8)((c >> 8 & 15) * 0x11 * brillo / 0x2D);
        p[1] = (u8)((c >> 4 & 15) * 0x11 * brillo / 0x2D);
        p[2] = (u8)((c & 15) * 0x11 * brillo / 0x2D);
    }
}
