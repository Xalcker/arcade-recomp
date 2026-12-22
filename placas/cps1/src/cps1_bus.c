/*
 * Bus del 68000 en CPS1 (ver cps1.h). Cada acceso suma 4 ciclos. Lo que no tiene dispositivo se lee como 0 y lo escrito se
 * descarta, como en MAME 0.289 (medido con placas/cps1/mame/volcar_regiones.lua).
 *
 * El mapa y los valores salen de cps1.cpp de MAME, leídos como referencia, y de la placa de SF2Recomp (Xalcker/SF2Recomp,
 * runtime/mem.c, del mismo titular).
 */
#include "cps1.h"

/* La RAM que hay en `a`, o NULL */
static u8 *ram(const Cps1 *g, u32 a)
{
    if (a >= CPS1_RAM_BASE) return (u8 *)g->ram + (a - CPS1_RAM_BASE);
    if (a >= CPS1_VRAM_BASE && a < CPS1_VRAM_BASE + CPS1_VRAM_TAM) return (u8 *)g->vram + (a - CPS1_VRAM_BASE);
    if (g->ext) {
        if (a >= CPS1_EXT_BASE && a < CPS1_EXT_BASE + CPS1_EXT_TAM) return g->ext + (a - CPS1_EXT_BASE);
        if (a >= CPS1_EXT2_BASE && a < CPS1_EXT2_BASE + CPS1_EXT2_TAM) return g->ext + CPS1_EXT_TAM + (a - CPS1_EXT2_BASE);
    }
    return NULL;
}

static const u8 *lectura(const Cps1 *g, u32 a) { return a < CPS1_PROG_TAM ? g->rom + a : ram(g, a); }

static u8 *escritura(Cps1 *g, u32 a) { return ram(g, a); }

static void sin_dispositivo(Cps1 *g, u32 a)
{
    g->unmapped++;
    g->ult_sin_dispositivo = a;
}

static u16 leer16(const Cps1 *g, u32 a)
{
    const u8 *p = lectura(g, a & ~1u);
    return p ? (u16)(p[0] << 8 | p[1]) : 0;
}

uint16_t m68k_peek16(struct M68K_HOST *g, uint32_t addr) { return leer16(g, addr); }

uint16_t m68k_fetch(struct M68K_HOST *g, uint32_t addr)
{
    g->cyc += 4;
    if (!lectura(g, addr & ~1u)) sin_dispositivo(g, addr);
    return leer16(g, addr);
}

uint16_t m68k_rd16(struct M68K_HOST *g, uint32_t addr) { return m68k_fetch(g, addr); }

uint8_t m68k_rd8(struct M68K_HOST *g, uint32_t addr)
{
    g->cyc += 4;
    const u8 *p = lectura(g, addr);
    if (!p) { sin_dispositivo(g, addr); return 0; }
    return *p;
}

void m68k_wr8(struct M68K_HOST *g, uint32_t addr, uint8_t v)
{
    g->cyc += 4;
    u8 *p = escritura(g, addr);
    if (!p) { sin_dispositivo(g, addr); return; }
    *p = v;
}

void m68k_wr16(struct M68K_HOST *g, uint32_t addr, uint16_t v)
{
    g->cyc += 4;
    u8 *p = escritura(g, addr & ~1u);
    if (!p) { sin_dispositivo(g, addr); return; }
    p[0] = (u8)(v >> 8);
    p[1] = (u8)v;
}

/* La instrucción RESET reinicia los periféricos: todavía no hay ninguno (G2) */
void m68k_reset_line(struct M68K_HOST *g) { (void)g; }

/* El CPU atiende una interrupción: la placa la retira en G2 */
void m68k_int_ack(struct M68K_HOST *g, int level) { (void)g; (void)level; }
