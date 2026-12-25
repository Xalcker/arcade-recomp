/*
 * Carga de los sets (ver mijuego_load.h). Lo que la placa hace con las ROM ya cargadas (descifrar, decodificar gráficos, poner los
 * interruptores de fábrica) va aquí, después de roms_cargar; lo que un set tiene distinto, en los bits de ArcadeSet.opciones.
 */
#include "mijuego_load.h"

static void regiones(Mijuego *g, RomRegion r[MIJUEGO_REGIONES])
{
@REGIONES_CARGA@
}

int mijuego_cargar_set(Mijuego *g, const char *carpeta, const char *set, char *err, size_t errn)
{
    RomRegion r[MIJUEGO_REGIONES];
    regiones(g, r);
    return roms_cargar(&mijuego_roms, carpeta, set, r, MIJUEGO_REGIONES, err, errn);
}

int mijuego_cargar_imagen(Mijuego *g, const char *ruta, char *err, size_t errn)
{
    RomRegion r[MIJUEGO_REGIONES];
    regiones(g, r);
    return roms_imagen(ruta, MIJUEGO_ROM_TAM, r, MIJUEGO_REGIONES, err, errn);
}
