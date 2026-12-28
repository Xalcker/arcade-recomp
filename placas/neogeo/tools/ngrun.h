/*
 * Lo que comparten los programas sin ventana de los juegos de Neo Geo (<id>run; placas/comun/src/run.h). Cada juego escribe su run_placa
 * con NG_RUN más lo suyo: sus entradas de prueba.
 */
#ifndef NGRUN_H
#define NGRUN_H

#include "neogeo_estado.h"
#include "neogeo_load.h"
#include "neogeo_oraculo.h"
#include "neogeo_placa.h"
#include "neogeo_sonido.h"
#include "run.h"
#ifdef NEOGEO_CON_RECOMP
#include "neogeo_recomp.h"
#define NG_RUN_RECOMP .set_recomp = NEOGEO_SET_RECOMP, .cuadro_nativo = plan_cuadro_nativo
#else
#define NG_RUN_RECOMP .set_recomp = NULL
#endif

int ng_run_cargar(Neogeo *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn);

/* Lo que tiene que ser igual con --mode validate */
const char *ng_run_comparar(const Neogeo *a, const Neogeo *b);

/* La de la ficha: moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332 y P1 con un control distinto cada 40
 * fotogramas, pulsado los 8 primeros (arriba, abajo, izquierda, derecha, A, B, C, D). Repetida en placas/neogeo/mame/entrada.lua */
void ng_run_ficha(Neogeo *g, long k, const RunOpciones *o);

const uint8_t *ng_run_dibujar(Neogeo *g, long k);
void ng_run_resumen(const Neogeo *g, const char *set);
void ng_run_medir_irq(Neogeo *g);
uint8_t *ng_run_nvram(Neogeo *g);
extern long ng_run_dsw;

#define NG_RUN_OPCIONES { "--dsw", RUN_HEX, &ng_run_dsw, 0, "HEX", "los interruptores de la placa, en vez de los de fábrica" }

#define NG_RUN_REGIONES                                                                                                       \
    RUN_REGION("mainbios", bios), RUN_REGION("fixedbios", fija_bios), RUN_REGION("fixed", fija), RUN_REGION("zoomy", zoom),   \
    RUN_REGION("audiobios", sm1), RUN_REGION("audiocpu", m1)

#define NG_RUN                                                                                                                \
    .sets = &neogeo_roms, NG_RUN_RECOMP, .frames = 600, .ram_base = NG_RAM_BASE, .cargar = ng_run_cargar,                     \
    .comparar = ng_run_comparar, .oraculo = neogeo_oraculo_abrir, .estado = neogeo_estado, .audio = neogeo_sonido_audio,      \
    .dibujar = ng_run_dibujar, .medir_irq = ng_run_medir_irq, .nvram = ng_run_nvram, .nvram_tam = NG_SRAM_TAM,                \
    .interruptor = neogeo_interruptor

#endif
