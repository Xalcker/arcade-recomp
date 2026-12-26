/*
 * El mapa del Z80 (nucleos/bus_z80): una fila por zona, en el orden del address_map de MAME. El mismo mapa lo usa el recompilador.
 *
 * La placa casi no decodifica: todo lo de 0x4000 en adelante se repite cada 0x2000 (el espejo 0xA000), y la E/S, además, cada 0x100.
 */
#include "bus_z80.h"
#include "oraculo.h"
#include "puckman_video.h"

unsigned char puckman_vector(const Puckman *g) { return g->vector; }

/* Donde no hay ningún chip habilitado, el bus se lee así (medido en los 41 sets) */
static u8 nadie(Puckman *g, u16 a) { (void)g; (void)a; return 0xBF; }

/* Los puertos son activos bajos. La palanca va cableada en otro orden: arriba, izquierda, derecha, abajo */
static u8 palanca(u8 p) { return (u8)((p & 1) | (p >> 2 & 1) << 1 | (p >> 3 & 1) << 2 | (p >> 1 & 1) << 3); }

/* 0x5000: la palanca 1, la prueba de tableros, las dos monedas y el crédito de servicio */
static u8 puerto0(Puckman *g, u16 a)
{
    (void)a;
    plan_mandos(g);
    return (u8)~(palanca(g->p1) | g->tableros << 4 | g->monedas << 5);
}

/* 0x5040: la palanca 2, que solo se usa en la mesa, el interruptor de prueba, los dos Start y el tipo de mueble */
static u8 puerto1(Puckman *g, u16 a)
{
    (void)a;
    plan_mandos(g);
    return (u8)~(palanca(g->p2) | g->servicio << 4 | g->start << 5 | g->mesa << 7);
}

static u8 interruptores1(Puckman *g, u16 a) { (void)a; return g->dsw1; }
static u8 interruptores2(Puckman *g, u16 a) { (void)g; (void)a; return 0; }

static u64 ciclo(Puckman *g)
{
    const u16 pc = g->cpu.pc;
    return z80_escritura_ciclo(&g->escritura, g->cyc, bus_z80_ver(g, pc), bus_z80_ver(g, (u16)(pc + 1)));
}

/* La memoria que se ve en la imagen */
static void ver(Puckman *g, unsigned donde, u8 antes, u64 cuando) { pacv_escribir(&g->corte, donde, antes, cuando, g->plan.fin); }
static void losetas(Puckman *g, u16 a, u8 dato) { (void)dato; ver(g, PACV_LOSETAS + (a & 0x7FFu), g->ram[a - PM_RAM_BASE], ciclo(g)); }
static void sprites(Puckman *g, u16 a, u8 dato) { (void)dato; ver(g, PACV_FORMAS + (a & 0x0Fu), g->ram[a - PM_RAM_BASE], ciclo(g)); }

static void sprites_xy(Puckman *g, u16 a, u8 dato)
{
    ver(g, PACV_LUGARES + (a & 0x0Fu), g->sprites_xy[a & 0x0F], ciclo(g));
    g->sprites_xy[a & 0x0F] = dato;
}

/* El bit de la IRQ también la reconoce: apagarlo suelta la que esté pedida */
static void latch(Puckman *g, u16 a, u8 dato)
{
    const u64 cuando = ciclo(g);
    const u8 antes = puckman_video_control(g);
    g->latch = (u8)((g->latch & ~(1u << (a & 7))) | (dato & 1u) << (a & 7));
    if (!(g->latch & 1u << PM_L_IRQ)) plan_irq_soltar(g, 1);
    if ((a & 7) == PM_L_SONIDO) wsg_salida_encender(&g->sonido, g->ondas, dato & 1, cuando);
    if ((a & 7) == PM_L_VOLTEO) ver(g, PACV_CONTROL, antes, cuando);
}

static void sonido(Puckman *g, u16 a, u8 dato) { wsg_salida_escribir(&g->sonido, g->ondas, a & 0x1Fu, dato, ciclo(g)); }
static void perro(Puckman *g, u16 a, u8 dato) { (void)a; (void)dato; plan_perro_tocar(g); }
/* La placa pirata cambia el 0xFA del arranque por 0x78 (medido en los cuatro de sus sets que usan IM 2). No suelta la IRQ */
static void vector(Puckman *g, u16 a, u8 dato) { (void)a; g->vector = g->pirata && dato == 0xFA ? 0x78 : dato; }

static const BusZ80Rango RANGOS[] = {
    BUS_Z80_ROM(0x0000, 0x3FFF, 0x0000, rom, NULL),
    BUS_Z80_RAM(0x4000, 0x47FF, 0xA000, ram[PM_VIDEO], losetas),
    BUS_Z80_ES (0x4800, 0x4BFF, 0xA000, nadie, bus_z80_nada),
    BUS_Z80_RAM(0x4C00, 0x4FEF, 0xA000, ram[PM_TRABAJO], NULL),
    BUS_Z80_RAM(0x4FF0, 0x4FFF, 0xA000, ram[PM_SPRITES], sprites),
    BUS_Z80_ES (0x5000, 0x503F, 0xAF00, puerto0, latch),
    BUS_Z80_ES (0x5040, 0x505F, 0xAF00, puerto1, sonido),
    BUS_Z80_ES (0x5060, 0x506F, 0xAF00, puerto1, sprites_xy),
    BUS_Z80_ES (0x5070, 0x507F, 0xAF00, puerto1, bus_z80_nada),
    BUS_Z80_ES (0x5080, 0x50BF, 0xAF00, interruptores1, bus_z80_nada),
    BUS_Z80_ES (0x50C0, 0x50FF, 0xAF00, interruptores2, perro),
    BUS_Z80_ROM(0x8000, 0xBFFF, 0x0000, rom[PM_ROM_ALTA], NULL),
};
static const BusZ80Rango PUERTOS[] = { BUS_Z80_ES(0x00, 0x00, 0x00, NULL, vector) };

/* Para el volcado, que anota lo que declara puckman_oraculo.c */
static void al_leer(Puckman *g, u16 a, u8 dato)
{
    if (oraculo_activo) oraculo_lectura(g, a, dato, 1);
}

static void al_escribir(Puckman *g, u16 a, u8 dato)
{
    if (oraculo_activo) oraculo_escritura8(g, a, dato);
}

const BusZ80Mapa z80_mapa = {
    .rangos = RANGOS, .n = BUS_Z80_FILAS(RANGOS), .mascara = 0xFFFF, .al_leer = al_leer, .al_escribir = al_escribir,
};
const BusZ80Mapa z80_puertos = { .rangos = PUERTOS, .n = BUS_Z80_FILAS(PUERTOS), .mascara = 0xFF };
