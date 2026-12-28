/*
 * El programa sin ventana de los juegos de la placa de Pac-Man (placas/comun/src/run.h). Es el mismo para todos: cada
 * juegos/<id>/tools/<id>run.c solo pone PAC_RUN_PLACA. `<id>run --ayuda` dice las opciones.
 */
#ifndef PACRUN_H
#define PACRUN_H

#include "pac_estado.h"
#include "pac_load.h"
#include "pac_oraculo.h"
#include "pac_placa.h"
#include "run.h"
#ifdef PAC_CON_RECOMP
#include "pac_recomp.h"
#define PAC_RUN_RECOMP .set_recomp = PAC_SET_RECOMP, .cuadro_nativo = plan_cuadro_nativo
#else
#define PAC_RUN_RECOMP .set_recomp = NULL
#endif

enum { PAC_RUN_ENTRADAS = 2, PAC_RUN_OPCIONES = 2, PAC_RUN_REGIONES = 3 };
extern const RunEntrada pac_run_entradas[PAC_RUN_ENTRADAS];
extern const RunOpcion pac_run_opciones[PAC_RUN_OPCIONES];
extern const RunRegion pac_run_regiones[PAC_RUN_REGIONES];

int pac_run_cargar(Pac *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn);
const char *pac_run_comparar(const Pac *a, const Pac *b);
const uint8_t *pac_run_dibujar(Pac *g, long k);
void pac_run_medir_irq(Pac *g);
void pac_run_resumen(const Pac *g, const char *set);

#define PAC_RUN_PLACA                                                                                                             \
    const RunPlaca run_placa = {                                                                                                  \
        .sets = &pac_roms, PAC_RUN_RECOMP, .frames = 600, .ram_base = PAC_RAM_BASE, .entradas = pac_run_entradas,                 \
        .n_entradas = PAC_RUN_ENTRADAS, .cargar = pac_run_cargar, .comparar = pac_run_comparar, .oraculo = pac_oraculo_abrir,     \
        .estado = pac_estado, .audio = pac_audio, .dibujar = pac_run_dibujar, .medir_irq = pac_run_medir_irq,                     \
        .resumen = pac_run_resumen, .interruptor = pac_interruptor, .letras = "abidABIDx.", .opciones = pac_run_opciones,               \
        .n_opciones = PAC_RUN_OPCIONES, .regiones = pac_run_regiones, .n_regiones = PAC_RUN_REGIONES }

#endif
