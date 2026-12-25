/*
 * El mapa del 68000 en CPS1 (nucleos/bus; ver cps1.h). Lo que no tiene dispositivo se lee como 0 y lo escrito se descarta,
 * como en MAME 0.289 (medido con placas/cps1/mame/volcar_regiones.lua).
 *
 * El mapa y los valores salen de cps1.cpp de MAME, leídos como referencia, y de la placa de SF2Recomp (Xalcker/SF2Recomp,
 * runtime/mem.c, del mismo titular).
 */
#include "bus.h"
#include "cps1.h"
#include "cps1_es.h"
#include "cps1_oraculo.h"
#include "cps1_placa.h"
#include "cps1_sonido.h"
#include "m68k_tiempo.h"

/* La ROM no se escribe, pero aquí el intento cuenta como sin dispositivo */
static void rom_escribir(Cps1 *g, u32 a, u16 dato, u16 mascara)
{
    (void)dato; (void)mascara;
    bus_sin_dispositivo(g, a);
}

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

/* La E/S es de cada set (cps1_es.h): sin perfil no hay nada */
static u16 es_leer(Cps1 *g, u32 a, u16 mascara)
{
    (void)mascara;
    if (!g->placa) { bus_sin_dispositivo(g, a); return 0; }
    cruzar_cuadro(g);
    return cps1_es_leer(g, (a - CPS1_ES_BASE) & ~1u);
}

static void es_escribir(Cps1 *g, u32 a, u16 dato, u16 mascara)
{
    if (!g->placa) { bus_sin_dispositivo(g, a); return; }
    cps1_es_escribir(g, (a - CPS1_ES_BASE) & ~1u, dato, mascara);
    if (cps1_oraculo_activo) cps1_oraculo_escritura(g, a & ~1u, dato, mascara);
}

static const BusRango RANGOS[] = {
    BUS_ROM    (0x000000, 0x3FFFFF, rom,  NULL,    rom_escribir),
    BUS_ES     (0x800000, 0x8001FF,       es_leer, es_escribir),
    BUS_RAM    (0x900000, 0x92FFFF, vram, NULL,    NULL),
    BUS_RAM_PTR(0xE00000, 0xEFFFFF, ext,  0),                       /* la RAM extra de algunos piratas */
    BUS_RAM_PTR(0xFEFF00, 0xFEFFFF, ext,  CPS1_EXT_TAM),
    BUS_RAM    (0xFF0000, 0xFFFFFF, ram,  NULL,    NULL),
};

static void al_leer(Cps1 *g, u32 a, u16 v, int bytes)
{
    if (cps1_oraculo_activo && g->placa) cps1_oraculo_lectura(g, a, v, bytes);
}

const BusMapa m68k_mapa = { .rangos = RANGOS, .n = BUS_FILAS(RANGOS), .vacio = 0, .al_leer = al_leer };

/* La instrucción RESET reinicia los periféricos: los que hay no tienen estado que reiniciar */
void m68k_reset_line(struct M68K_HOST *g) { (void)g; }

/* El CPU atiende la IRQ de vblank: la placa la retira (hasta entonces queda pedida). Es por autovector: espera al reloj E */
void m68k_int_ack(struct M68K_HOST *g, int level)
{
    u64 fin_iack = m68k_reloj_e(g->cyc);
    g->cyc = m68k_ciclo_tras_iack(fin_iack);
    g->cpu.ipl = 0;
    g->est_irq_ack++;
    if (g->al_atender) g->al_atender(g, level);
    if (cps1_oraculo_activo) {
        cps1_sonido_foto(g, fin_iack);
        cps1_oraculo_irq(g, level);
    }
}
