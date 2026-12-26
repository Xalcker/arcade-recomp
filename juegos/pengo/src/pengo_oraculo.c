/*
 * El volcado del oráculo. Ver pengo_oraculo.h y docs/ORACULO.md.
 */
#include "pengo_oraculo.h"

static const OraculoObserva OBSERVA[] = {
    { 'W', "main", 0x9000, 0x902F, 0 },
    { 'W', "main", 0x9040, 0x9047, 0 },
    { 'W', "main", 0x9070, 0x9070, 0 },
    { 'R', "main", 0x9000, 0x90FF, 64 },        /* las primeras 64 lecturas de los puertos: el estado inicial */
};

int pengo_oraculo_abrir(Pengo *g, const char *ruta, const char *set, u64 maximo)
{
    OraculoForma f = {
        .juego = "pengo", .set = set, .de_16_bits = 1, .nivel = 1, .vector = 0x38,
        .entrada = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha",
        .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
    };
    oraculo_region(&f, "video", "main", PENGO_RAM_BASE + PENGO_VIDEO, 0x400, g->ram + PENGO_VIDEO, 1);
    oraculo_region(&f, "color", "main", PENGO_RAM_BASE + PENGO_COLOR, 0x400, g->ram + PENGO_COLOR, 1);
    oraculo_region(&f, "ram", "main", PENGO_RAM_BASE + PENGO_TRABAJO, 0x800, g->ram + PENGO_TRABAJO, 1);
    oraculo_region(&f, "ram_sin_pila", "main", PENGO_RAM_BASE + PENGO_TRABAJO, PENGO_PILA_DESDE - PENGO_TRABAJO, g->ram + PENGO_TRABAJO, 0);
    return oraculo_abrir(ruta, &f, g, maximo);
}

void pengo_oraculo_despues(Pengo *g)
{
    if (oraculo_toca(g) && oraculo_cabe()) oraculo_muestra();
}
