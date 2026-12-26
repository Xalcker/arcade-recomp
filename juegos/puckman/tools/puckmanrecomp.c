/*
 * puckmanrecomp: el recompilador, el generador común del Z80 (nucleos/z80_gen) con lo de esta placa. Un código generado vale para un
 * solo set, y es código del juego: nunca se versiona. `puckmanrecomp --ayuda` dice las opciones.
 */
#include "puckman_load.h"
#include "z80_gen.h"

static Puckman g;           /* no cabe en la pila */

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn)
{
    if (imagen ? puckman_cargar_imagen(&g, imagen, err, errn) : puckman_cargar_set(&g, carpeta, set, err, errn)) return 1;
    *rom = g.rom;
    *tam = sizeof g.rom;
    return 0;
}

int main(int argc, char **argv)
{
    /* La tabla de IM 2, en los sets que la usan: el juego pone I = 0x3F y, en el puerto 0, 0xFA al arrancar (0x78 en la placa
     * pirata) y 0xFC al jugar. En los demás esos bytes son otra cosa, y solo se toman si apuntan a algo que parece código */
    static const uint16_t VECTORES[] = { 0x3FFA, 0x3F78, 0x3FFC };
    static const Z80GenPlaca placa = {
        .programa = "puckmanrecomp", .prefijo = "puckman", .set_padre = "puckman", .mapa = &z80_mapa,
        .vectores = VECTORES, .n_vectores = sizeof VECTORES / sizeof VECTORES[0], .cargar = cargar,
    };
    return z80_gen(argc, argv, &placa);
}
