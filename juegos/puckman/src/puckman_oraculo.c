/*
 * El volcado del oráculo. Ver puckman_oraculo.h y docs/ORACULO.md.
 */
#include "puckman_oraculo.h"

/* POR COMPLETAR (G2): las escrituras a los chips y las primeras lecturas de los puertos, que son el estado inicial. Lo mismo, en
 * mame/volcado_cuadros.lua */
static const OraculoObserva OBSERVA[] = {
    { 'R', "main", 0x5000, 0x50FF, 64 },
};

int puckman_oraculo_abrir(Puckman *g, const char *ruta, const char *set, u64 maximo)
{
    OraculoForma f = {
        .juego = "puckman", .set = set, .de_16_bits = 1, .nivel = 1, .vector = 0x38,
        .entrada = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha",
        .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
    };
    oraculo_region(&f, "ram", "main", PM_RAM_BASE + PM_TRABAJO, PM_RAM_TAM - PM_TRABAJO, g->ram + PM_TRABAJO, 1);
    return oraculo_abrir(ruta, &f, g, maximo);
}

void puckman_oraculo_despues(Puckman *g)
{
    if (oraculo_toca(g) && oraculo_cabe()) oraculo_muestra();
}
