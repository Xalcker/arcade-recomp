/*
 * El recompilador de un juego de la placa de Pac-Man: el generador común del Z80 (nucleos/z80_gen) con lo de esta placa. Cada juego lo
 * compila con sus perfiles y su tabla de sets (puckmanrecomp). Un código generado vale para un solo set, y es código del juego: nunca se
 * versiona. `<id>recomp --ayuda` dice las opciones.
 */
#include <stdio.h>

#include "pac_juego.h"
#include "pac_load.h"
#include "z80_gen.h"

static Pac g;           /* no cabe en la pila */

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn)
{
    if (imagen ? pac_cargar_imagen(&g, imagen, err, errn) : pac_cargar_set(&g, carpeta, set, err, errn)) return 1;
    *rom = g.rom;
    *tam = sizeof g.rom;
    return 0;
}

int main(int argc, char **argv)
{
    static char programa[64];
    snprintf(programa, sizeof programa, "%srecomp", pac_roms.id);
    const Z80GenPlaca placa = {
        .programa = programa, .prefijo = "pac", .set_padre = pac_roms.id, .mapa = &z80_mapa,
        .vectores = pac_juego.vectores, .n_vectores = pac_juego.n_vectores, .cargar = cargar,
    };
    return z80_gen(argc, argv, &placa);
}
