/*
 * Recompilador de un juego de la placa technos-ddragon: el generador común del 6809 (nucleos/m6809_gen) con lo de esta placa. Cada juego lo
 * compila con su dd_juego.h y su tabla de sets (ddragonrecomp). Un código generado vale para un solo set, y es código del juego: nunca se
 * versiona. `<id>recomp --ayuda` dice las opciones.
 */
#include "dd_load.h"
#include "m6809_gen.h"

static Dd g;            /* no cabe en la pila */

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err, size_t errn)
{
    if (imagen ? dd_cargar_imagen(&g, imagen, err, errn) : dd_cargar_set(&g, carpeta, set, err, errn)) return 1;
    *rom = g.rom;
    *tam = sizeof g.rom;
    return 0;
}

int main(int argc, char **argv)
{
    static const M6809GenPlaca placa = {
        .programa = DD_ID "recomp", .prefijo = "dd", .set_padre = DD_ID,
        .mapa = { .banco_dir = DD_BANCO_DIR, .banco_tam = DD_BANCO_TAM, .banco_mascara = DD_BANCOS - 1u, .fija_dir = DD_FIJA_DIR,
                  .banco_puerto = 0x3808, .banco_bit = 5 },
        .cargar = cargar,
    };
    return m6809_gen(argc, argv, &placa);
}
