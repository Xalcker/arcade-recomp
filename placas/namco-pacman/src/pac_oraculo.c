/*
 * El volcado del oráculo. Ver pac_oraculo.h y docs/ORACULO.md.
 */
#include "pac_juego.h"
#include "pac_load.h"
#include "pac_oraculo.h"

static const OraculoObserva OBSERVA[] = {
    { 'W', "main", 0x5000, 0x5007, 0 },
    { 'W', "main", 0x5040, 0x50AF, 0 },
    { 'W', "main", 0x50C0, 0x50C0, 0 },
    { 'R', "main", 0x5000, 0x50FF, 64 },        /* las primeras 64 lecturas de los puertos: el estado inicial */
};

int pac_irq_del_cuadro(const Pac *g)
{
    const u8 vector = pac_perfil(g)->vector_cuadro;
    return g->cpu.im != 2 || !vector || g->vector == vector;
}

int pac_oraculo_abrir(Pac *g, const char *ruta, const char *set, u64 maximo)
{
    OraculoForma f = {
        .juego = pac_roms.id, .set = set, .de_16_bits = 1, .nivel = 1,
        .sin_vector = 1,        /* depende del set: 0x0038 en IM 1 y, en IM 2, la que diga su tabla */
        .entrada = "moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha",
        .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
    };
    oraculo_region(&f, "video", "main", PAC_RAM_BASE + PAC_VIDEO, 0x400, g->ram + PAC_VIDEO, 1);
    oraculo_region(&f, "color", "main", PAC_RAM_BASE + PAC_COLOR, 0x400, g->ram + PAC_COLOR, 1);
    oraculo_region(&f, "ram", "main", PAC_RAM_BASE + PAC_TRABAJO, 0x400, g->ram + PAC_TRABAJO, 1);
    oraculo_region(&f, "ram_sin_pila", "main", PAC_RAM_BASE + PAC_TRABAJO, PAC_PILA_DESDE - PAC_TRABAJO, g->ram + PAC_TRABAJO, 0);
    return oraculo_abrir(ruta, &f, g, maximo);
}

void pac_oraculo_despues(Pac *g)
{
    if (oraculo_toca(g) && pac_irq_del_cuadro(g) && oraculo_cabe()) oraculo_muestra();
}
