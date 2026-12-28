/*
 * El LSPC de Neo Geo (ver neogeo_video.h). El dibujo de los sprites y de la capa fija, la lista por línea y los niveles de la paleta son
 * un port a C de neogeo_spr.cpp y neogeo_v.cpp de MAME 0.289.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 * copyright-holders: Bryan McPhail, Ernesto Corvi, Andrew Prime, Zsolt Vasvari
 * Port a C para arcade-recomp (la versión y lo que se porta, en la ficha de cada juego de la placa).
 */
#include <string.h>

#include "neogeo_video.h"

#define VSSTART 0x100u          /* la línea en que avanza la animación */

void neogeo_video_encender(Neogeo *g)
{
    memset(g->vram, 0, sizeof g->vram);
    memset(g->imagen, 0, sizeof g->imagen);
    g->vram_dir = g->vram_lectura = g->vram_modulo = 0;
    g->anim_vel = g->anim_apagada = g->anim_cont = g->anim_cuenta = 0;
    g->linea = 0;
    neogeo_video_reiniciar(g);
}

void neogeo_video_reiniciar(Neogeo *g)
{
    /* la primera línea 0 que queda por delante: en el encendido, la 24 */
    const u64 vpos = (NG_LINEA_VBLANK + g->linea) % NG_LINEAS;
    g->parse_desde = g->linea + (NG_LINEAS - vpos) % NG_LINEAS;
}

/* --- La paleta --- */

/* Los niveles de cada componente de 5 bits: [sombra * 2 + oscuro][valor], como compute_resistor_weights de MAME con las resistencias de
 * la placa y la de tierra que corresponde */
static u8 niveles[4][32];
static int niveles_listos;

static void pesos(double w[5], double tierra)
{
    static const double R[5] = { 3900, 2200, 1000, 470, 220 };
    for (int n = 0; n < 5; n++) {
        double g0 = tierra == 0 ? 1e-12 : 1.0 / tierra, g1 = 1e-12;
        for (int j = 0; j < 5; j++) {
            if (j == n) g1 += 1.0 / R[j];
            else g0 += 1.0 / R[j];
        }
        const double r0 = 1.0 / g0, r1 = 1.0 / g1;
        w[n] = 255.0 * r0 / (r1 + r0);
    }
}

static void armar_niveles(void)
{
    const double TIERRA[4] = { 0, 8200, 150, 1.0 / (1.0 / 8200 + 1.0 / 150) };
    double normal[5], escala = 0;
    pesos(normal, 0);
    for (int n = 0; n < 5; n++) escala += normal[n];
    escala = 255.0 / escala;
    for (int t = 0; t < 4; t++) {
        double w[5];
        pesos(w, TIERRA[t]);
        for (unsigned v = 0; v < 32; v++) {
            double suma = 0;
            for (int n = 0; n < 5; n++)
                if (v >> n & 1) suma += w[n] * escala;
            niveles[t][v] = (u8)(int)(suma + 0.5);
        }
    }
    niveles_listos = 1;
}

/* El color `pluma` (0 a 4095) del banco que se ve, en tres bytes */
static inline void pintar(const Neogeo *g, u32 pluma, u8 *rgb)
{
    const u8 *p = g->pal + (ng_latch(g, NG_LATCH_PALETA) ? NG_PAL_BANCO : 0) + pluma * 2u;
    const unsigned d = (unsigned)p[0] << 8 | p[1];
    const u8 *n = niveles[(ng_latch(g, NG_LATCH_SOMBRA) << 1) | (int)(d >> 15)];
    rgb[0] = n[(d >> 14 & 1) | (d >> 7 & 0x1E)];
    rgb[1] = n[(d >> 13 & 1) | (d >> 3 & 0x1E)];
    rgb[2] = n[(d >> 12 & 1) | (d << 1 & 0x1E)];
}

/* --- Los sprites --- */

#define SPRITES_POR_CUADRO 381u
#define SPRITES_POR_LINEA  96u

static const u16 ZOOM_X[16] = { 0x0080, 0x0880, 0x0888, 0x2888, 0x288A, 0x2A8A, 0x2AAA, 0xAAAA,
                                0xAAEA, 0xBAEA, 0xBAEB, 0xBBEB, 0xBBEF, 0xFBEF, 0xFBFF, 0xFFFF };

static inline int en_la_linea(int linea, int y, int filas)
{
    return filas == 0 || filas >= 0x20 || ((linea - y) & 0x1FF) < filas * 0x10;
}

/* La lista de la línea, en la VRAM: la de las pares y la de las impares */
static void armar_lista(Neogeo *g, int linea)
{
    u16 *lista = &g->vram[linea & 1 ? 0x8680 : 0x8600];
    int y = 0, filas = 0;
    u32 n = 0;
    for (u32 s = 0; s < SPRITES_POR_CUADRO; s++) {
        const u16 control = g->vram[0x8200 | s];
        if (!(control & 0x40)) {                    /* si no va encadenado, toma su Y y su alto; si no, los del anterior */
            y = 0x200 - (control >> 7);
            filas = control & 0x3F;
        }
        if (filas == 0 || !en_la_linea(linea, y, filas)) continue;
        lista[n++] = (u16)s;
        if (n == SPRITES_POR_LINEA) break;
    }
    /* lo que sobra, en ceros, con uno de más */
    memset(&lista[n], 0, (SPRITES_POR_LINEA - n + 1u) * sizeof *lista);
}

static void sprites(Neogeo *g, int linea, u8 *destino)
{
    if (!g->sprites) return;
    const u16 *lista = &g->vram[linea & 1 ? 0x8680 : 0x8600];
    int ultimo = SPRITES_POR_LINEA - 1;
    while (ultimo >= 0 && !lista[ultimo]) ultimo--;
    if (ultimo != SPRITES_POR_LINEA - 1) ultimo++;      /* un cero al final puede ser el sprite 0 */

    int x = 0, y = 0, filas = 0, zoom_x = 0, zoom_y = 0;
    for (int i = 0; i <= ultimo; i++) {
        const u32 s = lista[i] & 0x1FFu;
        const u16 control_y = g->vram[0x8200 | s], zoom = g->vram[0x8000 | s];
        if (control_y & 0x40) {                     /* encadenado: a la derecha del anterior, con su zoom horizontal */
            x = (x + zoom_x + 1) & 0x1FF;
            zoom_x = zoom >> 8 & 0x0F;
        } else {
            y = 0x200 - (control_y >> 7);
            x = g->vram[0x8400 | s] >> 7;
            zoom_y = zoom & 0xFF;
            zoom_x = zoom >> 8 & 0x0F;
            filas = control_y & 0x3F;
        }
        if (x >= 0x140 && x <= 0x1F0) continue;     /* fuera de la pantalla */
        if (!en_la_linea(linea, y, filas)) continue;    /* cambió desde que se armó la lista */

        const int de_sprite = (linea - y) & 0x1FF;
        int fila = de_sprite & 0xFF;
        int invertir = de_sprite >> 8 & 1;
        if (invertir) fila ^= 0xFF;
        if (filas > 0x20) {
            fila %= (zoom_y + 1) << 1;
            if (fila > zoom_y) {
                fila = ((zoom_y + 1) << 1) - 1 - fila;
                invertir = !invertir;
            }
        }
        const u8 y_y_tile = g->zoom[(zoom_y << 8) | fila];
        int sy = y_y_tile & 0x0F, tile = y_y_tile >> 4;
        if (invertir) {
            sy ^= 0x0F;
            tile ^= 0x1F;
        }
        const u32 en = (s << 6) | (u32)(tile << 1);
        const u16 atributo = g->vram[en + 1];
        u32 codigo = ((u32)atributo << 12 & 0xF0000u) | g->vram[en];
        if (!g->anim_apagada) {
            if (atributo & 0x08) codigo = (codigo & ~7u) | (g->anim_cont & 7u);
            else if (atributo & 0x04) codigo = (codigo & ~3u) | (g->anim_cont & 3u);
        }
        if (atributo & 0x02) sy ^= 0x0F;            /* espejo vertical */
        u16 tabla = ZOOM_X[zoom_x];
        u32 base = ((codigo << 8) | (u32)(sy << 4)) & g->sprites_mascara;
        const u32 plumas = (u32)(atributo >> 8) << 4;
        int paso = 1;
        if (atributo & 0x01) {                      /* espejo horizontal */
            base += 0x0F;
            paso = -1;
        }
        /* Sin envolver: la columna es la x. Si envuelve, se ven los puntos que pasan de 0x1FF, desde la columna 0 */
        int columna = x <= 0x1F0 ? x : 0, sx = x;
        for (int j = 0; j < 0x10; j++) {
            if (tabla & 0x8000) {
                if (x <= 0x1F0 || sx >= 0x200) {
                    const u8 punto = g->sprites[base];
                    if (punto && columna < NG_ANCHO) pintar(g, plumas + punto, destino + 3 * columna);
                    columna++;
                }
                sx++;
            }
            tabla = (u16)(tabla << 1);
            if (!tabla) break;
            base = (u32)((int)base + paso);
        }
    }
}

/* --- La capa fija --- */

static void capa_fija(Neogeo *g, int linea, u8 *destino)
{
    const int del_cartucho = ng_latch(g, NG_LATCH_CARTUCHO);
    const u8 *gfx = del_cartucho ? g->fija : g->fija_bios;
    const u32 mascara = (del_cartucho ? (g->fija_tam ? g->fija_tam : 1) : NG_FIJA_TAM) - 1u;
    const u16 *video = &g->vram[0x7000 | (linea >> 3)];
    static const unsigned COLUMNAS[4] = { 0x10, 0x18, 0x00, 0x08 };
    int col = 0;
    for (int x = 0; x < NG_ANCHO / 8; x++, video += 0x20) {
        const u16 dato = *video;
        const u32 desde = (((u32)(dato & 0x0FFF) << 5) | (u32)(linea & 7)) & mascara;
        const u32 plumas = (u32)(dato >> 12) << 4;
        for (int i = 0; i < 4; i++) {
            const u8 par = gfx[(desde + COLUMNAS[i]) & mascara];
            if (par & 0x0F) pintar(g, plumas + (par & 0x0F), destino + 3 * col);
            col++;
            if (par & 0xF0) pintar(g, plumas + (par >> 4), destino + 3 * col);
            col++;
        }
    }
}

/* --- La línea --- */

static void dibujar_linea(Neogeo *g, int linea)
{
    u8 *destino = g->imagen + (size_t)(linea - (int)NG_PRIMERA_VISIBLE) * NG_ANCHO * 3;
    u8 fondo[3];
    pintar(g, 0xFFF, fondo);
    for (int x = 0; x < NG_ANCHO; x++) memcpy(destino + 3 * x, fondo, 3);
    sprites(g, linea, destino);
    capa_fija(g, linea, destino);
}

void neogeo_video_hasta(Neogeo *g, u64 ciclo)
{
    if (!niveles_listos) armar_niveles();
    while (g->linea * NG_LINEA_CICLOS <= ciclo) {
        const u32 vpos = (u32)((NG_LINEA_VBLANK + g->linea) % NG_LINEAS);
        if (vpos == VSSTART) {
            if (!g->anim_cuenta) {
                g->anim_cuenta = g->anim_vel;
                g->anim_cont++;
            } else g->anim_cuenta--;
        }
        if (vpos > NG_PRIMERA_VISIBLE && vpos <= NG_LINEA_VBLANK) dibujar_linea(g, (int)vpos - 1);
        if (g->linea >= g->parse_desde) armar_lista(g, (int)vpos);
        g->linea++;
    }
}

/* --- Los registros --- */

static u16 direccion(u16 d) { return d & 0x8000 ? d & 0x87FF : d; }

static void poner_direccion(Neogeo *g, u16 d)
{
    g->vram_dir = direccion(d);
    g->vram_lectura = g->vram[g->vram_dir];
}

u16 neogeo_vram_leer(Neogeo *g, u64 ciclo)
{
    neogeo_video_hasta(g, ciclo);
    return g->vram_lectura;
}

void neogeo_vram_direccion(Neogeo *g, u64 ciclo, u16 dato)
{
    neogeo_video_hasta(g, ciclo);
    poner_direccion(g, dato);
}

void neogeo_vram_escribir(Neogeo *g, u64 ciclo, u16 dato)
{
    neogeo_video_hasta(g, ciclo);
    g->vram[g->vram_dir] = dato;
    /* avanza sin salirse de su zona: el bit 15 no cambia */
    poner_direccion(g, (u16)((g->vram_dir & 0x8000) | ((g->vram_dir + g->vram_modulo) & 0x7FFF)));
}

u16 neogeo_video_contador(Neogeo *g, u64 ciclo)
{
    neogeo_video_hasta(g, ciclo);
    u32 v = (u32)((NG_LINEA_VBLANK + ciclo / NG_LINEA_CICLOS) % NG_LINEAS) + 0x100u;
    if (v >= 0x200u) v -= NG_LINEAS;
    return (u16)(v << 7 | (g->anim_cont & 7u));
}

const u8 *neogeo_video_imagen(const Neogeo *g) { return g->imagen; }
