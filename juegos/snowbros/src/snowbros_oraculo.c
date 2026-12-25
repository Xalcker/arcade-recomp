/*
 * El volcado del oráculo en Snow Bros. Ver snowbros_oraculo.h y docs/ORACULO.md.
 */
#include "snowbros_oraculo.h"
#include "snowbros_placa.h"
#include "snowbros_sonido.h"

static const OraculoObserva OBSERVA[] = {
    { 'W', "main",  0x300000, 0x300001, 0 },
    { 'W', "main",  0x400000, 0x400001, 0 },
    { 'W', "main",  0x800000, 0xA00001, 0 },
    { 'W', "audio", 0x0002,   0x0004,   0 },
    { 'R', "main",  0x300000, 0x300001, 0 },
    { 'R', "main",  0x500000, 0x500005, 64 },   /* «primeras 64» lecturas de los puertos: el estado inicial */
};

#define SIN_CORTE (~(u64)0)
static u64 corte = SIN_CORTE;           /* durante la foto, su ciclo del Z80 */
static struct { u16 puerto; u8 dato; } despues[4];
static int n_despues;
static u8 spr[SB_SPR_VENTANA], zram[SB_ZRAM_TAM];       /* las regiones que se calculan en cada muestra */

int snowbros_oraculo_abrir(Snowbros *g, const char *ruta, const char *set, u64 maximo)
{
    OraculoForma f = {
        .juego = "snowbros", .set = set, .nivel = 4,
        .vector = (u32)g->rom[0x70] << 24 | (u32)g->rom[0x71] << 16 | (u32)g->rom[0x72] << 8 | g->rom[0x73],
        .entrada = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha",
        .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
    };
    oraculo_region(&f, "ram", "main", SB_RAM_BASE, SB_RAM_TAM, g->ram, 1);
    oraculo_region(&f, "pal", "main", SB_PAL_BASE, SB_PAL_TAM, g->pal, 1);
    oraculo_region(&f, "spr", "main", SB_SPR_BASE, SB_SPR_VENTANA, spr, 1);
    oraculo_region(&f, "zram", "audio", SB_ZRAM_BASE, SB_ZRAM_TAM, zram, 1);
    oraculo_region(&f, "ram_sin_pila", "main", SB_RAM_BASE, SB_PILA_DESDE - SB_RAM_BASE, g->ram, 0);
    n_despues = 0;
    return oraculo_abrir(ruta, &f, g, maximo);
}

void snowbros_oraculo_despues(Snowbros *g)
{
    if (!oraculo_toca(g)) return;
    /* Antes de contar el cuadro (lo que el Z80 escribió hasta aquí es del anterior) se le lleva al instante en que está el de
     * MAME cuando el 68000 lee el vector: el de la línea en que se pidió la IRQ, con su fracción (MAME para ahí las dos CPU,
     * aunque el Z80 quede a media instrucción). Si la IRQ llevaba rato pendiente (al arrancar), la última línea antes de la
     * lectura */
    u64 linea = (g->irq_ciclo[4] * SB_LINEAS_POR_SEG + SB_RELOJ - 1u) / SB_RELOJ;
    u64 ultima = (g->cyc - 60u) * SB_LINEAS_POR_SEG / SB_RELOJ;
    if (ultima > linea) linea = ultima;
    corte = (linea * SB_Z80_HZ + SB_LINEAS_POR_SEG - 1u) / SB_LINEAS_POR_SEG;
    snowbros_sonido_foto(g, corte, zram);
    corte = SIN_CORTE;
    if (oraculo_cabe()) {       /* con la entrada que ya no se anota quedan las escrituras del último cuadro */
        for (size_t i = 0; i < SB_SPR_TAM; i++) spr[2 * i] = spr[2 * i + 1] = g->spr[i];
        oraculo_muestra();
        for (int i = 0; i < n_despues; i++) oraculo_audio(g, despues[i].puerto, despues[i].dato);
    }
    n_despues = 0;
}

void snowbros_oraculo_z80(Snowbros *g, u16 puerto, u8 v, u64 t)
{
    /* Lo que el Z80 escribe después del instante de la muestra (la instrucción que lo cruza) es ya del cuadro siguiente. `t`
     * es el del acceso, y MAME lo ve un ciclo T después (medido: 1215716 escrituras en 6000 cuadros) */
    if (oraculo_anota(g) && corte != SIN_CORTE && t + 1u >= corte && n_despues < 4) {
        despues[n_despues].puerto = puerto;
        despues[n_despues++].dato = v;
        return;
    }
    oraculo_audio(g, puerto, v);
}
