/*
 * El mapa del Z80 (nucleos/bus_z80): una fila por zona, en el orden del address_map de MAME. El mismo mapa lo usa el recompilador.
 *
 * No hay espejos: fuera de estas filas se lee 0 y no se escribe nada. Tampoco usa los puertos de IN y OUT.
 */
#include "bus_z80.h"
#include "oraculo.h"
#include "pengo_video.h"

/* Los puertos son activos bajos: el mando (la palanca en los bits 0-3 y el botón en el 7) y, en medio, las monedas o los Start */
static u8 mando(u8 p) { return (u8)((p & 0x0F) | (p >> 4 & 1) << 7); }
static u8 puerto0(Pengo *g, u16 a) { (void)a; plan_mandos(g); return (u8)~(mando(g->p1) | g->monedas << 4); }
static u8 puerto1(Pengo *g, u16 a) { (void)a; plan_mandos(g); return (u8)~(mando(g->p2) | g->servicio << 4 | g->start << 5); }
static u8 interruptores1(Pengo *g, u16 a) { (void)a; return g->dsw1; }
static u8 interruptores2(Pengo *g, u16 a) { (void)a; return g->dsw2; }

static u64 ciclo(Pengo *g)
{
    const u16 pc = g->cpu.pc;
    return z80_escritura_ciclo(&g->escritura, g->cyc, bus_z80_ver(g, pc), bus_z80_ver(g, (u16)(pc + 1)));
}

/* La memoria que se ve en la imagen */
static void ver(Pengo *g, unsigned donde, u8 antes, u64 cuando) { pacv_escribir(&g->corte, donde, antes, cuando, g->plan.fin); }
static void losetas(Pengo *g, u16 a, u8 dato) { (void)dato; ver(g, PACV_LOSETAS + (a & 0x7FFu), g->ram[a - PENGO_RAM_BASE], ciclo(g)); }
static void sprites(Pengo *g, u16 a, u8 dato) { (void)dato; ver(g, PACV_FORMAS + (a & 0x0Fu), g->ram[a - PENGO_RAM_BASE], ciclo(g)); }

static void sprites_xy(Pengo *g, u16 a, u8 dato)
{
    ver(g, PACV_LUGARES + (a & 0x0Fu), g->sprites_xy[a & 0x0F], ciclo(g));
    g->sprites_xy[a & 0x0F] = dato;
}

/* El bit de la IRQ también la reconoce: apagarlo suelta la que esté pedida */
static void latch(Pengo *g, u16 a, u8 dato)
{
    const u64 cuando = ciclo(g);
    const u8 antes = pengo_video_control(g);
    g->latch = (u8)((g->latch & ~(1u << (a & 7))) | (dato & 1u) << (a & 7));
    if (!(g->latch & 1u << PENGO_L_IRQ)) plan_irq_soltar(g, 1);
    if ((a & 7) == PENGO_L_SONIDO) wsg_salida_encender(&g->sonido, g->ondas, dato & 1, cuando);
    if (pengo_video_control(g) != antes) ver(g, PACV_CONTROL, antes, cuando);
}

static void sonido(Pengo *g, u16 a, u8 dato) { wsg_salida_escribir(&g->sonido, g->ondas, a & 0x1Fu, dato, ciclo(g)); }
static void perro(Pengo *g, u16 a, u8 dato) { (void)a; (void)dato; plan_perro_tocar(g); }

static const BusZ80Rango RANGOS[] = {
    BUS_Z80_ROM(0x0000, 0x7FFF, 0x0000, rom, NULL),
    BUS_Z80_RAM(0x8000, 0x87FF, 0x0000, ram[PENGO_VIDEO], losetas),
    BUS_Z80_RAM(0x8800, 0x8FEF, 0x0000, ram[PENGO_TRABAJO], NULL),
    BUS_Z80_RAM(0x8FF0, 0x8FFF, 0x0000, ram[PENGO_SPRITES], sprites),
    BUS_Z80_ES (0x9000, 0x901F, 0x0000, interruptores2, sonido),
    BUS_Z80_ES (0x9020, 0x902F, 0x0000, interruptores2, sprites_xy),
    BUS_Z80_ES (0x9030, 0x903F, 0x0000, interruptores2, bus_z80_nada),
    BUS_Z80_ES (0x9040, 0x9047, 0x0000, interruptores1, latch),
    BUS_Z80_ES (0x9048, 0x906F, 0x0000, interruptores1, bus_z80_nada),
    BUS_Z80_ES (0x9070, 0x9070, 0x0000, interruptores1, perro),
    BUS_Z80_ES (0x9071, 0x907F, 0x0000, interruptores1, bus_z80_nada),
    BUS_Z80_ES (0x9080, 0x90BF, 0x0000, puerto1, bus_z80_nada),
    BUS_Z80_ES (0x90C0, 0x90FF, 0x0000, puerto0, bus_z80_nada),
};

/* Para el volcado, que anota lo que declara pengo_oraculo.c */
static void al_leer(Pengo *g, u16 a, u8 dato)
{
    if (oraculo_activo) oraculo_lectura(g, a, dato, 1);
}

static void al_escribir(Pengo *g, u16 a, u8 dato)
{
    if (oraculo_activo) oraculo_escritura8(g, a, dato);
}

const BusZ80Mapa z80_mapa = {
    .rangos = RANGOS, .n = BUS_Z80_FILAS(RANGOS), .mascara = 0xFFFF, .al_leer = al_leer, .al_escribir = al_escribir,
};
const BusZ80Mapa z80_puertos = { .mascara = 0xFF };
