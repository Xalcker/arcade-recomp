/* Lo que el código generado para la placa de mentira (placa_gen.c) necesita de ella */
#ifndef PRUEBA_RECOMP_H
#define PRUEBA_RECOMP_H

#include "z80.h"
#include Z80_HOST_HEADER

int prueba_despues(struct Placa *g);
extern int prueba_reinicio;

#define Z80_PLACA_DESPUES(g) prueba_despues(g)
#define Z80_PLACA_REINICIO(g) prueba_reinicio
#include "z80_placa.h"

#endif
