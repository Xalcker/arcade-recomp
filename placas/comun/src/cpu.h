/*
 * La CPU principal de una placa, como la ve el chasis. El planificador (planificador.c) y el programa sin ventana (run.c) no
 * nombran a ninguna: usan PLACA, la estructura de la placa, y las funciones cpu_* de CPU_HEADER.
 *
 *   PLACA          el tipo de la placa (el M68K_HOST de su m68k_host.h, el Z80_HOST de su z80_host.h, el KONAMI_HOST de su konami_host.h o el
 *                  M6809_HOST de su m6809_host.h)
 *   PLACA_HEADER   su cabecera
 *   CPU_HEADER     las cpu_* de esa CPU, en línea; se incluye después de PLACA_HEADER
 *
 * Es el 68000, el Z80 si se compila con PLACA_CPU_Z80, la CPU Konami con PLACA_CPU_KONAMI o el 6809 con PLACA_CPU_M6809 (lo pone arcade_chasis,
 * en comun.cmake). Una placa con un 68000 y un Z80 de sonido es de las primeras. Para otra CPU se escribe otro cpu_<nombre>.h con lo mismo que cpu_68000.h,
 * que dice qué hace cada función.
 */
#ifndef CPU_H
#define CPU_H

#ifdef PLACA_CPU_Z80

#include "z80.h"

#define PLACA        Z80_HOST
#define PLACA_HEADER Z80_HOST_HEADER
#define CPU_HEADER   "cpu_z80.h"

#elif defined PLACA_CPU_KONAMI

#include "konami.h"

#define PLACA        KONAMI_HOST
#define PLACA_HEADER KONAMI_HOST_HEADER
#define CPU_HEADER   "cpu_konami.h"

#elif defined PLACA_CPU_M6809

#include "m6809.h"

#define PLACA        M6809_HOST
#define PLACA_HEADER M6809_HOST_HEADER
#define CPU_HEADER   "cpu_m6809.h"

#else

#include "m68k.h"

#define PLACA        M68K_HOST
#define PLACA_HEADER M68K_HOST_HEADER
#define CPU_HEADER   "cpu_68000.h"

#endif

struct PLACA;

#endif
