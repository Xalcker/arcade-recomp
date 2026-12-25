/*
 * El mapa del 68000 de Snow Bros (nucleos/bus). Lo que no tiene dispositivo, y lo que solo se escribe, se lee como 0, como en
 * MAME (medido con mame0289, ver ficha.md).
 */
#include "bus.h"
#include "snowbros.h"
#include "snowbros_oraculo.h"
#include "snowbros_placa.h"
#include "snowbros_sonido.h"

/* Los vectores. La medida de la IRQ: la lectura del vector autovector (niveles 2 a 4, 0x68-0x70) */
static u16 vector_leer(Snowbros *g, u32 a, u16 mascara)
{
    if (g->al_leer_vector && mascara == BUS_PALABRA && a >= 0x68u && a <= 0x70u && !(a & 3)) g->al_leer_vector(g, (int)(a - 0x60u) / 4);
    a &= ~1u;
    return (u16)(g->rom[a] << 8 | g->rom[a + 1]);
}

static void perro_escribir(Snowbros *g, u32 a, u16 dato, u16 mascara)
{
    (void)a; (void)dato; (void)mascara;
    snowbros_perro(g);
}

/* Los latches con el Z80, en el byte impar */
static u16 latch_leer(Snowbros *g, u32 a, u16 mascara)
{
    (void)a; (void)mascara;
    return snowbros_latch_leer(g);
}

static void latch_escribir(Snowbros *g, u32 a, u16 dato, u16 mascara)
{
    (void)a;
    if (mascara & BUS_IMPAR) snowbros_latch_escribir(g, (u8)dato);
}

static void volteo_escribir(Snowbros *g, u32 a, u16 dato, u16 mascara)
{
    (void)a;
    if (mascara & BUS_PAR) g->volteo = (u8)(dato >> 8);
}

/* La palabra de un puerto de entrada (activos bajos) */
static u16 puerto_leer(Snowbros *g, u32 a, u16 mascara)
{
    (void)mascara;
    switch (a & ~1u) {
    case 0x500000: return (u16)(g->dip_a | (u16)(~g->p1 & 0x7Fu) << 8);
    case 0x500002: return (u16)(g->dip_b | (u16)(~g->p2 & 0x7Fu) << 8);
    default: {          /* SYSTEM: bits 8 y 9 start, 10, 11 y 14 monedas 1, 2 y 3, 13 tilt */
        u16 v = 0xFF00;
        if (g->start & 1) v &= (u16)~0x0100u;
        if (g->start & 2) v &= (u16)~0x0200u;
        if (g->monedas & 1) v &= (u16)~0x0400u;
        if (g->monedas & 2) v &= (u16)~0x0800u;
        if (g->tilt) v &= (u16)~0x2000u;
        if (g->monedas & 4) v &= (u16)~0x4000u;
        return v;
    }
    }
}

/* El vídeo necesita saber qué entradas de la paleta se escribieron alguna vez */
static void paleta_escrita(Snowbros *g, u32 a, u16 dato, u16 mascara)
{
    (void)dato; (void)mascara;
    g->pal_escrita[(a - SB_PAL_BASE) >> 1] = 1;
}

/* La RAM de sprites tiene un byte por palabra y se lee repetido en las dos mitades */
static u16 sprites_leer(Snowbros *g, u32 a, u16 mascara)
{
    (void)mascara;
    const u8 b = g->spr[(a - SB_SPR_BASE) >> 1];
    return (u16)(b << 8 | b);
}

/* La palabra entera guarda el byte bajo; un byte suelto, ese byte */
static void sprites_escribir(Snowbros *g, u32 a, u16 dato, u16 mascara)
{
    g->spr[(a - SB_SPR_BASE) >> 1] = (u8)(mascara == BUS_PAR ? dato >> 8 : dato);
}

static void irq_escribir(Snowbros *g, u32 a, u16 dato, u16 mascara)
{
    (void)dato; (void)mascara;
    snowbros_irq_reconocer(g, a < 0x900000u ? 4 : a < 0xA00000u ? 3 : 2);
}

static const BusRango RANGOS[] = {
    BUS_ROM(0x000000, 0x0000BF, rom,       vector_leer,  NULL),
    BUS_ROM(0x0000C0, 0x03FFFF, rom[0xC0], NULL,         NULL),
    BUS_RAM(0x100000, 0x103FFF, ram,       NULL,         NULL),                /* RAM de trabajo */
    BUS_ES (0x200000, 0x200001,            NULL,         perro_escribir),
    BUS_ES (0x300000, 0x300001,            latch_leer,   latch_escribir),
    BUS_ES (0x400000, 0x400001,            NULL,         volteo_escribir),
    BUS_ES (0x500000, 0x500005,            puerto_leer,  NULL),
    BUS_RAM(0x600000, 0x6001FF, pal,       NULL,         paleta_escrita),
    BUS_ES (0x700000, 0x701FFF,            sprites_leer, sprites_escribir),
    BUS_ES (0x800000, 0x800001,            NULL,         irq_escribir),        /* reconocen las IRQ 4, 3 y 2 */
    BUS_ES (0x900000, 0x900001,            NULL,         irq_escribir),
    BUS_ES (0xA00000, 0xA00001,            NULL,         irq_escribir),
};

/* Lo que anota el volcado: el latch y los puertos al leer; al escribir, todo menos el perro guardián y los sprites */
static int son_sprites(u32 a) { return a - SB_SPR_BASE < SB_SPR_VENTANA; }

static void al_leer(Snowbros *g, u32 a, u16 v, int bytes)
{
    if (snowbros_oraculo_activo && !son_sprites(a)) snowbros_oraculo_lectura(g, a, v, bytes);
}

static void al_escribir(Snowbros *g, u32 a, u16 dato, u16 mascara)
{
    a &= ~1u;
    if (snowbros_oraculo_activo && a != 0x200000u && !son_sprites(a)) snowbros_oraculo_escritura(g, a, dato, mascara);
}

const BusMapa m68k_mapa = {
    .rangos = RANGOS, .n = BUS_FILAS(RANGOS), .vacio = 0, .al_leer = al_leer, .al_escribir = al_escribir,
};

/* Instrucción RESET: en este arcade no hay un periférico que deba reiniciarse aquí (como en MAME) */
void m68k_reset_line(Snowbros *g) { (void)g; }
