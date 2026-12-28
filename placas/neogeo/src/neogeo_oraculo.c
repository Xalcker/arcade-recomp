/*
 * El volcado del oráculo en Neo Geo. Ver neogeo_oraculo.h y docs/ORACULO.md.
 */
#include <string.h>

#include "neogeo_load.h"
#include "neogeo_oraculo.h"
#include "neogeo_video.h"

static const OraculoObserva OBSERVA[] = {
    { 'W', "main",  0x300000, 0x3BFFFF, 0 },
    { 'W', "main",  0x3C0006, 0x3C000F, 0 },
    { 'W', "audio", 0x0000,   0xFFFF,   0 },    /* el puerto entero: A va en el byte alto de OUT (n),A */
    { 'R', "main",  0x300000, 0x3BFFFF, 64 },   /* «primeras 64» lecturas de los puertos: el estado inicial */
};

static u8 pal[NG_PAL_BANCO], vram[2u * NG_VRAM_PALABRAS];      /* las regiones que se calculan en cada muestra */

int neogeo_oraculo_abrir(Neogeo *g, const char *ruta, const char *set, u64 maximo)
{
    OraculoForma f = {
        .juego = neogeo_roms.id, .set = set, .nivel = 1,
        /* el de la BIOS, que es el que está al encender: MAME anota ese */
        .vector = (u32)g->bios[0x64] << 24 | (u32)g->bios[0x65] << 16 | (u32)g->bios[0x66] << 8 | g->bios[0x67],
        .entrada = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha",
        .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
    };
    oraculo_region(&f, "ram", "main", NG_RAM_BASE, NG_RAM_TAM, g->ram, 1);
    oraculo_region(&f, "vram", "video", 0, sizeof vram, vram, 1);
    oraculo_region(&f, "pal", "main", NG_PAL_BASE, NG_PAL_BANCO, pal, 1);
    oraculo_region(&f, "zram", "audio", NG_ZRAM_BASE, NG_ZRAM_TAM, g->zram, 1);
    oraculo_region(&f, "ram_baja_sin_pila", "main", NG_RAM_BASE, NG_PILA_DESDE - NG_RAM_BASE, g->ram, 0);
    oraculo_region(&f, "ram_alta_sin_pila", "main", NG_PILA_HASTA, NG_RAM_BASE + NG_RAM_TAM - NG_PILA_HASTA, g->ram + (NG_PILA_HASTA - NG_RAM_BASE), 0);
    return oraculo_abrir(ruta, &f, g, maximo);
}

void neogeo_oraculo_despues(Neogeo *g)
{
    if (!oraculo_toca(g)) return;
    neogeo_video_hasta(g, g->cyc);
    if (!oraculo_cabe()) return;
    for (size_t i = 0; i < NG_VRAM_PALABRAS; i++) {
        vram[2 * i] = (u8)(g->vram[i] >> 8);
        vram[2 * i + 1] = (u8)g->vram[i];
    }
    memcpy(pal, g->pal + (ng_latch(g, NG_LATCH_PALETA) ? NG_PAL_BANCO : 0), sizeof pal);
    oraculo_muestra();
}

void neogeo_oraculo_z80(Neogeo *g, u16 puerto, u8 v) { oraculo_audio(g, puerto, v); }
