/*
 * El volcado del oráculo en la placa konami-tmnt2. Ver kt2_oraculo.h y docs/ORACULO.md.
 */
#include <string.h>

#include "kt2_oraculo.h"
#include "kt2_sonido.h"

static u8 zram[sizeof ((Kt2 *)0)->zram];     /* la RAM del Z80 cuando el 68000 leyó el vector de la última IRQ */

int kt2_oraculo_abrir(Kt2 *g, const char *ruta, const char *set, uint64_t max_cuadros)
{
    const Kt2Volcado *v = &kt2_volcado;
    OraculoForma f = {
        .juego = KT2_ID, .set = set, .programa = v->programa, .nivel = 4, .sin_vector = v->sin_vector,
        .vector = (u32)g->rom[0x70] << 24 | (u32)g->rom[0x71] << 16 | (u32)g->rom[0x72] << 8 | g->rom[0x73],
        .nota = v->nota, .entrada = v->entrada, .observa = v->observa, .n_observa = v->n_observa,
    };
    oraculo_region(&f, "ram", "main", 0x104000, sizeof g->ram, g->ram, 1);
    oraculo_region(&f, "spr", "main", 0x180000, sizeof g->spr, g->spr, 1);
    oraculo_region(&f, "pal", "main", 0x140000, sizeof g->pal, g->pal, 1);
    oraculo_region(&f, "zram", "audio", 0xF000, sizeof zram, zram, 1);
    for (int i = 0; i < v->n_tramos; i++)
        oraculo_region(&f, v->tramos[i].nombre, "main", 0x104000u + v->tramos[i].desde, v->tramos[i].tam,
                       g->ram + v->tramos[i].desde, 0);
    return oraculo_abrir(ruta, &f, g, max_cuadros);
}

/* El 68000 lee el vector 17 ciclos después de que termina el reconocimiento (medido en MAME) */
void kt2_oraculo_iack(Kt2 *g, uint64_t fin_iack)
{
    if (oraculo_anota(g)) kt2_sonido_foto(g, fin_iack + 17u, zram);
}

void kt2_oraculo_despues(Kt2 *g)
{
    if (oraculo_toca(g) && oraculo_cabe()) oraculo_muestra();
}
