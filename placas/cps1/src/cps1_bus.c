/*
 * Bus del 68000 en CPS1 (ver cps1.h). Cada acceso suma 4 ciclos. Lo que no tiene dispositivo se lee como 0 y lo escrito se
 * descarta, como en MAME 0.289 (medido con placas/cps1/mame/volcar_regiones.lua).
 *
 * El mapa y los valores salen de cps1.cpp de MAME, leídos como referencia, y de la placa de SF2Recomp (Xalcker/SF2Recomp,
 * runtime/mem.c, del mismo titular).
 */
#include "cps1.h"
#include "cps1_es.h"
#include "cps1_oraculo.h"
#include "cps1_placa.h"
#include "cps1_sonido.h"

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

static int es_es(const Cps1 *g, u32 a) { return g->placa && a - CPS1_ES_BASE < CPS1_ES_TAM; }

static void sin_dispositivo(Cps1 *g, u32 a)
{
    g->unmapped++;
    g->ult_sin_dispositivo = a;
}

static u16 leer16(const Cps1 *g, u32 a)
{
    a &= ~1u;
    const u8 *p = lectura(g, a);
    if (p) return (u16)(p[0] << 8 | p[1]);
    return es_es(g, a) ? cps1_es_leer(g, a - CPS1_ES_BASE) : 0;
}

/* El bus tiene 24 bits: la placa también se asoma con el PC, que puede traer la mitad alta de un salto */
uint16_t m68k_peek16(struct M68K_HOST *g, uint32_t addr) { return leer16(g, addr & 0xFFFFFFu); }

/*
 * Las entradas cambian justo en el vblank. Una lectura de la E/S cuyo ciclo de bus empieza después, dentro de la
 * instrucción que cruza el fin del cuadro, ya ve las del siguiente, como en MAME (medido en una partida de sf2hf). La moneda
 * que entra ahí se ve según cómo esté abierta su entrada en ese vblank.
 */
static void cruzar_cuadro(Cps1 *g)
{
    if (!g->al_cruzar_cuadro || g->cyc - 4u < g->cuadro_ini + CPS1_CICLOS_CUADRO(g)) return;
    g->al_cruzar_cuadro(g);
    cps1_es_vblank(g);
}

uint16_t m68k_fetch(struct M68K_HOST *g, uint32_t addr)
{
    g->cyc += 4;
    if (es_es(g, addr)) cruzar_cuadro(g);
    if (!lectura(g, addr & ~1u) && !es_es(g, addr)) sin_dispositivo(g, addr);
    return leer16(g, addr);
}

uint16_t m68k_rd16(struct M68K_HOST *g, uint32_t addr)
{
    u16 v = m68k_fetch(g, addr);
    if (cps1_oraculo_activo && es_es(g, addr)) cps1_oraculo_lectura(g, addr, v, 2);
    return v;
}

uint8_t m68k_rd8(struct M68K_HOST *g, uint32_t addr)
{
    g->cyc += 4;
    const u8 *p = lectura(g, addr);
    if (p) return *p;
    if (!es_es(g, addr)) { sin_dispositivo(g, addr); return 0; }
    cruzar_cuadro(g);
    u16 palabra = cps1_es_leer(g, (addr - CPS1_ES_BASE) & ~1u);
    u8 v = (u8)(addr & 1 ? palabra : palabra >> 8);
    if (cps1_oraculo_activo) cps1_oraculo_lectura(g, addr, v, 1);
    return v;
}

static void escribir_es(Cps1 *g, u32 a, u16 dato, u16 mascara)
{
    cps1_es_escribir(g, (a - CPS1_ES_BASE) & ~1u, dato, mascara);
    if (cps1_oraculo_activo) cps1_oraculo_escritura(g, a & ~1u, dato, mascara);
}

void m68k_wr8(struct M68K_HOST *g, uint32_t addr, uint8_t v)
{
    g->cyc += 4;
    u8 *p = ram(g, addr);
    if (p) { *p = v; return; }
    /* El 68000 pone el byte en las dos mitades del bus; la máscara dice cuál se escribe */
    if (es_es(g, addr)) escribir_es(g, addr, (u16)(v << 8 | v), addr & 1 ? 0x00FF : 0xFF00);
    else sin_dispositivo(g, addr);
}

void m68k_wr16(struct M68K_HOST *g, uint32_t addr, uint16_t v)
{
    g->cyc += 4;
    u8 *p = ram(g, addr & ~1u);
    if (p) { p[0] = (u8)(v >> 8); p[1] = (u8)v; return; }
    if (es_es(g, addr)) escribir_es(g, addr, v, 0xFFFF);
    else sin_dispositivo(g, addr);
}

/* La instrucción RESET reinicia los periféricos: los que hay no tienen estado que reiniciar */
void m68k_reset_line(struct M68K_HOST *g) { (void)g; }

/*
 * El CPU atiende la IRQ de vblank: la placa la retira (hasta entonces queda pedida).
 *
 * El reconocimiento es por autovector (VPA) y espera al reloj E, la décima parte del reloj del 68000. Según MAME 0.289 (medido;
 * SF2Recomp, docs/DECISIONES.md D65) termina en el primer múltiplo de 10 ciclos a partir de inicio + 14, y el manejador empieza
 * 35 después: la entrada dura de 49 a 58 ciclos, no los 44 que cuenta el núcleo. Aquí, con g->cyc todavía en el inicio, se suman
 * los que faltan.
 */
void m68k_int_ack(struct M68K_HOST *g, int level)
{
    u64 fin_iack = (g->cyc + 23u) / 10u * 10u;
    g->cyc = fin_iack + 35u - 44u;
    g->cpu.ipl = 0;
    g->est_irq_ack++;
    if (g->al_atender) g->al_atender(g, level);
    if (cps1_oraculo_activo) {
        cps1_sonido_foto(g, fin_iack);
        cps1_oraculo_irq(g, level);
    }
}
