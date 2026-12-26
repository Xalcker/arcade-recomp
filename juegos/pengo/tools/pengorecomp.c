/*
 * pengorecomp: el recompilador, el generador común del Z80 (nucleos/z80_gen) con lo de esta placa. Un código generado vale para un
 * solo set, y es código del juego: nunca se versiona. `pengorecomp --ayuda` dice las opciones.
 */
#include "pengo_load.h"
#include "z80_gen.h"

static Pengo g;           /* no cabe en la pila */

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn)
{
    if (imagen ? pengo_cargar_imagen(&g, imagen, err, errn) : pengo_cargar_set(&g, carpeta, set, err, errn)) return 1;
    *rom = g.rom;
    *tam = sizeof g.rom;
    return 0;
}

int main(int argc, char **argv)
{
    /* POR COMPLETAR (G3): lo que el análisis no encuentra solo. Con NMI, .entradas lleva 0x0066; con IM 2, .vectores lleva la dirección
     * de cada entrada de su tabla (juegos/puckman/tools/puckmanrecomp.c) */
    static const Z80GenPlaca placa = {
        .programa = "pengorecomp", .prefijo = "pengo", .set_padre = "pengo", .mapa = &z80_mapa, .cargar = cargar,
    };
    return z80_gen(argc, argv, &placa);
}
