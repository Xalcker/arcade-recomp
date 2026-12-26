/*
 * simpsonsrecomp: el recompilador, el generador común de la CPU Konami (nucleos/konami_gen) con lo de esta placa. Un código generado vale
 * para un solo set, y es código del juego: nunca se versiona. `simpsonsrecomp --ayuda` dice las opciones.
 */
#include "konami_gen.h"
#include "simpsons_load.h"

static Simpsons g;          /* no cabe en la pila */

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err, size_t errn)
{
    if (imagen ? simpsons_cargar_imagen(&g, imagen, err, errn) : simpsons_cargar_set(&g, carpeta, set, err, errn)) return 1;
    *rom = g.rom;
    *tam = sizeof g.rom;
    return 0;
}

int main(int argc, char **argv)
{
    static const KonamiGenPlaca placa = {
        .programa = "simpsonsrecomp", .prefijo = "simpsons", .set_padre = "simpsons",
        .mapa = { .banco_dir = SI_BANCO_DIR, .banco_tam = SI_BANCO_TAM, .banco_mascara = SI_BANCOS, .fija_dir = SI_FIJA_DIR }, .cargar = cargar,
    };
    return konami_gen(argc, argv, &placa);
}
