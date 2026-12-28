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
#include "cps1_qsound.h"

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
    if (plan_mandos(g)) cps1_es_vblank(g);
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
    if (oraculo_activo) oraculo_escritura(g, a & ~1u, dato, mascara);
}

/* La placa de sonido QSound (cps1_qsound.h). Los jugadores 3 y 4 van en ella */
static u16 qsound_leer_16(Cps1 *g, u32 a, u16 mascara)
{
    (void)mascara;
    if (!g->qs) { bus_sin_dispositivo(g, a); return 0; }
    if ((a & ~1u) == CPS1_QS_J3 || (a & ~1u) == CPS1_QS_J4) cruzar_cuadro(g);
    return cps1_qsound_leer(g, a);
}

static void qsound_escribir_16(Cps1 *g, u32 a, u16 dato, u16 mascara)
{
    if (!g->qs) { bus_sin_dispositivo(g, a); return; }
    cps1_qsound_escribir(g, a, dato, mascara);
    if (oraculo_activo) oraculo_escritura(g, a & ~1u, dato, mascara);
}

static const BusRango RANGOS[] = {
    BUS_ROM    (0x000000, 0x3FFFFF, rom,  NULL,    rom_escribir),
    BUS_ES     (0x800000, 0x8001FF,       es_leer, es_escribir),
    BUS_RAM    (0x900000, 0x92FFFF, vram, NULL,    NULL),
    BUS_RAM_PTR(0xE00000, 0xEFFFFF, ext,  0),                       /* la RAM extra de algunos piratas */
    BUS_ES     (CPS1_QS_BASE, CPS1_QS_FIN, qsound_leer_16, qsound_escribir_16),
    BUS_RAM_PTR(0xFEFF00, 0xFEFFFF, ext,  CPS1_EXT_TAM),
    BUS_RAM    (0xFF0000, 0xFFFFFF, ram,  NULL,    NULL),
};

static void al_leer(Cps1 *g, u32 a, u16 v, int bytes)
{
    if (oraculo_activo && g->placa) oraculo_lectura(g, a, v, bytes);
}

const BusMapa m68k_mapa = { .rangos = RANGOS, .n = BUS_FILAS(RANGOS), .vacio = 0, .al_leer = al_leer };

/* La instrucción RESET reinicia los periféricos: los que hay no tienen estado que reiniciar */
void m68k_reset_line(struct M68K_HOST *g) { (void)g; }
