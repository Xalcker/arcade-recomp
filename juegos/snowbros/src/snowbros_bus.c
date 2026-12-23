/*
 * Bus del 68000 de Snow Bros. Lo llama el núcleo (nucleos/m68k); cada acceso cuesta 4 ciclos.
 *
 * La ROM (0x000000-0x03FFFF, solo lectura) y la RAM de trabajo (0x100000-0x103FFF) se leen y escriben directo. Todo lo demás
 * llegará con la E/S (G2). Lo que no tiene dispositivo se lee como 0 y lo que se escribe se descarta, como en MAME (medido con
 * mame0289, ver ficha.md), y se cuenta en `unmapped`.
 */
#include "snowbros.h"

static inline u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }

/* Dónde cae una dirección de ROM o RAM, o NULL si no hay memoria ahí */
static u8 *celda(Snowbros *g, uint32_t a)
{
    a &= 0xFFFFFFu;
    if (a < SB_ROM_TAM) return &g->rom[a];
    if (a - SB_RAM_BASE < SB_RAM_TAM) return &g->ram[a - SB_RAM_BASE];
    return NULL;
}

static void sin_dispositivo(Snowbros *g, uint32_t a)
{
    g->unmapped++;
    g->ult_sin_dispositivo = a & 0xFFFFFFu;
}

uint16_t m68k_fetch(Snowbros *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (!p) { sin_dispositivo(g, a); return 0; }
    return be16(p);
}

uint8_t m68k_rd8(Snowbros *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (!p) { sin_dispositivo(g, a); return 0; }
    return *p;
}

uint16_t m68k_rd16(Snowbros *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (!p) { sin_dispositivo(g, a); return 0; }
    return be16(p);
}

void m68k_wr8(Snowbros *g, uint32_t a, uint8_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < SB_ROM_TAM) return;                /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (p) { *p = v; return; }
    sin_dispositivo(g, a);
}

void m68k_wr16(Snowbros *g, uint32_t a, uint16_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < SB_ROM_TAM) return;                /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (p) { p[0] = (u8)(v >> 8); p[1] = (u8)v; return; }
    sin_dispositivo(g, a);
}

/* Sin ciclos ni cuenta: lo usa el núcleo al salir del código generado. Sin E/S: no tiene efectos */
uint16_t m68k_peek16(Snowbros *g, uint32_t a)
{
    u8 *p = celda(g, a);
    return p ? be16(p) : 0;
}

/* Instrucción RESET: en este arcade no hay un periférico que deba reiniciarse aquí (como en MAME) */
void m68k_reset_line(Snowbros *g) { (void)g; }

/* Las IRQ quedan pedidas hasta que el juego las reconoce escribiendo en 0x800000, 0x900000 o 0xA00000 (G2) */
void m68k_int_ack(Snowbros *g, int level) { (void)g; (void)level; }
