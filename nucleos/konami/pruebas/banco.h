/*
 * El banco de pruebas de la CPU Konami: RAM en 0000-5FFF, un banco de 8 KB en 6000-7FFF (lo eligen las líneas de SETLN) y los últimos 32 KB
 * de la ROM en 8000-FFFF, como en The Simpsons.
 */
#ifndef BANCO_H
#define BANCO_H

#include <stdint.h>
#include <stdio.h>

#include "konami.h"

#define BANCO_ROM 0x80000u

typedef struct Banco {
    Konami   cpu;
    uint64_t cyc;
    uint32_t *trace;            /* NULL */
    uint32_t banco;             /* dónde empieza en la ROM */
    FILE    *anota;             /* los accesos a 4000-5FFF, como sonda.lua */
    int      fin;               /* se escribió en 5FFA */
    uint8_t  ram[0x6000];
    uint8_t  rom[BANCO_ROM];
} Banco;

/* Tras cada instrucción: terminó, o el programa se perdió */
static inline int banco_despues(Banco *b) { return b->fin || b->cyc > 100000000u; }

#endif
