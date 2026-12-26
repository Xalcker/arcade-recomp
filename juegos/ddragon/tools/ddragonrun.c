/*
 * Lo que pone Double Dragon en su programa sin ventana (placas/technos-ddragon/tools/ddrun.h y placas/comun/src/run.h). `ddragonrun --ayuda` dice
 * las opciones. El paseo está repetido en mame/entrada.lua.
 */
#include <stdio.h>

#include "ddrun.h"

static void avanzar(Dd *g, long k, const RunOpciones *o)
{
    static const DdPaseo paseo = {
        .golpes = { DD_B1, DD_B3, DD_B2 | DD_B3, DD_B1, DD_B2 | DD_B3 }, .n = 5, .cada = 10, .sube = 150, .baja = 180, .llano = 210, .atras = 240,
    };
    dd_run_avanzar(g, k, o, &paseo);
}

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda, Start y un control distinto cada 40 fotogramas)", 0, dd_run_ficha },
    { "--avanzar", "camina a la derecha y pega", 1, avanzar },
};

static void resumen(const Dd *g, const char *set)
{
    dd_run_resumen(g, set);
    printf("%s: accesos sin dispositivo de la segunda CPU: %lu (el último, %04X); de la del sonido: %lu (el último, %04X)\n", set,
           (unsigned long)g->sub.ajenos, g->sub.ult_ajeno, (unsigned long)g->son.ajenos, g->son.ult_ajeno);
    if (g->son.cpu.ilegal) printf("%s: la CPU del sonido pasó por un código que no existe, en %04X\n", set, g->son.cpu.ilegal_pc);
}

static const RunOpcion OPCIONES[] = { DD_RUN_OPCIONES };

static const RunRegion REGIONES[] = {
    RUN_REGION("sub", segunda_rom), RUN_REGION("soundcpu", sonido_rom), RUN_REGION("chars", chars), RUN_REGION("sprites", sprites),
    RUN_REGION("tiles", tiles), RUN_REGION("adpcm1", adpcm1), RUN_REGION("adpcm2", adpcm2),
};

const RunPlaca run_placa = {
    DD_RUN, .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS), .resumen = resumen,
    .opciones = OPCIONES, .n_opciones = ROM_N(OPCIONES), .regiones = REGIONES, .n_regiones = ROM_N(REGIONES),
};
