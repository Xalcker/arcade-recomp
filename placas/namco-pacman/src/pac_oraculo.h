/*
 * Lo que la placa declara para el volcado del oráculo (placas/comun/src/oraculo.h). El de MAME, con las mismas regiones y los
 * mismos accesos, es mame/volcado_cuadros.lua.
 */
#ifndef PAC_ORACULO_H
#define PAC_ORACULO_H

#include "oraculo.h"
#include "pac.h"

/* Abre el volcado. maximo: cuántas entradas a la IRQ se anotan (0 = todas). 0 si va bien */
int pac_oraculo_abrir(Pac *g, const char *ruta, const char *set, u64 maximo);

/* ¿La IRQ que se acaba de atender es la de cada cuadro? En IM 2 puede haber otras: la primera de Pac-Man no lo es, porque el arranque la
 * espera con otro vector solo para seguir en la rutina que revisa la memoria */
int pac_irq_del_cuadro(const Pac *g);

/* Tras cada instrucción, con el volcado abierto */
void pac_oraculo_despues(Pac *g);

#endif
