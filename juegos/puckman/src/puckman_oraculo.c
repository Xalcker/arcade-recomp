/*
 * El volcado del oráculo. Ver puckman_oraculo.h y docs/ORACULO.md.
 */
#include "puckman_oraculo.h"

static const OraculoObserva OBSERVA[] = {
    { 'W', "main", 0x5000, 0x5007, 0 },
    { 'W', "main", 0x5040, 0x506F, 0 },
    { 'W', "main", 0x50C0, 0x50C0, 0 },
    { 'R', "main", 0x5000, 0x50FF, 64 },        /* las primeras 64 lecturas de los puertos: el estado inicial */
};

/* El 0xFA, o el 0x78 de la placa pirata, es el del arranque */
int puckman_irq_del_cuadro(const Puckman *g) { return g->cpu.im != 2 || g->vector == 0xFC; }

int puckman_oraculo_abrir(Puckman *g, const char *ruta, const char *set, u64 maximo)
{
    OraculoForma f = {
        .juego = "puckman", .set = set, .de_16_bits = 1, .nivel = 1,
        .sin_vector = 1,        /* depende del set: 0x0038 en IM 1 y 0x008D en IM 2 */
        .entrada = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha",
        .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
    };
    oraculo_region(&f, "video", "main", PM_RAM_BASE + PM_VIDEO, 0x400, g->ram + PM_VIDEO, 1);
    oraculo_region(&f, "color", "main", PM_RAM_BASE + PM_COLOR, 0x400, g->ram + PM_COLOR, 1);
    oraculo_region(&f, "ram", "main", PM_RAM_BASE + PM_TRABAJO, 0x400, g->ram + PM_TRABAJO, 1);
    oraculo_region(&f, "ram_sin_pila", "main", PM_RAM_BASE + PM_TRABAJO, PM_PILA_DESDE - PM_TRABAJO, g->ram + PM_TRABAJO, 0);
    return oraculo_abrir(ruta, &f, g, maximo);
}

void puckman_oraculo_despues(Puckman *g)
{
    if (oraculo_toca(g) && puckman_irq_del_cuadro(g) && oraculo_cabe()) oraculo_muestra();
}
