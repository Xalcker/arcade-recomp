/*
 * Bus del 68000 de Snow Bros. Lo llama el núcleo (nucleos/m68k); cada acceso cuesta 4 ciclos.
 *
 * Memorias: ROM (0x000000-0x03FFFF, solo lectura), RAM de trabajo (0x100000-0x103FFF), paleta (0x600000-0x6001FF) y RAM de
 * sprites (0x700000-0x701FFF, un byte por palabra). E/S: 0x200000 perro guardián, 0x300001 latches con el Z80, 0x400000
 * volteo, 0x500000-0x500005 puertos, y 0x800000, 0x900000 y 0xA00000 reconocen las IRQ 4, 3 y 2. Lo que no tiene
 * dispositivo, y lo que solo se escribe, se lee como 0, como en MAME (medido con mame0289, ver ficha.md).
 */
#include "snowbros.h"
#include "snowbros_oraculo.h"
#include "snowbros_placa.h"
#include "snowbros_sonido.h"

static inline u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }

/* Dónde cae una dirección de ROM, RAM o paleta, o NULL si no hay memoria normal ahí */
static u8 *celda(Snowbros *g, uint32_t a)
{
    if (a < SB_ROM_TAM) return &g->rom[a];
    if (a - SB_RAM_BASE < SB_RAM_TAM) return &g->ram[a - SB_RAM_BASE];
    if (a - SB_PAL_BASE < SB_PAL_TAM) return &g->pal[a - SB_PAL_BASE];
    return NULL;
}

/* Una escritura en la paleta: el vídeo necesita saber qué entradas se escribieron alguna vez */
static void anotar_paleta(Snowbros *g, uint32_t a)
{
    if (a - SB_PAL_BASE < SB_PAL_TAM) g->pal_escrita[(a - SB_PAL_BASE) >> 1] = 1;
}

static void sin_dispositivo(Snowbros *g, uint32_t a)
{
    g->unmapped++;
    g->ult_sin_dispositivo = a;
}

/* La palabra de un puerto de entrada (activos bajos) */
static u16 puerto(const Snowbros *g, uint32_t a)
{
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

/* ¿Es una lectura que el volcado anota? (el latch del Z80 y los puertos) */
static int lectura_anotada(uint32_t a) { return a - 0x500000u < 6u || (a & ~1u) == 0x300000u; }

/* Lo que se lee de la E/S como palabra. Lo que es solo de escritura da 0 y se cuenta como sin dispositivo */
static u16 leer_es(Snowbros *g, uint32_t a)
{
    if (a - 0x500000u < 6u) return puerto(g, a);
    if ((a & ~1u) == 0x300000u) return snowbros_latch_leer(g);
    if (a - SB_SPR_BASE < SB_SPR_VENTANA) {
        u8 b = g->spr[(a - SB_SPR_BASE) >> 1];
        return (u16)(b << 8 | b);
    }
    sin_dispositivo(g, a);
    return 0;
}

uint16_t m68k_fetch(Snowbros *g, uint32_t a)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    u8 *p = celda(g, a);
    if (!p) return leer_es(g, a);
    return be16(p);
}

uint8_t m68k_rd8(Snowbros *g, uint32_t a)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    u8 *p = celda(g, a);
    if (p) return *p;
    u16 w = leer_es(g, a);
    u8 b = (u8)((a & 1) ? w : w >> 8);
    if (snowbros_oraculo_activo && lectura_anotada(a)) snowbros_oraculo_lectura(g, a, b, 1);
    return b;
}

uint16_t m68k_rd16(Snowbros *g, uint32_t a)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    u8 *p = celda(g, a);
    if (p) {
        /* La medida de la IRQ: la lectura del vector autovector (niveles 2 a 4, 0x68-0x70) */
        if (g->al_leer_vector && a >= 0x68u && a <= 0x70u && !(a & 3)) g->al_leer_vector(g, (int)(a - 0x60u) / 4);
        return be16(p);
    }
    u16 w = leer_es(g, a);
    if (snowbros_oraculo_activo && lectura_anotada(a)) snowbros_oraculo_lectura(g, a, w, 2);
    return w;
}

/* Lo que se escribe en la E/S, con la máscara del bus: 0xFFFF una palabra, 0xFF00 el byte par y 0x00FF el impar */
static void escribir_es(Snowbros *g, uint32_t a, u16 v, u16 mascara)
{
    uint32_t dir = a & ~1u;
    if (snowbros_oraculo_activo &&
        (dir == 0x300000u || dir == 0x400000u || dir == 0x800000u || dir == 0x900000u || dir == 0xA00000u))
        snowbros_oraculo_escritura(g, dir, v, mascara);

    if (dir - SB_SPR_BASE < SB_SPR_VENTANA) {   /* la palabra entera guarda el byte bajo; un byte suelto, ese byte */
        g->spr[(dir - SB_SPR_BASE) >> 1] = (u8)(mascara == 0xFF00u ? v >> 8 : v);
        return;
    }
    switch (dir) {
    case 0x200000: snowbros_perro(g); return;
    case 0x300000: if (mascara & 0x00FFu) snowbros_latch_escribir(g, (u8)v); return;
    case 0x400000: if (mascara & 0xFF00u) g->volteo = (u8)(v >> 8); return;
    case 0x800000: snowbros_irq_reconocer(g, 4); return;
    case 0x900000: snowbros_irq_reconocer(g, 3); return;
    case 0xA00000: snowbros_irq_reconocer(g, 2); return;
    default: sin_dispositivo(g, a); return;
    }
}

void m68k_wr8(Snowbros *g, uint32_t a, uint8_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < SB_ROM_TAM) return;                /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (p) { *p = v; anotar_paleta(g, a); return; }
    escribir_es(g, a, (u16)((a & 1) ? v : v << 8), (u16)((a & 1) ? 0x00FFu : 0xFF00u));
}

void m68k_wr16(Snowbros *g, uint32_t a, uint16_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < SB_ROM_TAM) return;                /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (p) { p[0] = (u8)(v >> 8); p[1] = (u8)v; anotar_paleta(g, a); return; }
    escribir_es(g, a, v, 0xFFFFu);
}

/* Sin ciclos, sin cuenta y sin efectos: lo usa el núcleo al salir del código generado y la placa para ver el código que sigue */
uint16_t m68k_peek16(Snowbros *g, uint32_t a)
{
    u8 *p = celda(g, a & 0xFFFFFFu);
    return p ? be16(p) : 0;
}

/* Instrucción RESET: en este arcade no hay un periférico que deba reiniciarse aquí (como en MAME) */
void m68k_reset_line(Snowbros *g) { (void)g; }
