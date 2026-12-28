/*
 * Carga de los sets (ver pac_load.h).
 */
#include <string.h>

#include "pac_juego.h"
#include "pac_load.h"

static void regiones(Pac *g, RomRegion r[PAC_REGIONES])
{
    r[PAC_REG_PROG]  = (RomRegion){ g->rom, sizeof g->rom };
    r[PAC_REG_GFX]   = (RomRegion){ g->gfx, sizeof g->gfx };
    r[PAC_REG_PROMS] = (RomRegion){ g->proms, sizeof g->proms };
    r[PAC_REG_ONDAS] = (RomRegion){ g->ondas, sizeof g->ondas };
}

/* Endereza una región con los cables cruzados (pac_juego.h) */
static void enderezar(u8 *rom, u32 tam, const PacCables *c)
{
    const u32 grupo = c->grupo ? c->grupo : 1;
    for (u32 i = 0; i < tam; i += grupo) {
        u8 b[sizeof c->orden];
        memcpy(b, rom + i, grupo);
        for (u32 j = 0; j < grupo; j++) {
            u8 dato = 0;
            for (int k = 0; k < 8; k++) dato |= (u8)((b[grupo > 1 ? c->orden[j] : 0] >> c->bit[k] & 1) << k);
            rom[i + j] = dato;
        }
    }
}

/* La placa original no mira el bit 15 de la dirección: en 0x8000 se ve otra vez la ROM de 0x0000 */
static void repetir(Pac *g) { memcpy(g->rom + PAC_ROM_ALTA, g->rom, PAC_ROM_BLOQUE); }

u8 pac_perfil_de(const char *set)
{
    const size_t n = strlen(set);
    for (int i = 0; i < pac_juego.n_perfiles; i++) {
        const char *s = pac_juego.perfiles[i].sets;
        while (s && *s) {
            const size_t largo = strcspn(s, " ");
            if (largo == n && !memcmp(s, set, n)) return (u8)i;
            s += largo + strspn(s + largo, " ");
        }
    }
    return 0;
}

static const PacPerfil *poner_perfil(Pac *g, u8 cual)
{
    g->perfil = cual;
    g->dsw1 = pac_juego.perfiles[cual].dsw1;
    return pac_perfil(g);
}

int pac_cargar_set(Pac *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    RomRegion r[PAC_REGIONES];
    regiones(g, r);
    if (roms_cargar(&pac_roms, carpeta, set, r, PAC_REGIONES, err, errn)) return 1;
    const PacPerfil *p = poner_perfil(g, pac_perfil_de(set));
    if (p->programa) enderezar(g->rom, sizeof g->rom, p->programa);
    if (p->gfx) enderezar(g->gfx, sizeof g->gfx, p->gfx);
    if (!p->rom_alta) repetir(g);
    return 0;
}

int pac_cargar_imagen(Pac *g, const char *ruta, char *err, size_t errn)
{
    RomRegion r[PAC_REGIONES];
    regiones(g, r);
    if (roms_imagen(ruta, PAC_ROM_BLOQUE, r, PAC_REGIONES, err, errn)) return 1;
    repetir(g);
    poner_perfil(g, pac_perfil_de(pac_roms.sets[0].set));
    return 0;
}

u8 *pac_interruptor(Pac *g, int banco) { (void)banco; return &g->dsw1; }
