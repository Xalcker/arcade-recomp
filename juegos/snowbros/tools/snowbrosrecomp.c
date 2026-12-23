/*
 * snowbrosrecomp: el recompilador de Snow Bros, el generador común del 68000 (nucleos/m68k_gen) con lo de esta placa. Un código
 * generado vale para un solo set.
 *
 *   snowbrosrecomp CARPETA -o SALIDA [--set NOMBRE] [--trace ARCHIVO]... [--no-tables] [--no-spec] [-v]
 *   snowbrosrecomp --imagen ARCHIVO -o SALIDA ...   (una imagen cruda del programa, sin ROM de ningún juego)
 *
 * CARPETA es la del set padre; los clones, en CARPETA/<clon>/. SALIDA debe quedar fuera del repo: es código del juego.
 */
#include <stdio.h>

#include "m68k_gen.h"
#include "snowbros_load.h"

static Snowbros g;         /* 600 KB: no cabe en la pila */

/* RAM de trabajo, paleta, sprites y los registros de la placa (perro, latches, volteo, puertos y reconocimientos de IRQ) */
static int es_dispositivo(uint32_t a)
{
    return a - SB_RAM_BASE < SB_RAM_TAM || a - SB_PAL_BASE < SB_PAL_TAM || a - SB_SPR_BASE < SB_SPR_VENTANA ||
           a - 0x200000u < 2u || a - 0x300000u < 2u || a - 0x400000u < 2u || a - 0x500000u < 6u || a - 0x800000u < 2u ||
           a - 0x900000u < 2u || a - 0xA00000u < 2u;
}

static int sane_abs(uint32_t a, int es_largo)
{
    if (es_largo && (a >> 24) != 0x00 && (a >> 24) != 0xFF) return 0;
    a &= 0xFFFFFF;
    return a < SB_ROM_TAM || es_dispositivo(a);
}

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn)
{
    if (imagen) {
        if (snowbros_cargar_imagen(&g, imagen, err, errn)) return 1;
        FILE *f = fopen(imagen, "rb");
        long n = f && !fseek(f, 0, SEEK_END) ? ftell(f) : -1;
        if (f) fclose(f);
        if (n < 0 || n % 2) { snprintf(err, errn, "no se pudo medir %s (o su tamaño es impar)", imagen); return 1; }
        *tam = (size_t)n;
    } else {
        if (snowbros_cargar_set(&g, carpeta, set, err, errn)) return 1;
        *tam = SB_ROM_TAM;
    }
    *rom = g.rom;
    return 0;
}

int main(int argc, char **argv)
{
    static const M68kGenPlaca placa = {
        .programa = "snowbrosrecomp", .tipo = "Snowbros", .prefijo = "snowbros", .set_padre = "snowbros",
        .vectores = VEC_COUNT,
        /* Los vectores 48-63 están reservados por Motorola y el juego pone ahí el manejador de la IRQ de nivel 4 (0x0000C0) */
        .codigo_desde = 0xC0,
        .sane_abs = sane_abs, .es_dispositivo = es_dispositivo, .cargar = cargar, .copias = NULL,
    };
    return m68k_gen(argc, argv, &placa);
}
