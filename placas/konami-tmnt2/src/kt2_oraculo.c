/*
 * El volcado del oráculo en la placa konami-tmnt2. Ver kt2_oraculo.h y docs/ORACULO.md.
 */
#include <string.h>

#include "kt2_oraculo.h"

static u8 zram_vblank[sizeof ((Kt2 *)0)->zram];   /* RAM del Z80 al empezar el último vblank */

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
    oraculo_region(&f, "zram", "audio", 0xF000, sizeof zram_vblank, zram_vblank, 1);
    for (int i = 0; i < v->n_tramos; i++)
        oraculo_region(&f, v->tramos[i].nombre, "main", 0x104000u + v->tramos[i].desde, v->tramos[i].tam,
                       g->ram + v->tramos[i].desde, 0);
    return oraculo_abrir(ruta, &f, g, max_cuadros);
}

void kt2_oraculo_vblank(Kt2 *g)
{
    if (oraculo_anota(g)) memcpy(zram_vblank, g->zram, sizeof zram_vblank);
}

void kt2_oraculo_despues(Kt2 *g)
{
    if (oraculo_toca(g) && oraculo_cabe()) oraculo_muestra();
}
