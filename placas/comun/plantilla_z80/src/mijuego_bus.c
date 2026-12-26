/*
 * El mapa del Z80 (nucleos/bus_z80): una fila por zona, en el orden del address_map de MAME. El mismo mapa lo usa el recompilador.
 */
#include "bus_z80.h"
#include "mijuego.h"
#include "oraculo.h"

static void perro_escribir(Mijuego *g, u16 a, u8 dato)
{
    (void)a; (void)dato;
    plan_perro_tocar(g);
}

/* POR COMPLETAR (G2): los puertos, bit a bit y como los lee el Z80. Aquí, un byte por jugador (activo bajo) y las monedas y los Start
 * en el quinto. Leer cualquiera que cambie con los mandos avisa con plan_mandos. Si la IRQ la suelta el juego, su reconocimiento llama a
 * plan_irq_soltar */
static u8 puerto_leer(Mijuego *g, u16 a)
{
    const unsigned n = a & 7u;
    plan_mandos(g);
    return (u8)~(n < 4 ? g->mando[n] : g->monedas | g->start << 4);
}

/* POR COMPLETAR (G1): el mapa entero. Las filas de ROM salen de la ficha; las demás direcciones son inventadas, en huecos de la ROM. En
 * G1 van las memorias, con sus espejos (la tercera columna), y en G2 la E/S */
static const BusZ80Rango RANGOS[] = {
@MAPA@
};

/* Para el volcado, que anota lo que declara mijuego_oraculo.c */
static void al_leer(Mijuego *g, u16 a, u8 dato)
{
    if (oraculo_activo) oraculo_lectura(g, a, dato, 1);
}

static void al_escribir(Mijuego *g, u16 a, u8 dato)
{
    if (oraculo_activo) oraculo_escritura8(g, a, dato);
}

const BusZ80Mapa z80_mapa = {
    /* POR COMPLETAR (G1): lo que se lee donde no hay dispositivo, medido en MAME (LECTURAS en tests/test_mijuego.py) */
    .rangos = RANGOS, .n = BUS_Z80_FILAS(RANGOS), .mascara = 0xFFFF, .vacio = 0, .al_leer = al_leer, .al_escribir = al_escribir,
};

/* POR COMPLETAR (G2): los puertos de IN y OUT, si la placa los usa: otra tabla, con BUS_Z80_ES */
const BusZ80Mapa z80_puertos = { .mascara = 0xFF };
