/*
 * Bus del 68000 de la placa konami-tmnt2. Lo llama el núcleo (nucleos/m68k); cada acceso cuesta 4 ciclos.
 * La ROM (solo lectura) y la RAM principal (0x104000-0x107FFF) se leen y escriben directo. Todo lo demás pasa a la E/S
 * (kt2_io.c). Lo que no tiene dispositivo se lee como KT2_BUS_VACIO y se cuenta en `unmapped`.
 */
#include "kt2.h"
#include "kt2_io.h"
#include "kt2_oraculo.h"

static inline u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }

/* Dónde cae una dirección de ROM o RAM, o NULL si es E/S o no hay dispositivo */
static u8 *celda(Kt2 *g, uint32_t a)
{
    a &= 0xFFFFFFu;
    if (a < KT2_ROM_TAM) return &g->rom[a];
    if (a - KT2_RAM_BASE < KT2_RAM_TAM) return &g->ram[a - KT2_RAM_BASE];
    return NULL;
}

static void sin_dispositivo(Kt2 *g, uint32_t a)
{
    g->unmapped++;
    g->ult_sin_dispositivo = a & 0xFFFFFFu;
}

uint16_t m68k_fetch(Kt2 *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (!p) {
        if (KT2_FETCH_ANOTA) sin_dispositivo(g, a);
        else g->unmapped++;
        return KT2_BUS_VACIO;
    }
    return be16(p);
}

uint8_t m68k_rd8(Kt2 *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (p) return *p;
    a &= 0xFFFFFFu;
    if (!kt2_io_mapeada(a)) { sin_dispositivo(g, a); return (u8)KT2_BUS_VACIO; }
    u16 w = kt2_io_rd(g, a & ~1u, (a & 1u) ? KT2_LANE_IMPAR : KT2_LANE_PAR);
    u8 v = (a & 1u) ? (u8)w : (u8)(w >> 8);
#ifdef KT2_ORACULO_LECTURAS
    if (kt2_oraculo_activo) kt2_oraculo_r68k(g, a, v, 1);
#endif
    return v;
}

uint16_t m68k_rd16(Kt2 *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (p) return be16(p);
    a &= 0xFFFFFFu;
    if (!kt2_io_mapeada(a)) { sin_dispositivo(g, a); return KT2_BUS_VACIO; }
    u16 w = kt2_io_rd(g, a, KT2_LANE_PALABRA);
#ifdef KT2_ORACULO_LECTURAS
    if (kt2_oraculo_activo) kt2_oraculo_r68k(g, a, w, 2);
#endif
    return w;
}

void m68k_wr8(Kt2 *g, uint32_t a, uint8_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < KT2_ROM_TAM) return;                  /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (p) { *p = v; return; }
    if (!kt2_io_mapeada(a)) { sin_dispositivo(g, a); return; }
    if (a & 1u) kt2_io_wr(g, a & ~1u, v, KT2_LANE_IMPAR);
    else        kt2_io_wr(g, a, (u16)((u16)v << 8), KT2_LANE_PAR);
}

void m68k_wr16(Kt2 *g, uint32_t a, uint16_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < KT2_ROM_TAM) return;                  /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (p) { p[0] = (u8)(v >> 8); p[1] = (u8)v; return; }
    if (!kt2_io_mapeada(a)) { sin_dispositivo(g, a); return; }
    kt2_io_wr(g, a, v, KT2_LANE_PALABRA);
}

/* Sin ciclos ni cuenta: lo usa el núcleo al salir del código generado. Sin E/S: no tiene efectos */
uint16_t m68k_peek16(Kt2 *g, uint32_t a)
{
    u8 *p = celda(g, a);
    return p ? be16(p) : KT2_BUS_VACIO;
}

/* Instrucción RESET: en estos arcades no hay un periférico que deba reiniciarse aquí (como en MAME) */
void m68k_reset_line(Kt2 *g) { (void)g; }

/* La IRQ de nivel 4 sigue activa hasta que el juego baja el bit 2 de 0x1D00 (kt2_io.c), como el chip; el aviso es el del
 * volcado del oráculo: la muestra del cuadro se toma en kt2_despues, que corre justo después */
void (*kt2_gancho_irq)(Kt2 *g, int level);

void m68k_int_ack(Kt2 *g, int level)
{
    if (kt2_oraculo_activo) kt2_oraculo_irq(g, level);
    if (kt2_gancho_irq) kt2_gancho_irq(g, level);
}
