/*
 * Lo que comparten los programas sin ventana de la placa technos-ddragon (ddragonrun y ddragon2run; placas/comun/src/run.h). Cada juego escribe su
 * run_placa con DD_RUN más lo suyo: su paseo, qué decir de sus otras dos CPU, y sus regiones.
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

/* Lo que tiene que ser igual con --mode validate */
const char *dd_run_comparar(const Dd *a, const Dd *b);

/* Las entradas de prueba, repetidas en placas/technos-ddragon/mame/entrada.lua. La de la ficha: moneda 1 en los fotogramas 300-302 de cada 500,
 * Start 1 en los 330-332 y P1 con un control distinto cada 40 fotogramas, pulsado los 8 primeros */
void dd_run_ficha(Dd *g, long k, const RunOpciones *o);
/* Con la que se juega (G6): el jugador j va 12·j fotogramas después, mete su moneda y pulsa Start cada 600 (300 y 330), que también sirve para
 * continuar, y camina a la derecha, con ratos hacia arriba, hacia abajo y, si el juego los pide, hacia atrás. Los golpes y los ratos los pone cada
 * juego: con ellos tiene que pasar el primer nivel */
typedef struct {
    u8 golpes[8], n;            /* cada 120 fotogramas cambia al siguiente... */
    u8 cada;                    /* ...y lo pulsa 4 de cada tantos */
    u8 sube, baja, llano;       /* de cada 240 fotogramas, sube desde el `sube`, baja desde el `baja` y desde el `llano` ya no... */
    u8 atras;                   /* ...y desde el `atras` va a la izquierda */
} DdPaseo;
void dd_run_avanzar(Dd *g, long k, const RunOpciones *o, const DdPaseo *p);

const uint8_t *dd_run_dibujar(Dd *g, long k);

/* Las interrupciones de la principal */
void dd_run_resumen(const Dd *g, const char *set);

/* Los interruptores */
extern long dd_run_dsw[2];
#define DD_RUN_OPCIONES                                                                                                           \
    { "--dsw0", RUN_HEX, &dd_run_dsw[0], 0, "XX", "el primer grupo de interruptores, como se lee en 0x3803" },                      \
    { "--dsw1", RUN_HEX, &dd_run_dsw[1], 0, "XX", "el segundo, en 0x3804" }

#define DD_RUN                                                                                                                    \
    .sets = &dd_roms, DD_RUN_RECOMP, .frames = 1500, .ram_base = 0, .cargar = dd_run_cargar, .oraculo = dd_oraculo_abrir,         \
    .comparar = dd_run_comparar, .interruptor = dd_interruptor,                                                                   \
    .estado = dd_estado, .audio = dd_audio_leer, .dibujar = dd_run_dibujar

#endif
