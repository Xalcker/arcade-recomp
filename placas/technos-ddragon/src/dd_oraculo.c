/*
 * El volcado del oráculo en la placa technos-ddragon. Ver dd_oraculo.h y docs/ORACULO.md.
 */
#include "dd_oraculo.h"

/* El control, los scrolls y lo que pide. Un juego puede poner otra cosa en su dd_juego.h */
#ifndef DD_OBSERVA_CONTROL
#define DD_OBSERVA_CONTROL { 'W', "main", 0x3808, 0x380F, 0 },
#endif

static const OraculoObserva OBSERVA[] = {
    DD_OBSERVA_CONTROL
    { 'R', "main", 0x380B, 0x380F, 0 },         /* que también se pide leyendo */
    { 'R', "main", 0x3800, 0x3804, 64 },        /* las primeras lecturas de los puertos: el estado inicial */
    DD_OBSERVA
};

int dd_oraculo_abrir(Dd *g, const char *ruta, const char *set, u64 maximo)
{
    OraculoForma f = {
        .juego = DD_ID, .set = set, .de_16_bits = 1, .nivel = M9_LA_NMI,
        .vector = (u32)m6809_ver(g, 0xFFFC) << 8 | m6809_ver(g, 0xFFFD),
        .entrada = "moneda 1, start 1 y P1 con la regla de la ficha",
        .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
    };
    oraculo_region(&f, "ram", "main", 0, sizeof g->ram, g->ram, 1);
    oraculo_region(&f, "paleta", "main", DD_PAL_DIR, sizeof g->pal, g->pal, 1);
    oraculo_region(&f, "texto", "main", 0x1800, sizeof g->texto, g->texto, 1);
    oraculo_region(&f, "sprites", "main", 0x2800, sizeof g->spr, g->spr, 1);
    oraculo_region(&f, "fondo", "main", 0x3000, sizeof g->fondo, g->fondo, 1);
    dd_oraculo_del_juego(&f, g);
    return oraculo_abrir(ruta, &f, g, maximo);
}

void dd_oraculo_despues(Dd *g)
{
    if (oraculo_toca(g) && oraculo_cabe()) oraculo_muestra();
}
