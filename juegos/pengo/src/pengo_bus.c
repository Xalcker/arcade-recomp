/*
 * El mapa del Z80 (nucleos/bus_z80): una fila por zona, en el orden del address_map de MAME. El mismo mapa lo usa el recompilador.
 */
#include "bus_z80.h"
#include "pengo.h"
#include "oraculo.h"

static void perro_escribir(Pengo *g, u16 a, u8 dato)
{
    (void)a; (void)dato;
    plan_perro_tocar(g);
}

/* POR COMPLETAR (G2): los puertos, bit a bit y como los lee el Z80. Aquí, un byte por jugador (activo bajo) y las monedas y los Start
 * en el quinto. Si la IRQ la suelta el juego, su reconocimiento llama a plan_irq_soltar */
static u8 puerto_leer(Pengo *g, u16 a)
{
    const unsigned n = a & 7u;
    return (u8)~(n < 4 ? g->mando[n] : g->monedas | g->start << 4);
}

/* POR COMPLETAR (G1): el mapa entero. Las filas de ROM salen de la ficha; las demás direcciones son inventadas, en huecos de la ROM. En
 * G1 van las memorias, con sus espejos (la tercera columna), y en G2 la E/S */
static const BusZ80Rango RANGOS[] = {
    BUS_Z80_ROM(0x0000, 0x7FFF, 0x0000, rom, NULL),
    BUS_Z80_RAM(PENGO_RAM_BASE, PENGO_RAM_BASE + PENGO_RAM_TAM - 1u, 0x0000, ram, NULL),
    BUS_Z80_ES (0x9000, 0x9000, 0x0000, NULL, perro_escribir),
    BUS_Z80_ES (0xA000, 0xA004, 0x0000, puerto_leer, NULL),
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
    /* POR COMPLETAR (G1): lo que se lee donde no hay dispositivo, medido en MAME (LECTURAS en tests/test_pengo.py) */
    .rangos = RANGOS, .n = BUS_Z80_FILAS(RANGOS), .mascara = 0xFFFF, .vacio = 0, .al_leer = al_leer, .al_escribir = al_escribir,
};

/* POR COMPLETAR (G2): los puertos de IN y OUT, si la placa los usa: otra tabla, con BUS_Z80_ES */
const BusZ80Mapa z80_puertos = { .mascara = 0xFF };
