/*
 * mijuegorecomp: el recompilador, el generador común del 68000 (nucleos/m68k_gen) con lo de esta placa. Un código generado vale para
 * un solo set, y es código del juego: nunca se versiona. `mijuegorecomp --ayuda` dice las opciones.
 */
#include <stdio.h>

#include "m68k_gen.h"
#include "mijuego_load.h"

static Mijuego g;           /* no cabe en la pila */

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn)
{
    if (imagen) {
        if (mijuego_cargar_imagen(&g, imagen, err, errn)) return 1;
        FILE *f = fopen(imagen, "rb");
        long n = f && !fseek(f, 0, SEEK_END) ? ftell(f) : -1;
        if (f) fclose(f);
        if (n < 0 || n % 2) { snprintf(err, errn, "no se pudo medir %s (o su tamaño es impar)", imagen); return 1; }
        *tam = (size_t)n;
    } else {
        if (mijuego_cargar_set(&g, carpeta, set, err, errn)) return 1;
        *tam = MIJUEGO_ROM_TAM;
    }
    *rom = g.rom;
    return 0;
}

int main(int argc, char **argv)
{
    static const M68kGenPlaca placa = {
        .programa = "mijuegorecomp", .tipo = "Mijuego", .prefijo = "mijuego", .set_padre = "mijuego",
        .vectores = VEC_COUNT,
        /* La dirección más baja con código: 0x400 si la tabla de vectores va entera. Snow Bros pone un manejador en 0xC0 */
        .codigo_desde = 0x400,
        .mapa = &m68k_mapa, .cargar = cargar, .copias = NULL,
    };
    return m68k_gen(argc, argv, &placa);
}
