/*
 * Lo que comparten los programas sin ventana de la placa technos-ddragon (ddragonrun; placas/comun/src/run.h). Cada juego escribe su run_placa con
 * DD_RUN más lo suyo: sus entradas de prueba, qué comparar de su segunda CPU y su sonido, y sus regiones.
 */
#ifndef DDRUN_H
#define DDRUN_H

#include "dd_estado.h"
#include "dd_load.h"
#include "dd_oraculo.h"
#include "dd_placa.h"
#include "run.h"
#ifdef DD_CON_RECOMP
#include "dd_recomp.h"
#ifndef DD_SET_RECOMP
#define DD_SET_RECOMP DD_ID
#endif
#define DD_RUN_RECOMP .set_recomp = DD_SET_RECOMP, .cuadro_nativo = plan_cuadro_nativo
#else
#define DD_RUN_RECOMP .set_recomp = NULL
#endif

int dd_run_cargar(Dd *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn);

/* Lo de la placa que tiene que ser igual con --mode validate: la llama el `comparar` del juego antes de mirar lo suyo */
const char *dd_run_comparar(const Dd *a, const Dd *b);

const uint8_t *dd_run_dibujar(Dd *g, long k);

/* Las interrupciones de la principal */
void dd_run_resumen(const Dd *g, const char *set);

/* Los interruptores */
extern long dd_run_dsw[2];
#define DD_RUN_OPCIONES                                                                                                           \
    { "--dsw0", RUN_HEX, &dd_run_dsw[0], 0, "XX", "el primer grupo de interruptores, como se lee en 0x3803 (FF, de fábrica)" },    \
    { "--dsw1", RUN_HEX, &dd_run_dsw[1], 0, "XX", "el segundo, en 0x3804" }

#define DD_RUN                                                                                                                    \
    .sets = &dd_roms, DD_RUN_RECOMP, .frames = 1500, .ram_base = 0, .cargar = dd_run_cargar, .oraculo = dd_oraculo_abrir,         \
    .estado = dd_estado, .audio = dd_sonido_audio, .dibujar = dd_run_dibujar

#endif
