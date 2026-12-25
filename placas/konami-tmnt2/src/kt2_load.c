/*
 * Carga de los sets de la placa konami-tmnt2 (ver kt2_load.h). Cada función pide solo sus regiones: las demás quedan con
 * tamaño 0, y el cargador no busca sus archivos.
 */
#include "kt2_load.h"

int kt2_controles_de_set(const char *set, int *jugadores, int *start)
{
    const RomSet *s = roms_set(&kt2_roms, set, NULL, 0);
    if (!s) return 1;
    *jugadores = s->opciones & KT2_2_JUGADORES ? 2 : 4;
    *start = (s->opciones & KT2_CON_START) != 0;
    return 0;
}

int kt2_cargar_set(Kt2 *g, const char *carpeta, const char *set, u8 eeprom[KT2_EEPROM_TAM], char *err, size_t errn)
{
    RomRegion r[KT2_REGIONES] = { { 0, 0 } };
    r[KT2_REG_PROG]     = (RomRegion){ g->rom, sizeof g->rom };
    r[KT2_REG_Z80]      = (RomRegion){ g->zrom, sizeof g->zrom };
    r[KT2_REG_MUESTRAS] = (RomRegion){ g->kmuestras, sizeof g->kmuestras };
    if (eeprom) r[KT2_REG_EEPROM] = (RomRegion){ eeprom, KT2_EEPROM_TAM };
    return roms_cargar(&kt2_roms, carpeta, set, r, KT2_REGIONES, err, errn);
}

int kt2_cargar_programa(Kt2 *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    RomRegion r[KT2_REGIONES] = { { 0, 0 } };
    r[KT2_REG_PROG] = (RomRegion){ g->rom, sizeof g->rom };
    return roms_cargar(&kt2_roms, carpeta, set, r, KT2_REGIONES, err, errn);
}

int kt2_cargar_imagen(Kt2 *g, const char *ruta, char *err, size_t errn)
{
    RomRegion r[KT2_REGIONES] = { { 0, 0 } };
    r[KT2_REG_PROG]     = (RomRegion){ g->rom, sizeof g->rom };
    r[KT2_REG_Z80]      = (RomRegion){ g->zrom, sizeof g->zrom };
    r[KT2_REG_MUESTRAS] = (RomRegion){ g->kmuestras, sizeof g->kmuestras };
    return roms_imagen(ruta, KT2_ROM_DATOS, r, KT2_REGIONES, err, errn);
}

int kt2_cargar_graficos(const char *carpeta, const char *set, u8 *tiles, u8 *sprites, char *err, size_t errn)
{
    RomRegion r[KT2_REGIONES] = { { 0, 0 } };
    r[KT2_REG_TILES]   = (RomRegion){ tiles, KT2_TILES_TAM };
    r[KT2_REG_SPRITES] = (RomRegion){ sprites, KT2_SPRITES_TAM };
    return roms_cargar(&kt2_roms, carpeta, set, r, KT2_REGIONES, err, errn);
}
