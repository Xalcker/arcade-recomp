/*
 * El mapa del Z80 (nucleos/bus_z80): una fila por zona, en el orden del address_map de MAME. El mismo mapa lo usa el recompilador.
 *
 * La placa casi no decodifica: todo lo de 0x4000 en adelante se repite cada 0x2000 (el espejo 0xA000), y la E/S, además, cada 0x100.
 */
#include "bus_z80.h"
#include "oraculo.h"
#include "pac_juego.h"
#include "pac_video.h"

unsigned char pac_vector(const Pac *g) { return g->vector; }

/* Medido en los 41 sets de Pac-Man */
const PacMapa pac_mapa = {
    .sonido = 0x40, .sprites = 0x60, .nadie = 0xBF, .irq = PAC_L_IRQ, .altavoz = PAC_L_SONIDO, .volteo = PAC_L_VOLTEO, .corridos = 3,
};

static u8 nadie(Pac *g, u16 a) { (void)a; return pac_mapa_de(g)->nadie; }

const PacMandos pac_mandos = {
    .reposo = 0xFFFF, .moneda = { PAC_IN0(0x20), PAC_IN0(0x40) }, .credito = PAC_IN0(0x80), .start = { PAC_IN1(0x20), PAC_IN1(0x40) },
    .prueba = PAC_IN1(0x10), .mesa = PAC_IN1(0x80), .tableros = PAC_IN0(0x10),
};

/* La palanca va cableada en otro orden: arriba, izquierda, derecha, abajo */
static u16 palanca(u8 p) { return (u16)((p & 1) | (p >> 2 & 1) << 1 | (p >> 3 & 1) << 2 | (p >> 1 & 1) << 3); }

/* Los dos puertos, como los lee el Z80: cada mando cambia sus líneas respecto a las del reposo */
static u16 puertos(Pac *g)
{
    const PacMandos *m = pac_mandos_de(g);
    plan_mandos(g);
    u16 v = (u16)(PAC_IN0(palanca(g->p1)) | PAC_IN1(palanca(g->p2)));
    if (g->p1 & PAC_BOTON) v |= m->boton[0];
    if (g->p2 & PAC_BOTON) v |= m->boton[1];
    if (g->monedas & 1) v |= m->moneda[0];
    if (g->monedas & 2) v |= m->moneda[1];
    if (g->monedas & 4) v |= m->credito;
    if (g->start & 1) v |= m->start[0];
    if (g->start & 2) v |= m->start[1];
    if (g->servicio) v |= m->prueba;
    if (g->mesa) v |= m->mesa;
    if (g->tableros) v |= m->tableros;
    return v ^ m->reposo;
}

static u8 puerto0(Pac *g, u16 a) { (void)a; return (u8)puertos(g); }
static u8 puerto1(Pac *g, u16 a) { (void)a; return (u8)(puertos(g) >> 8); }
static u8 interruptores1(Pac *g, u16 a) { (void)a; return g->dsw[0]; }
static u8 interruptores2(Pac *g, u16 a) { (void)a; return g->dsw[1]; }

static u64 ciclo(Pac *g)
{
    const u16 pc = g->cpu.pc;
    return z80_escritura_ciclo(&g->escritura, g->cyc, bus_z80_ver(g, pc), bus_z80_ver(g, (u16)(pc + 1)));
}

/* La memoria que se ve en la imagen */
static void ver(Pac *g, unsigned donde, u8 antes, u64 cuando) { pacv_escribir(&g->corte, donde, antes, cuando, g->plan.fin); }
static void losetas(Pac *g, u16 a, u8 dato) { (void)dato; ver(g, PACV_LOSETAS + (a & 0x7FFu), g->ram[a - PAC_RAM_BASE], ciclo(g)); }
static void sprites(Pac *g, u16 a, u8 dato) { (void)dato; ver(g, PACV_FORMAS + (a & 0x0Fu), g->ram[a - PAC_RAM_BASE], ciclo(g)); }

static void sprites_xy(Pac *g, u16 a, u8 dato)
{
    ver(g, PACV_LUGARES + (a & 0x0Fu), g->sprites_xy[a & 0x0F], ciclo(g));
    g->sprites_xy[a & 0x0F] = dato;
}

/* El bit de la IRQ también la reconoce: apagarlo suelta la que esté pedida */
static void latch(Pac *g, u16 a, u8 dato)
{
    const u64 cuando = ciclo(g);
    const u8 antes = pac_video_control(g);
    const unsigned salida = a & 7u;
    const PacMapa *m = pac_mapa_de(g);
    g->latch = (u8)((g->latch & ~(1u << salida)) | (dato & 1u) << salida);
    if (!(g->latch >> m->irq & 1)) plan_irq_soltar(g, 1);
    if (salida == m->altavoz) wsg_salida_encender(&g->sonido, g->ondas, dato & 1, cuando);
    if (salida == m->volteo) ver(g, PACV_CONTROL, antes, cuando);
}

static void sonido(Pac *g, u16 a, u8 dato) { wsg_salida_escribir(&g->sonido, g->ondas, a & 0x1Fu, dato, ciclo(g)); }
/* De 0x5040 a 0x50BF: el sonido y la posición de los sprites, donde los tenga el juego */
static void registros(Pac *g, u16 a, u8 dato)
{
    const PacMapa *m = pac_mapa_de(g);
    if ((a & 0xFFu) - m->sonido < 0x20u) sonido(g, a, dato);
    else if ((a & 0xFFu) - m->sprites < 0x10u) sprites_xy(g, a, dato);
}
static void perro(Pac *g, u16 a, u8 dato) { (void)a; (void)dato; plan_perro_tocar(g); }
/* No suelta la IRQ. Hay placas que cambian un valor por otro */
static void vector(Pac *g, u16 a, u8 dato)
{
    const PacPerfil *p = pac_perfil(g);
    (void)a;
    g->vector = dato;
    for (int i = 0; i < 2; i++) if (p->vector[i][0] && dato == p->vector[i][0]) g->vector = p->vector[i][1];
}

static const BusZ80Rango RANGOS[] = {
    BUS_Z80_ROM(0x0000, 0x3FFF, 0x0000, rom, NULL),
    BUS_Z80_RAM(0x4000, 0x47FF, 0xA000, ram[PAC_VIDEO], losetas),
    BUS_Z80_ES (0x4800, 0x4BFF, 0xA000, nadie, bus_z80_nada),
    BUS_Z80_RAM(0x4C00, 0x4FEF, 0xA000, ram[PAC_TRABAJO], NULL),
    BUS_Z80_RAM(0x4FF0, 0x4FFF, 0xA000, ram[PAC_SPRITES], sprites),
    BUS_Z80_ES (0x5000, 0x503F, 0xAF00, puerto0, latch),
    BUS_Z80_ES (0x5040, 0x507F, 0xAF00, puerto1, registros),
    BUS_Z80_ES (0x5080, 0x50BF, 0xAF00, interruptores1, registros),
    BUS_Z80_ES (0x50C0, 0x50FF, 0xAF00, interruptores2, perro),
    BUS_Z80_ROM(0x8000, 0xBFFF, 0x0000, rom[PAC_ROM_ALTA], NULL),
};
static const BusZ80Rango PUERTOS[] = { BUS_Z80_ES(0x00, 0x00, 0x00, NULL, vector) };

/* Para el volcado, que anota lo que declara pac_oraculo.c */
static void al_leer(Pac *g, u16 a, u8 dato)
{
    if (oraculo_activo) oraculo_lectura(g, a, dato, 1);
}

static void al_escribir(Pac *g, u16 a, u8 dato)
{
    if (oraculo_activo) oraculo_escritura8(g, a, dato);
}

const BusZ80Mapa z80_mapa = {
    .rangos = RANGOS, .n = BUS_Z80_FILAS(RANGOS), .mascara = 0xFFFF, .al_leer = al_leer, .al_escribir = al_escribir,
};
const BusZ80Mapa z80_puertos = { .rangos = PUERTOS, .n = BUS_Z80_FILAS(PUERTOS), .mascara = 0xFF };
