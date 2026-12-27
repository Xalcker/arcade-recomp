/*
 * Carga de los sets (ver puckman_load.h).
 */
#include <string.h>

#include "puckman_load.h"

static void regiones(Puckman *g, RomRegion r[PM_REGIONES])
{
    r[PM_REG_PROG]  = (RomRegion){ g->rom, sizeof g->rom };
    r[PM_REG_GFX]   = (RomRegion){ g->gfx, sizeof g->gfx };
    r[PM_REG_PROMS] = (RomRegion){ g->proms, sizeof g->proms };
    r[PM_REG_ONDAS] = (RomRegion){ g->ondas, sizeof g->ondas };
}

/* El byte v con dos bits cambiados entre sí */
static u8 cruzar(u8 v, int a, int b)
{
    const u8 distintos = (u8)((v >> a ^ v >> b) & 1u);
    return (u8)(v ^ (distintos << a | distintos << b));
}

/* La placa pirata tiene cruzadas las líneas de datos 3 y 5 del programa y, en los gráficos, las de datos 4 y 6 y las de dirección
 * 0 y 2 (medido comparando los archivos con lo que ve MAME) */
static void descruzar(Puckman *g)
{
    for (u32 i = 0; i < PM_ROM_TAM; i++) g->rom[i] = cruzar(g->rom[i], 3, 5);
    for (u32 i = 0; i < PM_GFX_TAM; i += 8) {
        u8 b[8];
        memcpy(b, g->gfx + i, sizeof b);
        for (u8 j = 0; j < 8; j++) g->gfx[i + j] = cruzar(b[cruzar(j, 0, 2)], 4, 6);
    }
}

/* La placa original no mira el bit 15 de la dirección: en 0x8000 se ve otra vez la ROM de 0x0000 */
static void repetir(Puckman *g) { memcpy(g->rom + PM_ROM_ALTA, g->rom, PM_ROM_BLOQUE); }

int puckman_cargar_set(Puckman *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    RomRegion r[PM_REGIONES];
    regiones(g, r);
    if (roms_cargar(&puckman_roms, carpeta, set, r, PM_REGIONES, err, errn)) return 1;
    const unsigned opciones = arcade_set(&puckman_roms, set, NULL, 0)->opciones;
    g->pirata = !!(opciones & PM_PLACA_PIRATA);
    if (g->pirata) descruzar(g);
    else repetir(g);
    g->dsw1 = PM_DSW1(opciones);
    return 0;
}

int puckman_cargar_imagen(Puckman *g, const char *ruta, char *err, size_t errn)
{
    RomRegion r[PM_REGIONES];
    regiones(g, r);
    if (roms_imagen(ruta, PM_ROM_BLOQUE, r, PM_REGIONES, err, errn)) return 1;
    repetir(g);
    g->pirata = 0;
    g->dsw1 = PM_DSW1(puckman_roms.sets[0].opciones);
    return 0;
}

u8 *puckman_interruptor(Puckman *g, int banco) { (void)banco; return &g->dsw1; }
