/*
 * xmenrecomp: el recompilador de X-Men, el generador común del 68000 (nucleos/m68k_gen) con lo de esta placa. Un código
 * generado vale para un solo set.
 *
 *   xmenrecomp CARPETA -o SALIDA [--set NOMBRE] [--trace ARCHIVO]... [--no-tables] [--no-spec] [-v]
 *   xmenrecomp --imagen ARCHIVO -o SALIDA ...   (una imagen cruda del programa, sin ROM de ningún juego)
 *
 * CARPETA es la del set padre; los clones, en CARPETA/<clon>/. SALIDA debe quedar fuera del repo: es código del juego.
 */
#include <stdio.h>

#include "m68k_gen.h"
#include "xmen_load.h"

static Xmen g;         /* 9 MB: no cabe en la pila */

/* RAM de sprites, las dos RAM, la paleta, los registros de la placa (control, K053246, K054321, K053251 y puertos) y la
 * ventana del K052109 */
static int es_dispositivo(uint32_t a)
{
    return a - XM_SPR_BASE < XM_SPR_TAM || a - XM_RAM2_BASE < XM_RAM2_TAM || a - XM_PAL_BASE < XM_PAL_TAM ||
           a - 0x108000u < 0x80u || a - 0x10A000u < 0x10u || a - XM_RAM_BASE < XM_RAM_TAM ||
           a - XM_TILES_BASE < XM_TILES_VENTANA;
}

static int sane_abs(uint32_t a, int es_largo)
{
    if (es_largo && (a >> 24) != 0x00 && (a >> 24) != 0xFF) return 0;
    a &= 0xFFFFFF;
    return a < XM_ROM_TAM || es_dispositivo(a);
}

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn)
{
    if (imagen) {
        if (xmen_cargar_imagen(&g, imagen, err, errn)) return 1;
        FILE *f = fopen(imagen, "rb");
        long n = f && !fseek(f, 0, SEEK_END) ? ftell(f) : -1;
        if (f) fclose(f);
        if (n < 0 || n % 2) { snprintf(err, errn, "no se pudo medir %s (o su tamaño es impar)", imagen); return 1; }
        *tam = (size_t)n;
    } else {
        if (xmen_cargar_set(&g, carpeta, set, err, errn)) return 1;
        *tam = XM_ROM_TAM;
    }
    *rom = g.rom;
    return 0;
}

int main(int argc, char **argv)
{
    static const M68kGenPlaca placa = {
        .programa = "xmenrecomp", .tipo = "Xmen", .prefijo = "xmen", .set_padre = "xmen",
        .vectores = VEC_COUNT,
        /* El programa empieza en 0x800 (el PC del reset); entre la tabla de vectores y ahí todo es 0xFF */
        .codigo_desde = 0x800,
        .sane_abs = sane_abs, .es_dispositivo = es_dispositivo, .cargar = cargar, .copias = NULL,
    };
    return m68k_gen(argc, argv, &placa);
}
