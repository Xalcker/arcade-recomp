/*
 * El mapa del 68000 de la placa konami-tmnt2 (nucleos/bus), según tmnt2_main_map y ssriders_main_map de MAME
 * (src/mame/konami/tmnt2.cpp). Lo que hace cada chip está en kt2_io.c. Lo que no tiene dispositivo se lee como 0 (medido en
 * MAME con los dos juegos) y se cuenta en `unmapped`.
 */
#include "bus.h"
#include "kt2.h"
#include "kt2_io.h"
#include "kt2_oraculo.h"

#define PROT_FIN (0x1C0800u + KT2_PROT_BYTES - 1u)

/* Lo que el volcado ve de una escritura */
static void escritura(Kt2 *g, u32 a, u16 dato, u16 mascara)
{
    if (oraculo_activo) oraculo_escritura(g, a & ~1u, dato, mascara);
}

/* Los vectores. Para medir la IRQ: la lectura de su vector */
static u16 vector_leer(Kt2 *g, u32 a, u16 mascara)
{
    if (g->al_leer_vector && mascara == BUS_PALABRA && a == 0x70u) g->al_leer_vector(g, 4);
    a &= ~1u;
    return (u16)(g->rom[a] << 8 | g->rom[a + 1]);
}

static const BusRango RANGOS[] = {
    BUS_ROM(0x000000, 0x0000BF, rom,         vector_leer,      NULL),
    BUS_ROM(0x0000C0, KT2_ROM_TAM - 1u, rom[0xC0], NULL,       NULL),
    BUS_RAM(0x104000, 0x107FFF, ram,         NULL,             NULL),                    /* RAM principal */
    BUS_RAM(0x140000, 0x140FFF, pal,         NULL,             NULL),
    BUS_RAM(0x180000, 0x183FFF, spr,         NULL,             NULL),                    /* sprites */
    BUS_ES (0x1C0000, 0x1C0007,              kt2_mandos_leer,  kt2_nada_escribir),       /* P1-P4 */
    BUS_ES (0x1C0100, 0x1C0101,              kt2_monedas_leer, kt2_nada_escribir),
    BUS_ES (0x1C0102, 0x1C0103,              kt2_eeprom_leer,  kt2_nada_escribir),
    BUS_ES (0x1C0200, 0x1C0201,              kt2_nada_leer,    kt2_eeprom_escribir),     /* EEPROM y gráficos */
    BUS_ES (0x1C0300, 0x1C0301,              kt2_nada_leer,    kt2_control_escribir),    /* monedas, RMRD, atenuación */
    BUS_ES (0x1C0400, 0x1C0401,              kt2_perro_leer,   kt2_perro_escribir),
    BUS_RAM(0x1C0500, 0x1C057F, ram1c,       NULL,             NULL),
    BUS_ES (0x1C0800, PROT_FIN,              kt2_proteccion_leer, kt2_proteccion_escribir),
    BUS_ES (0x5A0000, 0x5A001F,              kt2_k053244_leer, kt2_k053244_escribir),
    BUS_ES (0x5C0600, 0x5C0603,              kt2_k053260_leer, kt2_k053260_escribir),
    BUS_ES (0x5C0604, 0x5C0605,              kt2_nada_leer,    kt2_kludge_escribir),     /* la IRQ del Z80 */
    BUS_ES (0x5C0700, 0x5C071F,              kt2_nada_leer,    kt2_k053251_escribir),
    BUS_ES (0x600000, 0x603FFF,              kt2_k052109_leer, kt2_k052109_escribir),
};

static void al_leer(Kt2 *g, u32 a, u16 v, int bytes)
{
    if (oraculo_activo) oraculo_lectura(g, a, v, bytes);
}

const BusMapa m68k_mapa = {
    .rangos = RANGOS, .n = BUS_FILAS(RANGOS), .vacio = 0, .al_leer = al_leer, .al_escribir = escritura,
};

/* Instrucción RESET: en estos arcades no hay un periférico que deba reiniciarse aquí (como en MAME) */
void m68k_reset_line(Kt2 *g) { (void)g; }
