/*
 * El volcado del oráculo en X-Men. Ver xmen_oraculo.h y docs/ORACULO.md.
 */
#include <string.h>

#include "xmen_oraculo.h"

static const OraculoObserva OBSERVA[] = {
    { 'W', "main",  0x108000, 0x108001, 0 },
    { 'W', "main",  0x108020, 0x108027, 0 },
    { 'W', "main",  0x108040, 0x10804F, 0 },
    { 'W', "main",  0x108060, 0x10807F, 0 },
    { 'W', "main",  0x18FA00, 0x18FA01, 0 },
    { 'R', "main",  0x108050, 0x108055, 0 },
    { 'R', "main",  0x10A000, 0x10A005, 64 },   /* «primeras 64» lecturas de los puertos: el estado inicial */
    { 'R', "main",  0x10A00C, 0x10A00D, 0 },
    { 'W', "audio", 0xE000,   0xE22F,   0 },
    { 'W', "audio", 0xE800,   0xEC01,   0 },
    { 'W', "audio", 0xF000,   0xF000,   0 },
    { 'W', "audio", 0xF800,   0xF800,   0 },
};

static u8 zram_vblank[XM_ZRAM_TAM];    /* RAM del Z80 al empezar el último vblank */
static int vblank_sin_contar;          /* hubo vblank y el 68000 todavía no ha entrado a su IRQ */
static u64 vblank_ciclo;               /* el ciclo del 68000 de ese vblank */
#define EN_ESPERA 512u
#define UNA_LINEA 1024u                 /* ciclos del 68000: el turno más largo de MAME en esta placa (su temporizador por línea) */
static struct { u16 dir; u8 dato; } espera[EN_ESPERA];     /* las del Z80 desde el vblank, hasta saber de qué cuadro son */
static u32 en_espera;

int xmen_oraculo_abrir(Xmen *g, const char *ruta, const char *set, u64 maximo)
{
    OraculoForma f = {
        .juego = "xmen", .set = set, .nivel = 3,
        .vector = (u32)g->rom[0x6C] << 24 | (u32)g->rom[0x6D] << 16 | (u32)g->rom[0x6E] << 8 | g->rom[0x6F],
        .entrada = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha",
        .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
    };
    oraculo_region(&f, "ram", "main", XM_RAM_BASE, XM_RAM_TAM, g->ram, 1);
    oraculo_region(&f, "ram2", "main", XM_RAM2_BASE, XM_RAM2_TAM, g->ram2, 1);
    oraculo_region(&f, "pal", "main", XM_PAL_BASE, XM_PAL_TAM, g->pal, 1);
    oraculo_region(&f, "zram", "audio", 0xC000, XM_ZRAM_TAM, zram_vblank, 1);
    oraculo_region(&f, "ram_sin_pila", "main", XM_RAM_BASE, XM_PILA_DESDE - XM_RAM_BASE, g->ram, 0);
    vblank_sin_contar = 0;
    en_espera = 0;
    memcpy(zram_vblank, g->son.ram, sizeof zram_vblank);
    return oraculo_abrir(ruta, &f, g, maximo);
}

/* Escribe lo guardado con la cuenta de cuadros actual */
static void soltar_espera(const Xmen *g)
{
    for (u32 i = 0; i < en_espera; i++) oraculo_audio(g, espera[i].dir, espera[i].dato);
    en_espera = 0;
    vblank_sin_contar = 0;
}

void xmen_oraculo_despues(Xmen *g)
{
    if (!oraculo_toca(g) || !oraculo_cabe()) return;    /* con la entrada que ya no se anota quedan las del último cuadro */
    if (vblank_sin_contar && g->cyc - vblank_ciclo >= UNA_LINEA) soltar_espera(g);    /* entró tarde: eran del anterior */
    oraculo_muestra();
    soltar_espera(g);
}

/* MAME ejecuta en cada turno el 68000 y después el Z80, que puede parar a media instrucción: lo que el Z80 escribe desde el
 * instante del vblank ya se cuenta en el cuadro nuevo si el 68000 entra a su IRQ dentro de ese turno. Se guarda hasta saberlo,
 * porque en el volcado los cuadros no retroceden. t: el ciclo T de la escritura */
void xmen_oraculo_audio(Xmen *g, u16 dir, u8 dato, u64 t)
{
    if (!oraculo_anota(g)) return;
    if (t >= g->fin_cuadro / 2u && !(vblank_sin_contar && vblank_ciclo == g->fin_cuadro)) {    /* ya pasó el próximo vblank */
        soltar_espera(g);
        vblank_sin_contar = 1;
        vblank_ciclo = g->fin_cuadro;
    }
    if (vblank_sin_contar && (g->cyc - vblank_ciclo >= UNA_LINEA || en_espera == EN_ESPERA)) soltar_espera(g);
    if (!vblank_sin_contar) {
        oraculo_audio(g, dir, dato);
    } else {
        espera[en_espera].dir = dir;
        espera[en_espera++].dato = dato;
    }
}

void xmen_oraculo_vblank(Xmen *g)
{
    if (!oraculo_anota(g)) return;
    if (vblank_ciclo != g->fin_cuadro) soltar_espera(g);     /* quedaban de un vblank al que el 68000 no entró */
    xmen_sonido_foto(g, g->fin_cuadro, zram_vblank);
    vblank_sin_contar = 1;
    vblank_ciclo = g->fin_cuadro;
}
