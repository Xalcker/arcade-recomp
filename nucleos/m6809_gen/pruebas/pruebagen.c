/* El recompilador del banco de pruebas del 6809 (nucleos/m6809/pruebas/banco.h): solo lee imágenes */
#include <stdio.h>

#include "banco.h"
#include "m6809_gen.h"

static uint8_t bytes[BANCO_ROM];

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err, size_t errn)
{
    (void)carpeta;
    (void)set;
    FILE *f = imagen ? fopen(imagen, "rb") : NULL;
    *tam = f ? fread(bytes, 1, sizeof bytes, f) : 0;
    if (f) fclose(f);
    if (*tam) { *rom = bytes; return 0; }
    snprintf(err, errn, "esta placa solo lee una imagen (--imagen)");
    return 1;
}

int main(int argc, char **argv)
{
    static const M6809GenPlaca placa = {
        .programa = "pruebagen", .prefijo = "prueba", .set_padre = "prueba", .cargar = cargar,
#ifdef M6809_ES_6309
        .mapa = { BANCO_VENTANA, BANCO_TAM, 7, BANCO_FIJA, 0x3808, 5 },
#else
        .mapa = { BANCO_VENTANA, BANCO_TAM, 7, BANCO_FIJA, 0x0FF0, 0 },
#endif
    };
    return m6809_gen(argc, argv, &placa);
}
