/*
 * Bus del 68000 de Sunset Riders. Lo llama el núcleo (src/cpu/m68k); cada acceso cuesta 4 ciclos.
 * En F1: ROM (solo lectura), RAM principal y todo lo demás contado como no mapeado (se lee 0xFF/0xFFFF
 * y se escribe nada). La E/S, la protección 0x1C0800 y el vídeo se agregan en F2 y F4.
 */
#include "ss.h"

static inline u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }

/* Dónde cae una dirección: un byte de ROM o de RAM, o NULL si no hay dispositivo */
static u8 *celda(Ss *g, uint32_t a)
{
    a &= 0xFFFFFFu;
    if (a < SS_ROM_SIZE) return &g->rom[a];
    if (a - SS_RAM_BASE < SS_RAM_SIZE) return &g->ram[a - SS_RAM_BASE];
    return NULL;
}

uint16_t m68k_fetch(Ss *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (!p) { g->unmapped++; return 0xFFFF; }
    return be16(p);
}

uint8_t m68k_rd8(Ss *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (!p) { g->unmapped++; return 0xFF; }
    return *p;
}

uint16_t m68k_rd16(Ss *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (!p) { g->unmapped++; return 0xFFFF; }
    return be16(p);
}

void m68k_wr8(Ss *g, uint32_t a, uint8_t v)
{
    g->cyc += 4;
    if ((a & 0xFFFFFFu) < SS_ROM_SIZE) return;     /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (!p) { g->unmapped++; return; }
    *p = v;
}

void m68k_wr16(Ss *g, uint32_t a, uint16_t v)
{
    g->cyc += 4;
    if ((a & 0xFFFFFFu) < SS_ROM_SIZE) return;     /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (!p) { g->unmapped++; return; }
    p[0] = (u8)(v >> 8);
    p[1] = (u8)v;
}

/* Sin ciclos ni cuenta: lo usa el núcleo al salir del código generado */
uint16_t m68k_peek16(Ss *g, uint32_t a)
{
    u8 *p = celda(g, a);
    return p ? be16(p) : 0xFFFF;
}

/* Sin periféricos en F1: nada que reiniciar ni que reconocer */
void m68k_reset_line(Ss *g) { (void)g; }
void m68k_int_ack(Ss *g, int level) { (void)g; (void)level; }

void ss_reset(Ss *g) { m68k_reset(g); }
