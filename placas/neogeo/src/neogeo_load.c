/*
 * Carga de los sets de Neo Geo (ver neogeo_load.h).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "neogeo_load.h"

/* La potencia de 2 que cubre n (1 si es 0) */
static u32 potencia(u32 n)
{
    u32 p = 1;
    while (p < n) p <<= 1;
    return p;
}

/*
 * Los gráficos de los sprites, como los descodifica MAME (neosprite_optimized_device): cada bloque de 128 bytes son 16 filas de 16
 * puntos, y cada punto queda en un byte. Los C impares llevan los planos 0 y 1 y los pares, los 2 y 3, entrelazados byte a byte. El
 * resto del búfer, hasta la potencia de 2 que usa la máscara de direcciones, queda en ceros.
 */
static u8 *descodificar(const u8 *crudo, u32 tam, u32 *mascara)
{
    u32 total = 1;
    while (total < tam * 2u) total <<= 1;
    u8 *d = calloc(total, 1);
    if (!d) return NULL;
    u8 *out = d;
    for (u32 i = 0; i + 0x80u <= tam; i += 0x80u) {
        const u8 *src = crudo + i;
        for (unsigned y = 0; y < 16; y++) {
            static const unsigned MITAD[2] = { 0x40, 0x00 };
            for (int m = 0; m < 2; m++) {
                const u8 *p = src + MITAD[m] + (y << 2);
                for (unsigned x = 0; x < 8; x++)
                    *out++ = (u8)((p[3] >> x & 1) << 3 | (p[1] >> x & 1) << 2 | (p[2] >> x & 1) << 1 | (p[0] >> x & 1));
            }
        }
    }
    *mascara = total - 1u;
    return d;
}

void neogeo_descargar(Neogeo *g)
{
    free(g->sprites);
    free(g->adpcm_a);
    free(g->adpcm_b);
    g->sprites = g->adpcm_a = g->adpcm_b = NULL;
    g->sprites_mascara = g->adpcm_a_tam = g->adpcm_b_tam = 0;
}

static int es_imagen;

int neogeo_es_imagen(const Neogeo *g)
{
    (void)g;
    return es_imagen;
}

static void regiones(Neogeo *g, RomRegion r[NG_REGIONES])
{
    r[NG_REG_PROG] = (RomRegion){ g->rom, sizeof g->rom };
    r[NG_REG_BIOS] = (RomRegion){ g->bios, sizeof g->bios };
    r[NG_REG_FIJA_BIOS] = (RomRegion){ g->fija_bios, sizeof g->fija_bios };
    r[NG_REG_FIJA] = (RomRegion){ g->fija, sizeof g->fija };
    r[NG_REG_ZOOM] = (RomRegion){ g->zoom, sizeof g->zoom };
    r[NG_REG_SM1] = (RomRegion){ g->sm1, sizeof g->sm1 };
    r[NG_REG_M1] = (RomRegion){ g->m1, sizeof g->m1 };
}

int neogeo_cargar_set(Neogeo *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    const ArcadeSet *s = arcade_set(&neogeo_roms, set, err, errn);
    if (!s) return 1;
    const u32 adpcm_a = roms_fin(&neogeo_roms, s, NG_REG_ADPCM_A), adpcm_b = roms_fin(&neogeo_roms, s, NG_REG_ADPCM_B);
    const u32 sprites = roms_fin(&neogeo_roms, s, NG_REG_SPRITES);
    u8 *a = calloc(adpcm_a ? adpcm_a : 1, 1), *b = calloc(adpcm_b ? adpcm_b : 1, 1), *c = calloc(sprites ? sprites : 1, 1);
    if (!a || !b || !c) {
        free(a); free(b); free(c);
        snprintf(err, errn, "sin memoria");
        return 1;
    }
    RomRegion r[NG_REGIONES];
    regiones(g, r);
    r[NG_REG_ADPCM_A] = (RomRegion){ a, adpcm_a };
    r[NG_REG_ADPCM_B] = (RomRegion){ b, adpcm_b };
    r[NG_REG_SPRITES] = (RomRegion){ c, sprites };
    if (roms_cargar(&neogeo_roms, carpeta, set, r, NG_REGIONES, err, errn)) {
        free(a); free(b); free(c);
        return 1;
    }
    u32 mascara = 0;
    u8 *descodificados = descodificar(c, sprites, &mascara);
    free(c);
    if (!descodificados) {
        free(a); free(b);
        snprintf(err, errn, "sin memoria");
        return 1;
    }
    neogeo_descargar(g);
    g->sprites = descodificados;
    g->sprites_mascara = mascara;
    g->adpcm_a = a;
    g->adpcm_a_tam = adpcm_a;
    g->adpcm_b = b;
    g->adpcm_b_tam = adpcm_b;
    g->fija_tam = potencia(roms_fin(&neogeo_roms, s, NG_REG_FIJA));
    g->m1_tam = roms_fin(&neogeo_roms, s, NG_REG_M1);
    g->dip = 0xFF;
    es_imagen = 0;
    return 0;
}

int neogeo_cargar_imagen(Neogeo *g, const char *ruta, char *err, size_t errn)
{
    RomRegion r[NG_REGIONES] = { { 0 } };
    regiones(g, r);
    if (roms_imagen(ruta, NG_ROM_TAM, r, NG_REGIONES, err, errn)) return 1;
    memcpy(g->bios, g->rom, 0x80);      /* al encender, los vectores se leen de la BIOS: aquí son los de la imagen */
    neogeo_descargar(g);
    g->fija_tam = 1;
    g->m1_tam = 0;
    g->dip = 0xFF;
    es_imagen = 1;
    return 0;
}

u8 *neogeo_interruptor(Neogeo *g, int banco)
{
    (void)banco;        /* solo hay uno */
    return &g->dip;
}
