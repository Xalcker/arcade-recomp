/*
 * neogeorecomp: el recompilador de Neo Geo, el generador común del 68000 (nucleos/m68k_gen) con lo de esta placa. Traduce el programa del
 * cartucho y la BIOS del sistema, que también es código que corre. Un código generado vale para un solo set.
 *
 *   neogeorecomp CARPETA -o SALIDA [--set NOMBRE] [--trace ARCHIVO]... [--no-tables] [--no-spec] [-v]
 *   neogeorecomp --imagen ARCHIVO -o SALIDA ...   (una imagen cruda del programa, sin ROM de ningún juego)
 *
 * CARPETA es la del set padre; los clones, en CARPETA/<clon>/. SALIDA debe quedar fuera del repo: es código del juego.
 */
#include <stdio.h>
#include <string.h>

#include "m68k_gen.h"
#include "neogeo_load.h"

static Neogeo g;         /* varios MB: no cabe en la pila */

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn)
{
    if (imagen) {
        if (neogeo_cargar_imagen(&g, imagen, err, errn)) return 1;
        FILE *f = fopen(imagen, "rb");
        long n = f && !fseek(f, 0, SEEK_END) ? ftell(f) : -1;
        if (f) fclose(f);
        if (n < 0 || n % 2) { snprintf(err, errn, "no se pudo medir %s (o su tamaño es impar)", imagen); return 1; }
        *tam = (size_t)n;
    } else {
        const ArcadeSet *s;
        if (neogeo_cargar_set(&g, carpeta, set, err, errn)) return 1;
        s = arcade_set(&neogeo_roms, set, err, errn);
        if (!s) return 1;
        *tam = roms_fin(&neogeo_roms, s, NG_REG_PROG);
    }
    *rom = g.rom;
    return 0;
}

/* La BIOS, detrás del programa, donde la ve el 68000. Sus vectores, de reset y de las excepciones, son puntos de entrada */
static int tramos(M68kGenTramo *t)
{
    if (neogeo_es_imagen(&g)) return 0;
    t[0] = (M68kGenTramo){ .destino = NG_BIOS_BASE, .largo = NG_BIOS_TAM, .bytes = g.bios, .vectores = VEC_COUNT };
    return 1;
}

int main(int argc, char **argv)
{
    static const M68kGenPlaca placa = {
        .programa = "neogeorecomp", .tipo = "Neogeo", .prefijo = "neogeo", .set_padre = "nam1975",
        .vectores = VEC_COUNT,
        .codigo_desde = 0x122,      /* detrás de los vectores y de la cabecera «NEO-GEO» del cartucho */
        .mapa = &m68k_mapa, .cargar = cargar, .copias = NULL, .tramos = tramos,
    };
    return m68k_gen(argc, argv, &placa);
}
