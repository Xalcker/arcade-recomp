/*
 * La CPU principal de una placa, como la ve el chasis. El planificador (planificador.c) y el programa sin ventana (run.c) no
 * nombran a ninguna: usan PLACA, la estructura de la placa, y las funciones cpu_* de CPU_HEADER.
 *
 *   PLACA          el tipo de la placa (el M68K_HOST de su m68k_host.h)
 *   PLACA_HEADER   su cabecera
 *   CPU_HEADER     las cpu_* de esa CPU, en línea; se incluye después de PLACA_HEADER
 *
 * Para otra CPU se escribe otro cpu_<nombre>.h con lo mismo que cpu_68000.h, que dice qué hace cada función.
 */
#ifndef CPU_H
#define CPU_H

#include "m68k.h"

#define PLACA        M68K_HOST
#define PLACA_HEADER M68K_HOST_HEADER
#define CPU_HEADER   "cpu_68000.h"

struct PLACA;

#endif
