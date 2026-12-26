/*
 * El volcado del oráculo en la placa konami-tmnt2. Ver kt2_oraculo.h y docs/ORACULO.md.
 */
#include <string.h>

#include "kt2_oraculo.h"
#include "kt2_sonido.h"

static u8 zram[sizeof ((Kt2 *)0)->zram];     /* la RAM del Z80 cuando el 68000 leyó el vector de la última IRQ */

/* Lo mismo que mira placas/konami-tmnt2/mame/volcado_cuadros.lua */
static const OraculoObserva OBSERVA[] = {
    { 'W', "main",  0x5C0600, 0x5C0605, 0 },    /* el K053260 y el disparo de la IRQ del Z80 */
    { 'W', "main",  0x1C0200, 0x1C0201, 0 },    /* la EEPROM */
    { 'W', "main",  0x1C0300, 0x1C0301, 0 },    /* el control */
    { 'W', "audio", 0xF800,   0xF801,   0 },
    { 'W', "audio", 0xFA00,   0xFA2F,   0 },
    { 'W', "audio", 0xFC00,   0xFC00,   0 },
    { 'R', "main",  0x1C0100, 0x1C0103, 64 },   /* las primeras lecturas de las monedas y la EEPROM */
};

int kt2_oraculo_abrir(Kt2 *g, const char *ruta, const char *set, uint64_t max_cuadros)
{
    OraculoForma f = {
        .juego = KT2_ID, .set = set, .nivel = 4,
        .vector = (u32)g->rom[0x70] << 24 | (u32)g->rom[0x71] << 16 | (u32)g->rom[0x72] << 8 | g->rom[0x73],
        .observa = OBSERVA, .n_observa = sizeof OBSERVA / sizeof OBSERVA[0],
    };
    oraculo_region(&f, "ram", "main", 0x104000, sizeof g->ram, g->ram, 1);
    oraculo_region(&f, "spr", "main", 0x180000, sizeof g->spr, g->spr, 1);
    oraculo_region(&f, "pal", "main", 0x140000, sizeof g->pal, g->pal, 1);
    oraculo_region(&f, "zram", "audio", 0xF000, sizeof zram, zram, 1);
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
