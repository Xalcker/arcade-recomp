/*
 * Bus del 68000 de Sunset Riders. Lo llama el núcleo (src/nucleos/m68k); cada acceso cuesta 4 ciclos.
 * La ROM (solo lectura) y la RAM principal se leen y escriben directo. Todo lo demás pasa a la E/S
 * (ss_io.c). Lo que no tiene dispositivo se lee como 0xFF/0xFFFF y se cuenta en `unmapped`.
 */
#include "ss.h"
#include "ss_io.h"
#include "ss_oraculo.h"

static inline u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }

/* Dónde cae una dirección de ROM o RAM, o NULL si es E/S o no hay dispositivo */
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
    if (p) return *p;
    a &= 0xFFFFFFu;
    if (!ss_io_mapeada(a)) { g->unmapped++; g->ult_sin_dispositivo = a; return 0xFF; }
    u16 w = ss_io_rd(g, a & ~1u, (a & 1u) ? SS_LANE_IMPAR : SS_LANE_PAR);
    return (a & 1u) ? (u8)w : (u8)(w >> 8);
}

uint16_t m68k_rd16(Ss *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (p) return be16(p);
    a &= 0xFFFFFFu;
    if (!ss_io_mapeada(a)) { g->unmapped++; g->ult_sin_dispositivo = a; return 0xFFFF; }
    return ss_io_rd(g, a, SS_LANE_PALABRA);
}

void m68k_wr8(Ss *g, uint32_t a, uint8_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < SS_ROM_SIZE) return;                  /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (p) { *p = v; return; }
    if (!ss_io_mapeada(a)) { g->unmapped++; g->ult_sin_dispositivo = a; return; }
    if (a & 1u) ss_io_wr(g, a & ~1u, v, SS_LANE_IMPAR);
    else        ss_io_wr(g, a, (u16)((u16)v << 8), SS_LANE_PAR);
}

void m68k_wr16(Ss *g, uint32_t a, uint16_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < SS_ROM_SIZE) return;                  /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (p) { p[0] = (u8)(v >> 8); p[1] = (u8)v; return; }
    if (!ss_io_mapeada(a)) { g->unmapped++; g->ult_sin_dispositivo = a; return; }
    ss_io_wr(g, a, v, SS_LANE_PALABRA);
}

/* Sin ciclos ni cuenta: lo usa el núcleo al salir del código generado. Sin E/S: no tiene efectos */
uint16_t m68k_peek16(Ss *g, uint32_t a)
{
    u8 *p = celda(g, a);
    return p ? be16(p) : 0xFFFF;
}

/* Instrucción RESET: en el arcade no hay un periférico que deba reiniciarse aquí (como en MAME) */
void m68k_reset_line(Ss *g) { (void)g; }

/* La IRQ de nivel 4 sigue activa hasta que el juego baja el bit 2 de 0x1D00 (ss_io.c), como el chip */
/* y es el aviso del volcado del oráculo: la muestra del cuadro se toma en ss_despues, que corre justo después */
void m68k_int_ack(Ss *g, int level)
{
    if (ss_oraculo_activo) ss_oraculo_irq(g, level);
}
