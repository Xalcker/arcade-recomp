/*
 * Recompilador de un juego de la placa konami-tmnt2: el generador común del 68000 (nucleos/m68k_gen) con lo de esta placa. Cada
 * juego lo compila con su kt2_juego.h y su tabla de sets (tmnt2recomp, ssrecomp). Un código generado vale para un solo set.
 *
 *   <programa> CARPETA -o SALIDA [--set NOMBRE] [--trace ARCHIVO]... [--no-tables] [--no-spec] [-v]
 *   <programa> --imagen ARCHIVO -o SALIDA ...
 *
 * CARPETA es la del set padre. SALIDA debe quedar fuera del repo: es código del juego.
 */
#include <stdio.h>

#include "kt2_load.h"
#include "m68k_gen.h"

static Kt2 g;       /* no cabe en la pila */

/* RAM, paleta, sprites, E/S y los chips; lo de cada juego, en su KT2_RECOMP_ES_DISPOSITIVO */
static int es_dispositivo(uint32_t a)
{
    return KT2_RECOMP_ES_DISPOSITIVO(a);
}

/* ¿Una dirección absoluta que el programa usaría? El programa, la RAM, y los chips y la E/S de 0x100000-0x6FFFFF */
static int sane_abs(uint32_t a, int es_largo)
{
    if (es_largo && (a >> 24) != 0x00 && (a >> 24) != 0xFF) return 0;
    a &= 0xFFFFFF;
    return a < KT2_ROM_DATOS || (a >= 0x100000u && a < 0x700000u);
}

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn)
{
    if (imagen ? kt2_cargar_imagen(&g, imagen, err, errn) : kt2_cargar_programa_de(&g, carpeta, set, err, errn)) return 1;
    *rom = g.rom;
    *tam = KT2_ROM_DATOS;
    return 0;
}

int main(int argc, char **argv)
{
    const M68kGenPlaca placa = {
        .programa = KT2_RECOMP_PROGRAMA, .tipo = "Kt2", .prefijo = "kt2", .set_padre = KT2_ID,
        .vectores = KT2_RECOMP_VECTORES,
        .codigo_desde = 0x200,
        .sane_abs = sane_abs, .es_dispositivo = es_dispositivo, .cargar = cargar,
    };
    return m68k_gen(argc, argv, &placa);
}
