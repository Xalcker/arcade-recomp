/*
 * El volcado del oráculo en CPS1. Ver cps1_oraculo.h y docs/ORACULO.md.
 */
#include "cps1_oraculo.h"
#include "cps1_qsound.h"
#include "cps1_sonido.h"

static const OraculoObserva OBSERVA[] = {
    { 'W', "main",  0x800000, 0x8001FF, 0 },
    { 'R', "main",  0x800000, 0x8001FF, 256 },      /* «primeras 256» lecturas de la E/S: el estado inicial */
    { 'W', "audio", 0xF000,   0xF00F,   0 },        /* solo con sonido */
};
static const OraculoObserva OBSERVA_QSOUND[] = {
    { 'W', "main",  0x800000, 0x8001FF, 0 },
    { 'R', "main",  0x800000, 0x8001FF, 256 },
    { 'W', "main",  CPS1_QS_MONEDAS, CPS1_QS_EEPROM + 1u, 0 },
    { 'W', "audio", 0xD000,   0xD003,   0 },        /* el QSound y el banco */
};

static struct { u16 a; u8 dato; } luego[2];     /* escrituras del Z80 del cuadro que va a empezar (una instrucción) */
static int n_luego;

static u32 rom32(const Cps1 *g, u32 a)
{
    return (u32)g->rom[a] << 24 | (u32)g->rom[a + 1] << 16 | (u32)g->rom[a + 2] << 8 | g->rom[a + 3];
}

static void tramo(OraculoForma *f, const Cps1 *g, const char *nombre, u32 desde, u32 hasta)
{
    oraculo_region(f, nombre, "main", desde, hasta - desde, g->ram + (desde - CPS1_RAM_BASE), 0);
}

/*
 * La RAM de trabajo sin la pila de supervisor: lo que guarda depende de la instrucción exacta en la que llega la IRQ (ver la
 * ficha, «Regiones del oráculo»). La pila nace en el SSP inicial de la ROM (0 = arriba del todo, en sf2, sf2ce y sf2hf;
 * 0xFF8000 en sfzch) y en MAME no bajó más de 0x5A bytes en 3000 fotogramas: se dejan fuera 0x100. volcado_cuadros.lua calcula
 * lo mismo
 */
#define PILA_TAM 0x100u
static void tramos_sin_pila(OraculoForma *f, const Cps1 *g)
{
    const u32 fin = CPS1_RAM_BASE + CPS1_RAM_TAM;
    u32 cima = rom32(g, 0) & 0xFFFFFFu;
    if (!cima) cima = fin;
    if (cima < CPS1_RAM_BASE + PILA_TAM || cima > fin) {        /* la pila no está en esta RAM */
        tramo(f, g, "ram_baja_sin_pila", CPS1_RAM_BASE, fin);
        return;
    }
    tramo(f, g, "ram_baja_sin_pila", CPS1_RAM_BASE, cima - PILA_TAM);
    if (cima < fin) tramo(f, g, "ram_alta_sin_pila", cima, fin);
}

int cps1_oraculo_abrir(Cps1 *g, const char *ruta, const char *juego, const char *set, uint64_t max_cuadros)
{
    OraculoForma f = {
        .juego = juego, .set = set, .nivel = 2, .vector = rom32(g, 4u * (VEC_AUTO1 + 1)),
        .entrada = "moneda 1 en los fotogramas 100-102 de cada 500, Start 1 en los 130-132 y P1 con la regla de la ficha",
        .observa = g->qs ? OBSERVA_QSOUND : OBSERVA, .n_observa = g->qs ? 4 : g->son ? 3 : 2,
    };
    oraculo_region(&f, "ram", "main", CPS1_RAM_BASE, CPS1_RAM_TAM, g->ram, 1);
    oraculo_region(&f, "video", "main", CPS1_VRAM_BASE, CPS1_VRAM_TAM, g->vram, 1);
    if (g->son) oraculo_region(&f, "zram", "audio", 0xD000, CPS1_ZRAM_TAM, g->son->zram_foto, 1);
    if (g->qs) {        /* las que comparten las dos CPU: entre la foto y la muestra no las toca nadie */
        oraculo_region(&f, "comun_1", "audio", 0xC000, CPS1_QS_RAM_TAM, g->qs->ram[0], 1);
        oraculo_region(&f, "comun_2", "audio", 0xF000, CPS1_QS_RAM_TAM, g->qs->ram[1], 1);
    }
    tramos_sin_pila(&f, g);
    n_luego = 0;
    return oraculo_abrir(ruta, &f, g, max_cuadros);
}

void cps1_oraculo_despues(Cps1 *g)
{
    if (!oraculo_toca(g) || !oraculo_cabe()) return;
    oraculo_muestra();
    for (int i = 0; i < n_luego; i++) oraculo_audio(g, luego[i].a, luego[i].dato);
    n_luego = 0;
}

void cps1_oraculo_audio(Cps1 *g, u16 a, u8 dato, int siguiente)
{
    if (!siguiente) oraculo_audio(g, a, dato);
    else if (oraculo_anota(g) && n_luego < 2) { luego[n_luego].a = a; luego[n_luego++].dato = dato; }
}
