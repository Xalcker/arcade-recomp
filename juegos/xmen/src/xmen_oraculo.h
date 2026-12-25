/*
 * Lo que X-Men declara para el volcado del oráculo (placas/comun/src/oraculo.h). El de MAME es mame/volcado_cuadros.lua.
 *
 * Cuadro: cada entrada del 68000 a la IRQ de nivel 3 (inicio del vblank). Regiones: la RAM de trabajo, la RAM de 0x101000, la
 * paleta, la RAM del Z80 (la del instante del vblank) y la RAM de trabajo sin las pilas. Del Z80 se anotan las escrituras a los
 * chips, el latch y el banco.
 */
#ifndef XMEN_ORACULO_H
#define XMEN_ORACULO_H

#include "oraculo.h"
#include "xmen.h"

/* La RAM de trabajo sin las pilas: se deja fuera desde aquí hasta el final. La de usuario nace en 0x113E00 (en 6000
 * fotogramas baja hasta 0x113DCA) y la de supervisor en 0x114000 (hasta 0x113FB2) */
#define XM_PILA_DESDE 0x113D00u

/* Abre el volcado. maximo: cuántas entradas se anotan (0 = todas). 0 si va bien */
int xmen_oraculo_abrir(Xmen *g, const char *ruta, const char *set, u64 maximo);

/* Tras cada instrucción, con el volcado abierto */
void xmen_oraculo_despues(Xmen *g);
/* Una escritura del Z80 a un chip en su ciclo T t */
void xmen_oraculo_audio(Xmen *g, u16 dir, u8 dato, u64 t);
/* El Z80 está al día con el vblank: se guarda su RAM para la muestra */
void xmen_oraculo_vblank(Xmen *g);

#endif
