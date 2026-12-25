/*
 * El mapa del 68000 de X-Men (nucleos/bus). Lo que no tiene dispositivo se lee como 0, como en MAME (medido con mame0289, ver
 * ficha.md).
 *
 * Registro de control (0x108000), medido en MAME 0.289: byte bajo, DI, CLK y CS de la EEPROM (bits 2, 3 y 4); byte alto, la
 * lectura de la ROM de tiles por la RAM del K052109 (bit 8) y la de sprites por el K053246 (bit 9). El puerto 0x10A004 da en
 * el bit 6 la salida de la EEPROM y en el 7 su línea de listo.
 */
#include "bus.h"
#include "xmen.h"
#include "xmen_oraculo.h"
#include "xmen_placa.h"

void xmen_puertos_en_reposo(Xmen *g)
{
    g->p1p3 = 0xFFFF;
    g->p2p4 = 0xFFFF;
    g->eeprom_puerto = 0xFFFF;
}

/* Los vectores. La lectura del vector de una IRQ (0x6C o 0x74) es el punto que se mide contra MAME */
static u16 vector_leer(Xmen *g, u32 a, u16 mascara)
{
    if (g->al_leer_vector && mascara == BUS_PALABRA && (a == 0x6Cu || a == 0x74u)) g->al_leer_vector(g, (int)(a - 0x60u) / 4);
    a &= ~1u;
    return (u16)(g->rom[a] << 8 | g->rom[a + 1]);
}

/* El vídeo necesita saber qué entradas de la paleta se escribieron alguna vez */
static void paleta_escrita(Xmen *g, u32 a, u16 dato, u16 mascara)
{
    (void)dato; (void)mascara;
    g->pal_escrita[(a - XM_PAL_BASE) >> 1] = 1;
}

/* El registro de control: la EEPROM, y las líneas de lectura de las ROM de gráficos */
static void control_escribir(Xmen *g, u32 a, u16 v, u16 mascara)
{
    (void)a;
    const u16 antes = g->control;
    g->control = (u16)((g->control & ~mascara) | (v & mascara));
    if (mascara & BUS_IMPAR) {
        er5911_di(&g->ee, (v >> 2) & 1);
        er5911_cs(&g->ee, (v >> 4) & 1, g->cyc);
        const int escribia = er5911_escribiendo(&g->ee);
        er5911_clk(&g->ee, (v >> 3) & 1, g->cyc);
        if (!escribia && er5911_escribiendo(&g->ee)) g->ee_listo_en = g->cyc + XM_EE_ESCRITURA;
    }
    if (mascara & BUS_PAR) {
        g->k052109.rmrd = (u8)((v >> 8) & 1);
        g->k053247.objcha = (u8)((v >> 9) & 1);
        /* el bit 10 pide la IRQ del Z80 en su flanco de subida */
        if (~antes & g->control & 0x0400u) xmen_sonido_aviso(g, XM_AVISO_IRQ, 0);
        /* el bit 11 a 0 calla la salida */
        if ((antes ^ g->control) & 0x0800u) xmen_sonido_aviso(g, XM_AVISO_MUDO, !(g->control & 0x0800u));
    }
}

/* K053246: cada byte es un registro */
static void k053246_escribir(Xmen *g, u32 a, u16 dato, u16 mascara)
{
    const int off = (int)((a & ~1u) - 0x108020u);
    if (mascara & BUS_PAR) k053246_write(&g->k053247, off, (u8)(dato >> 8));
    if (mascara & BUS_IMPAR) k053246_write(&g->k053247, off + 1, (u8)dato);
}

/* La ROM de sprites, por el K053246 */
static u16 k053246_leer(Xmen *g, u32 a, u16 mascara)
{
    (void)a; (void)mascara;
    return (u16)(k053246_read(&g->k053247, 0) << 8 | k053246_read(&g->k053247, 1));
}

/* K054321 (bytes impares): canales, volumen y latches; las palabras 1 y 5 no tienen nada */
static void k054321_escribir(Xmen *g, u32 a, u16 dato, u16 mascara)
{
    const int reg = (int)((a - 0x108040u) >> 1);
    if (reg == 1 || reg == 5) { bus_sin_dispositivo(g, a); return; }
    if (mascara & BUS_IMPAR) xmen_sonido_aviso(g, reg, (u8)dato);
}

/* En 0x108050, si está ocupado (nunca), y en 0x108054 el latch que deja el Z80 */
static u16 k054321_leer(Xmen *g, u32 a, u16 mascara)
{
    (void)mascara;
    switch (a & ~1u) {
    case 0x108050: return 0;
    case 0x108054:
        xmen_sonido_hasta(g, g->cyc > 4 ? g->cyc - 4 : 0);    /* antes, el Z80 hasta el instante de la lectura */
        return k321_principal_leer(&g->son.k321, 10);
    default: bus_sin_dispositivo(g, a); return 0;
    }
}

/* K053251: un registro por palabra, en el byte bajo */
static void k053251_escribir(Xmen *g, u32 a, u16 dato, u16 mascara)
{
    if (mascara & BUS_IMPAR) k053251_write(&g->k053251, (int)((a - 0x108060u) >> 1), (u8)dato);
}

static u16 p2p4_leer(Xmen *g, u32 a, u16 mascara) { (void)a; (void)mascara; return g->p2p4; }
static u16 p1p3_leer(Xmen *g, u32 a, u16 mascara) { (void)a; (void)mascara; return g->p1p3; }

static void perro_escribir(Xmen *g, u32 a, u16 dato, u16 mascara)
{
    (void)a; (void)dato; (void)mascara;
    xmen_perro(g);
}

/* El puerto de la EEPROM: start, servicio y los bits que salen del chip */
static u16 eeprom_leer(Xmen *g, u32 a, u16 mascara)
{
    (void)a; (void)mascara;
    return (u16)((g->eeprom_puerto & ~0x00C0u) | (er5911_do(&g->ee) ? 0x40u : 0) | (g->cyc >= g->ee_listo_en && er5911_rdy(&g->ee) ? 0x80u : 0));
}

/* El tile_callback: el color depende de la capa. El código es solo el byte bajo: el alto está en la RAM de vídeo extra
 * (0x4000 del K052109) y lo añade el núcleo (K052109Vista.codigo_alto) */
void xmen_tile(int capa, int banco, int color, uint8_t codigo_bajo, uint32_t *codigo, int *colsel)
{
    (void)banco;
    *codigo = codigo_bajo;
    *colsel = capa == 0 ? (color & 0xF0) >> 4 : (color & 0x7C) >> 2;
}

/* La CPU lee la ROM de tiles por la ventana del K052109 (RMRD): en X-Men el byte alto del código es el sub-banco de lectura */
static u8 leer_rom_tiles(const K052109 *k, uint16_t off)
{
    const uint32_t codigo = (uint32_t)((off & 0x1FFF) >> 5) | (uint32_t)k->romsubbank << 8;
    return k->rom ? k->rom[((codigo << 5) | (off & 0x1Fu)) & k->rom_mask] : 0;
}

/* El K052109 solo está en el byte bajo (la dirección impar): los pares se leen como 0 y no escriben */
static u16 k052109_leer(Xmen *g, u32 a, u16 mascara)
{
    (void)mascara;
    const uint16_t off = (uint16_t)((a - XM_TILES_BASE) >> 1);
    return g->k052109.rmrd ? leer_rom_tiles(&g->k052109, off) : k052109_read(&g->k052109, off, xmen_tile);
}

static void k052109_escribir(Xmen *g, u32 a, u16 dato, u16 mascara)
{
    if (!(mascara & BUS_IMPAR)) return;
    const uint16_t off = (uint16_t)((a - XM_TILES_BASE) >> 1);
    k052109_write(&g->k052109, off, (u8)dato);
    if (off == 0x1D00u && xmen_oraculo_activo) xmen_oraculo_escritura(g, a & ~1u, dato, BUS_IMPAR);
}

static const BusRango RANGOS[] = {
    BUS_ROM(0x000000, 0x0000FF, rom,        vector_leer,  NULL),
    BUS_ROM(0x000100, 0x0FFFFF, rom[0x100], NULL,         NULL),
    BUS_RAM(0x100000, 0x100FFF, spr,        NULL,         NULL),
    BUS_RAM(0x101000, 0x101FFF, ram2,       NULL,         NULL),
    BUS_RAM(0x104000, 0x104FFF, pal,        NULL,         paleta_escrita),
    BUS_ES (0x108000, 0x108001,             NULL,         control_escribir),
    BUS_ES (0x108020, 0x108027,             NULL,         k053246_escribir),
    BUS_ES (0x108040, 0x10804F,             NULL,         k054321_escribir),
    BUS_ES (0x108050, 0x108055,             k054321_leer, NULL),
    BUS_ES (0x108060, 0x10807F,             NULL,         k053251_escribir),
    BUS_ES (0x10A000, 0x10A001,             p2p4_leer,    perro_escribir),
    BUS_ES (0x10A002, 0x10A003,             p1p3_leer,    NULL),
    BUS_ES (0x10A004, 0x10A005,             eeprom_leer,  NULL),
    BUS_ES (0x10A00C, 0x10A00D,             k053246_leer, NULL),
    BUS_RAM(0x110000, 0x113FFF, ram,        NULL,         NULL),                    /* RAM de trabajo */
    BUS_ES (0x18C000, 0x197FFF,             k052109_leer, k052109_escribir),
};

/* Para el volcado, que anota lo que le toca; del K052109 solo un registro, y lo hace su función */
static void al_leer(Xmen *g, u32 a, u16 v, int bytes)
{
    if (xmen_oraculo_activo) xmen_oraculo_lectura(g, a, v, bytes);
}

static void al_escribir(Xmen *g, u32 a, u16 dato, u16 mascara)
{
    if (xmen_oraculo_activo && a < XM_TILES_BASE) xmen_oraculo_escritura(g, a & ~1u, dato, mascara);
}

const BusMapa m68k_mapa = {
    .rangos = RANGOS, .n = BUS_FILAS(RANGOS), .vacio = 0, .al_leer = al_leer, .al_escribir = al_escribir,
};

/* Instrucción RESET: en este arcade no hay un periférico que deba reiniciarse aquí (como en MAME) */
void m68k_reset_line(Xmen *g) { (void)g; }
