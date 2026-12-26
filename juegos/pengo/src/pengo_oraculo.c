/*
 * El volcado del oráculo. Ver pengo_oraculo.h y docs/ORACULO.md.
 */
#include "pengo_oraculo.h"

/* POR COMPLETAR (G2): los latches, los reconocimientos de IRQ, los chips y las primeras lecturas de los puertos, que son el estado
 * inicial. Lo mismo, en mame/volcado_cuadros.lua */
static const OraculoObserva OBSERVA[] = {
    { 'R', "main", 0xA000, 0xA000 + 9u, 64 },
};

int pengo_oraculo_abrir(Pengo *g, const char *ruta, const char *set, u64 maximo)
{
    /* POR COMPLETAR (G2): en IM 2, la rutina de la IRQ del cuadro; si cambia de un set a otro, .sin_vector = 1 */
    OraculoForma f = {
        .juego = "pengo", .set = set, .de_16_bits = 1, .nivel = PENGO_IRQ_CUADRO, .vector = 0x38,
        .entrada = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha",
        .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
    };
    /* En G2, la RAM y la paleta; en G4, las de vídeo; en G5, la de la CPU de sonido. Las mismas que la ficha */
    oraculo_region(&f, "ram", "main", PENGO_RAM_BASE, PENGO_RAM_TAM, g->ram, 1);
    oraculo_region(&f, "ram_sin_pila", "main", PENGO_RAM_BASE, PENGO_PILA_DESDE - PENGO_RAM_BASE, g->ram, 0);
    return oraculo_abrir(ruta, &f, g, maximo);
}

void pengo_oraculo_despues(Pengo *g)
{
    if (oraculo_toca(g) && oraculo_cabe()) oraculo_muestra();
}
