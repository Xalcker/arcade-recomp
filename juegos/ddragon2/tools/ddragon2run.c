/*
 * Lo que pone Double Dragon II en su programa sin ventana (placas/technos-ddragon/tools/ddrun.h y placas/comun/src/run.h). `ddragon2run --ayuda` dice
 * las opciones. El paseo está repetido en mame/entrada.lua.
 */
#include <stdio.h>

#include "ddrun.h"

static void avanzar(Dd *g, long k, const RunOpciones *o)
{
    /* El botón 1 pega a la izquierda y el 3, a la derecha. Hay que bajar para rodear los helicópteros, y retroceder para no quedar arrinconado */
    static const DdPaseo paseo = { .golpes = { DD_B1, DD_B3 }, .n = 2, .cada = 8, .sube = 0, .baja = 10, .llano = 70, .atras = 200 };
    dd_run_avanzar(g, k, o, &paseo);
}

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda, Start y un control distinto cada 40 fotogramas)", 0, dd_run_ficha },
    { "--avanzar", "camina a la derecha y pega", 1, avanzar },
};

static void resumen(const Dd *g, const char *set)
{
    const DdZ80 *a = &g->sub.z, *b = &g->son.z;
    dd_run_resumen(g, set);
    printf("%s: accesos sin dispositivo de la segunda CPU: %lu (el último, %04X); de la del sonido: %lu (el último, %04X)\n", set,
           (unsigned long)a->ajenos, a->ult_ajeno, (unsigned long)b->ajenos, b->ult_ajeno);
}

static const RunOpcion OPCIONES[] = { DD_RUN_OPCIONES };

static const RunRegion REGIONES[] = {
    RUN_REGION("sub", segunda_rom), RUN_REGION("soundcpu", sonido_rom), RUN_REGION("chars", chars), RUN_REGION("sprites", sprites),
    RUN_REGION("tiles", tiles), RUN_REGION("oki", muestras),
};

const RunPlaca run_placa = {
    DD_RUN, .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS), .resumen = resumen,
    .opciones = OPCIONES, .n_opciones = ROM_N(OPCIONES), .regiones = REGIONES, .n_regiones = ROM_N(REGIONES),
};
