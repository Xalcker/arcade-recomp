/*
 * El estado guardado de CPS1 (placas/comun/src/estado_placa.h): todo lo que cambia vive en Cps1, en su Cps1Sonido y, en
 * algunos piratas, en la RAM extra.
 */
#ifndef CPS1_ESTADO_H
#define CPS1_ESTADO_H

#include "cps1.h"
#include "estado_placa.h"

/* Describe el estado de g. Quien guarde a menudo puede calcular una vez el CRC-32 del programa (cps1_estado_programa, después de
 * encender: las protecciones de algunos piratas cambian la ROM) y ponerlo en e->programa, con e->rom a NULL */
void cps1_estado(Cps1 *g, EstadoPlaca *e);
u32 cps1_estado_programa(const Cps1 *g);

#endif
