/*
 * Lo que la placa konami-tmnt2 declara para el volcado del oráculo (placas/comun/src/oraculo.h). El de MAME es el
 * mame/volcado_cuadros.lua de cada juego. Un cuadro es una entrada del 68000 a la IRQ de nivel 4 (la del K052109). Regiones:
 *   ram, spr, pal                    la RAM principal (0x104000-0x107FFF), la de sprites (0x180000-0x183FFF) y la paleta
 *                                    (0x140000-0x140FFF)
 *   zram                             la RAM del Z80 (0xF000-0xF7FF), la del instante del vblank (ver abajo)
 *   ram_*_sin_pila                   los tramos de la RAM principal sin el contexto de la CPU interrumpida: las pilas y, en
 *                                    TMNT2, los registros que guarda el manejador. Dependen del punto exacto donde llega la
 *                                    IRQ y hacen que `ram` difiera en casi todos los cuadros
 * Se observan las escrituras del Z80 al YM2151 (0xF800-0xF801), al K053260 (0xFA00-0xFA2F) y al aviso que rearma el NMI
 * (0xFC00), y las del 68000 al K053260 y al disparo de la IRQ del Z80. En TMNT2, además la EEPROM, el control y las 64
 * primeras lecturas de las monedas y la EEPROM.
 *
 * La RAM del Z80 es la del instante del vblank, no la de la entrada a la IRQ: MAME avanza el Z80 solo hasta el límite de cada
 * franja de tiempo, y el vblank (el temporizador que levanta la IRQ) es uno de esos límites; cuando el 68000 lee el vector,
 * unos µs después, el Z80 sigue donde estaba al empezar el vblank (docs/ORACULO.md). kt2_tras_instruccion lleva el Z80 hasta el
 * ciclo del vblank, guarda su RAM (kt2_oraculo_vblank) y sigue.
 */
#ifndef KT2_ORACULO_H
#define KT2_ORACULO_H

#include "kt2.h"
#include "oraculo.h"

/* Lo que cambia de un juego a otro (juegos/<id>/src/kt2_formato.c) */
typedef struct { const char *nombre; u32 desde, tam; } Kt2Tramo;    /* dentro de la RAM principal */
typedef struct {
    const char *programa;               /* el que escribe el volcado, o NULL si es <id>run */
    int sin_vector;                     /* 1: la cabecera no dice la rutina de la IRQ */
    const Kt2Tramo *tramos;             /* la RAM principal sin el contexto de la CPU interrumpida */
    int n_tramos;
    const char *nota, *entrada;
    const OraculoObserva *observa;
    int n_observa;
} Kt2Volcado;
extern const Kt2Volcado kt2_volcado;

/* Abre el volcado. set = nombre del set de MAME; max_cuadros = 0 no limita. 0 si va bien */
int  kt2_oraculo_abrir(Kt2 *g, const char *ruta, const char *set, uint64_t max_cuadros);
/* Tras cada instrucción (lo llama el planificador): si se atendió la IRQ, toma la muestra */
void kt2_oraculo_despues(Kt2 *g);
/* El vblank empezó (el Z80 ya está al día hasta ese ciclo): guarda su RAM para la muestra de la IRQ siguiente */
void kt2_oraculo_vblank(Kt2 *g);

#endif
