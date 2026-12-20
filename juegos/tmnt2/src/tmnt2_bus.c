/*
 * Bus del 68000 de TMNT2. Lo llama el núcleo (nucleos/m68k); cada acceso cuesta 4 ciclos.
 * G1: la ROM (solo lectura, 0x000000-0x0FFFFF) y la RAM principal (0x104000-0x107FFF) se leen y escriben directo. Todo lo
 * demás todavía no tiene dispositivo (G2 en adelante): se lee como 0, igual que MAME en las direcciones sin nada (medido con
 * mame0289, ver ficha.md), y se cuenta en `unmapped`.
 */
#include <string.h>

#include "tmnt2.h"

static inline u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }

/* Dónde cae una dirección de ROM o RAM, o NULL si no hay dispositivo */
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
    if (!p) { sin_dispositivo(g, a); return 0; }
    return *p;
}

uint16_t m68k_rd16(Tmnt2 *g, uint32_t a)
{
    g->cyc += 4;
    u8 *p = celda(g, a);
    if (!p) { sin_dispositivo(g, a); return 0; }
    return be16(p);
}

void m68k_wr8(Tmnt2 *g, uint32_t a, uint8_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < TMNT2_ROM_TAM) return;                /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (!p) { sin_dispositivo(g, a); return; }
    *p = v;
}

void m68k_wr16(Tmnt2 *g, uint32_t a, uint16_t v)
{
    g->cyc += 4;
    a &= 0xFFFFFFu;
    if (a < TMNT2_ROM_TAM) return;                /* la ROM no se escribe */
    u8 *p = celda(g, a);
    if (!p) { sin_dispositivo(g, a); return; }
    p[0] = (u8)(v >> 8);
    p[1] = (u8)v;
}

/* Sin ciclos ni cuenta: lo usa el núcleo al salir del código generado */
uint16_t m68k_peek16(Tmnt2 *g, uint32_t a)
{
    u8 *p = celda(g, a);
    return p ? be16(p) : 0;
}

/* Instrucción RESET: en este arcade no hay un periférico que deba reiniciarse aquí (como en MAME) */
void m68k_reset_line(Tmnt2 *g) { (void)g; }

/* La IRQ de nivel 4 y su reconocimiento son de G2 (el K052109 la mantiene hasta que el juego la baja) */
void m68k_int_ack(Tmnt2 *g, int level) { (void)g; (void)level; }

void tmnt2_encender(Tmnt2 *g)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->exc_count, 0, sizeof g->exc_count);
    g->cyc = 0;
    g->jb = NULL;
    g->unmapped = 0;
    g->ult_sin_dispositivo = 0;
    m68k_reset(g);
}
