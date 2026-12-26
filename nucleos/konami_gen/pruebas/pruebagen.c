/* El recompilador del banco de pruebas de la CPU Konami (nucleos/konami/pruebas/banco.h): solo lee imágenes */
#include <stdio.h>

#include "banco.h"
#include "konami_gen.h"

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
    static const KonamiGenPlaca placa = {
        .programa = "pruebagen", .prefijo = "prueba", .set_padre = "prueba", .cargar = cargar,
        .mapa = { .banco_dir = 0x6000, .banco_tam = 0x2000, .banco_mascara = 0x3F, .fija_dir = 0x8000 },
    };
    return konami_gen(argc, argv, &placa);
}
