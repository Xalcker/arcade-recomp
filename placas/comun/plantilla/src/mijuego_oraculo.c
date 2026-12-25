/*
 * El volcado del oráculo. Ver mijuego_oraculo.h y docs/ORACULO.md.
 */
#include "mijuego_oraculo.h"

/* POR COMPLETAR (G2): los latches, los reconocimientos de IRQ, los chips y las primeras lecturas de los puertos, que son el estado
 * inicial. Lo mismo, en mame/volcado_cuadros.lua */
static const OraculoObserva OBSERVA[] = {
    { 'R', "main", @PUERTOS@, @PUERTOS@ + 9u, 64 },
};

int mijuego_oraculo_abrir(Mijuego *g, const char *ruta, const char *set, u64 maximo)
{
    const u8 *v = &g->rom[(24 + MIJUEGO_IRQ_CUADRO) * 4];
    OraculoForma f = {
        .juego = "mijuego", .set = set, .nivel = MIJUEGO_IRQ_CUADRO,
        .vector = (u32)v[0] << 24 | (u32)v[1] << 16 | (u32)v[2] << 8 | v[3],
        .entrada = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha",
        .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
    };
    /* En G2, la RAM y la paleta; en G4, las de vídeo; en G5, la de la CPU de sonido. Las mismas que la ficha */
    oraculo_region(&f, "ram", "main", MIJUEGO_RAM_BASE, MIJUEGO_RAM_TAM, g->ram, 1);
    oraculo_region(&f, "ram_sin_pila", "main", MIJUEGO_RAM_BASE, MIJUEGO_PILA_DESDE - MIJUEGO_RAM_BASE, g->ram, 0);
    return oraculo_abrir(ruta, &f, g, maximo);
}

void mijuego_oraculo_despues(Mijuego *g)
{
    if (oraculo_toca(g) && oraculo_cabe()) oraculo_muestra();
}
