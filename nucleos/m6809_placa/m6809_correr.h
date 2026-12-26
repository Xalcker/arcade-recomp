/*
 * El 6809 como CPU principal de una placa: el bucle que lo corre, igual con el intérprete que con el código recompilado. El bucle es el de
 * toda la familia (nucleos/familia6809/familia6809_correr.h): m6809_atender, m6809_paso y m6809_correr.
 *
 * El m6809_host.h de la placa define M6809_HOST (su estructura) y M6809_HOST_HEADER (su cabecera). De la estructura usa cpu (M6809), cyc y
 * trace: NULL, o una casilla por byte de rom. La placa pone también m6809_en_rom, y el chasis, m6809_int_ack.
 */
#ifndef M6809_CORRER_H
#define M6809_CORRER_H

#include "m6809.h"
#include M6809_HOST_HEADER

#include "metrica.h"

#define M9_SIN_ROM 0xFFFFFFFFu

#define F6809_C(n) m6809_##n
#define F6809_C_HOST struct M6809_HOST
#define F6809_C_SIN_ROM M9_SIN_ROM
#define F6809_C_EMPIEZA(k) 1
#define F6809_C_PARADA(k) ((k)->espera != 0)
#define F6809_C_TRAS(k) ((k)->cambio = 0)
#include "../familia6809/familia6809_correr.h"

#endif
