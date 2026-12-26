/*
 * El mapa del 68000 (nucleos/bus): una fila por zona, en el orden del address_map de MAME. El mismo mapa lo usa el recompilador.
 */
#include "bus.h"
#include "mijuego.h"
#include "oraculo.h"

/* Los vectores. Para medir la IRQ: la lectura de su vector */
static u16 vector_leer(Mijuego *g, u32 a, u16 mascara)
{
    if (g->al_leer_vector && mascara == BUS_PALABRA && a >= 0x64u && a <= 0x7Cu && !(a & 3)) g->al_leer_vector(g, (int)(a - 0x60u) / 4);
    a &= ~1u;
    return (u16)(g->rom[a] << 8 | g->rom[a + 1]);
}

static void perro_escribir(Mijuego *g, u32 a, u16 dato, u16 mascara)
{
    (void)a; (void)dato; (void)mascara;
    plan_perro_tocar(g);
}

/* POR COMPLETAR (G2): los puertos, bit a bit y como los lee el 68000. Aquí, una palabra por jugador (activa baja) y las monedas y
 * los Start en la quinta. Leer cualquiera que cambie con los mandos avisa con plan_mandos. Si una IRQ la suelta el juego, su
 * reconocimiento llama a plan_irq_soltar */
static u16 puerto_leer(Mijuego *g, u32 a, u16 mascara)
{
    (void)mascara;
    const unsigned n = (a & 0xEu) >> 1;
    plan_mandos(g);
    return (u16)~(n < 4 ? g->mando[n] : g->monedas | g->start << 4);
}

/* POR COMPLETAR (G1): el mapa entero. Estas direcciones son inventadas; en G1 van la ROM y las memorias, y en G2 la E/S */
static const BusRango RANGOS[] = {
    BUS_ROM(0x000000, 0x0000BF, rom,       vector_leer, NULL),
    BUS_ROM(0x0000C0, MIJUEGO_ROM_TAM - 1u, rom[0xC0], NULL, NULL),
    BUS_RAM(MIJUEGO_RAM_BASE, MIJUEGO_RAM_BASE + MIJUEGO_RAM_TAM - 1u, ram, NULL, NULL),
    BUS_ES (@PERRO@, @PERRO@ + 1u, NULL, perro_escribir),
    BUS_ES (@PUERTOS@, @PUERTOS@ + 9u, puerto_leer, NULL),
};

/* Para el volcado, que anota lo que declara mijuego_oraculo.c */
static void al_leer(Mijuego *g, u32 a, u16 v, int bytes)
{
    if (oraculo_activo) oraculo_lectura(g, a, v, bytes);
}

static void al_escribir(Mijuego *g, u32 a, u16 dato, u16 mascara)
{
    if (oraculo_activo) oraculo_escritura(g, a & ~1u, dato, mascara);
}

const BusMapa m68k_mapa = {
    /* POR COMPLETAR (G1): lo que se lee donde no hay dispositivo, medido en MAME (LECTURAS en tests/test_mijuego.py) */
    .rangos = RANGOS, .n = BUS_FILAS(RANGOS), .vacio = 0, .al_leer = al_leer, .al_escribir = al_escribir,
};

/* POR COMPLETAR (G2): la instrucción RESET, si la placa reinicia algún chip con ella */
void m68k_reset_line(Mijuego *g) { (void)g; }
