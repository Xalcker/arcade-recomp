/*
 * Lo que este juego declara para el volcado del oráculo (placas/comun/src/oraculo.h). El de MAME, con las mismas regiones y los
 * mismos accesos, es mame/volcado_cuadros.lua.
 */
#ifndef PUCKMAN_ORACULO_H
#define PUCKMAN_ORACULO_H

#include "oraculo.h"
#include "puckman.h"

/* Abre el volcado. maximo: cuántas entradas a la IRQ se anotan (0 = todas). 0 si va bien */
int puckman_oraculo_abrir(Puckman *g, const char *ruta, const char *set, u64 maximo);

/* ¿La IRQ que se acaba de atender es la de cada cuadro? La primera de los sets con IM 2 no: el arranque la espera con otro vector
 * (0xFA) solo para seguir en la rutina que revisa la memoria */
int puckman_irq_del_cuadro(const Puckman *g);

/* Tras cada instrucción, con el volcado abierto */
void puckman_oraculo_despues(Puckman *g);

#endif
