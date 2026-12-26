/*
 * La CPU Konami como CPU principal (ver cpu.h), sobre nucleos/konami y nucleos/konami_placa. Lo que hace cada función está en
 * cpu_familia6809.h, que comparte con el 6809.
 */
#ifndef CPU_KONAMI_H
#define CPU_KONAMI_H

#include <stdio.h>
#include <string.h>

#include "konami_correr.h"

#define CPU_NOMBRE "CPU Konami"

/* MAME da el reloj que entra al chip, que corre a la cuarta parte */
#define CPU_RELOJ_ENTRE 4u

#define C6809(n) konami_##n
#define C6809_TIPO Konami
#define C6809_K(n) KON_##n
#define C6809_ARRANQUE 5u           /* medido en The Simpsons */
#define C6809_PARADA(k) 0
#define C6809_OTRO(x, y) ((x)->bloque != (y)->bloque)
#include "cpu_familia6809.h"

#endif
