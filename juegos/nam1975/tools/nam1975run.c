/*
 * Lo que pone NAM-1975 en su programa sin ventana (placas/neogeo/tools/ngrun.h y placas/comun/src/run.h). `nam1975run --ayuda` dice las
 * opciones.
 */
#include "ngrun.h"

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda, Start y un control distinto cada 40 fotogramas)", 0, ng_run_ficha },
};

static const RunOpcion OPCIONES[] = { NG_RUN_OPCIONES };

static const RunRegion REGIONES[] = { NG_RUN_REGIONES };

const RunPlaca run_placa = {
    NG_RUN, .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS), .resumen = ng_run_resumen,
    .opciones = OPCIONES, .n_opciones = ROM_N(OPCIONES), .regiones = REGIONES, .n_regiones = ROM_N(REGIONES),
};
