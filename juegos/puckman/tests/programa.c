/*
 * Un programa inventado en lugar del de Pac-Man, con los gráficos y las formas de onda de su ROM. Es puckmanrun, compilado con
 * -Dpuckman_cargar_set=cargar_con_programa: el archivo (16 KB) lo dice la variable MAME_PROGRAMA, la misma de mame/programa.lua.
 */
#undef puckman_cargar_set
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "puckman_load.h"

int cargar_con_programa(Puckman *g, const char *carpeta, const char *set, char *err, size_t errn);

int cargar_con_programa(Puckman *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    if (puckman_cargar_set(g, carpeta, set, err, errn)) return 1;
    const char *ruta = getenv("MAME_PROGRAMA");
    FILE *f = ruta ? fopen(ruta, "rb") : NULL;
    const size_t n = f ? fread(g->rom, 1, PM_ROM_BLOQUE, f) : 0;
    if (f) fclose(f);
    if (n != PM_ROM_BLOQUE) {
        snprintf(err, errn, "MAME_PROGRAMA tiene que ser un archivo de 16 KB");
        return 1;
    }
    memcpy(g->rom + PM_ROM_ALTA, g->rom, PM_ROM_BLOQUE);
    return 0;
}
