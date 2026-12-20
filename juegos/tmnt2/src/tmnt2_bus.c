/*
 * Bus del 68000 de TMNT2. Lo llama el núcleo (nucleos/m68k); cada acceso cuesta 4 ciclos.
 * La ROM (solo lectura, 0x000000-0x0FFFFF) y la RAM principal (0x104000-0x107FFF) se leen y escriben directo. Todo lo demás pasa
 * a la E/S (tmnt2_io.c). Lo que no tiene dispositivo se lee como 0, igual que MAME en las direcciones sin nada (medido con
 * mame0289, ver ficha.md), y se cuenta en `unmapped`.
 */
#include "tmnt2.h"
#include "tmnt2_io.h"
#include "tmnt2_oraculo.h"

static inline u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }

/* Dónde cae una dirección de ROM o RAM, o NULL si es E/S o no hay dispositivo */
static u8 *celda(Tmnt2 *g, uint32_t a)
{
    a &= 0xFFFFFFu;
    if (a < TMNT2_ROM_TAM) return &g->rom[a];
    if (a - TMNT2_RAM_BASE < TMNT2_RAM_TAM) return &g->ram[a - TMNT2_RAM_BASE];
    return NULL;
}

static void sin_dispositivo(Tmnt2 *g, uint32_t a)
{
    g->unmapped++;
    g->ult_sin_dispositivo = a & 0xFFFFFFu;
}

uint16_t m68k_fetch(Tmnt2 *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (!p) { sin_dispositivo(g, a); return 0; }
    return be16(p);
}

uint8_t m68k_rd8(Tmnt2 *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (p) return *p;
    a &= 0xFFFFFFu;
    if (!tmnt2_io_mapeada(a)) { sin_dispositivo(g, a); return 0; }
    u16 w = tmnt2_io_rd(g, a & ~1u, (a & 1u) ? T2_LANE_IMPAR : T2_LANE_PAR);
    u8 v = (a & 1u) ? (u8)w : (u8)(w >> 8);
    if (tmnt2_oraculo_activo) tmnt2_oraculo_r68k(g, a, v, 1);
    return v;
}

uint16_t m68k_rd16(Tmnt2 *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (p) return be16(p);
    a &= 0xFFFFFFu;
    if (!tmnt2_io_mapeada(a)) { sin_dispositivo(g, a); return 0; }
    u16 w = tmnt2_io_rd(g, a, T2_LANE_PALABRA);
    if (tmnt2_oraculo_activo) tmnt2_oraculo_r68k(g, a, w, 2);
    return w;
}

void m68k_wr8(Tmnt2 *g, uint32_t a, uint8_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < TMNT2_ROM_TAM) return;                /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (p) { *p = v; return; }
    if (!tmnt2_io_mapeada(a)) { sin_dispositivo(g, a); return; }
    if (a & 1u) tmnt2_io_wr(g, a & ~1u, v, T2_LANE_IMPAR);
    else        tmnt2_io_wr(g, a, (u16)((u16)v << 8), T2_LANE_PAR);
}

void m68k_wr16(Tmnt2 *g, uint32_t a, uint16_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < TMNT2_ROM_TAM) return;                /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (p) { p[0] = (u8)(v >> 8); p[1] = (u8)v; return; }
    if (!tmnt2_io_mapeada(a)) { sin_dispositivo(g, a); return; }
    tmnt2_io_wr(g, a, v, T2_LANE_PALABRA);
}

/* Sin ciclos ni cuenta: lo usa el núcleo al salir del código generado. Sin E/S: no tiene efectos */
uint16_t m68k_peek16(Tmnt2 *g, uint32_t a)
{
    u8 *p = celda(g, a);
    return p ? be16(p) : 0;
}

/* Instrucción RESET: en este arcade no hay un periférico que deba reiniciarse aquí (como en MAME) */
void m68k_reset_line(Tmnt2 *g) { (void)g; }

/* La IRQ de nivel 4 sigue activa hasta que el juego baja el bit 2 de 0x1D00 (tmnt2_io.c), como el chip; el aviso es el del
 * volcado del oráculo: la muestra del cuadro se toma en tmnt2_despues, que corre justo después */
void (*tmnt2_gancho_irq)(Tmnt2 *g, int level);

void m68k_int_ack(Tmnt2 *g, int level)
{
    if (tmnt2_oraculo_activo) tmnt2_oraculo_irq(g, level);
    if (tmnt2_gancho_irq) tmnt2_gancho_irq(g, level);
}
