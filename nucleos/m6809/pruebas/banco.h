/*
 * El banco de pruebas del 6809: 4 KB de RAM en 0000-0FFF, una ventana de 16 KB con uno de 8 bancos y una zona fija hasta FFFF, como las dos CPU
 * de Double Dragon (programa_m6809.py). Con M6809_ES_6309 es la principal: la ventana está en 4000 y se elige en 3808. Sin él, la de sonido: en
 * 8000, y se elige en 0FF0.
 */
#ifndef BANCO_H
#define BANCO_H

#include <stdint.h>
#include <stdio.h>

#include "m6809.h"

#ifdef M6809_ES_6309
#define BANCO_VENTANA 0x4000u
#define BANCO_FIJA 0x8000u
#else
#define BANCO_VENTANA 0x8000u
#define BANCO_FIJA 0xC000u
#endif
#define BANCO_TAM 0x4000u
#define BANCO_ROM (8u * BANCO_TAM + 0x10000u - BANCO_FIJA)

typedef struct Banco {
    M6809    cpu;
    uint64_t cyc;
    uint32_t *trace;            /* NULL */
    uint32_t banco;             /* dónde empieza en la ROM */
    uint64_t inicio;            /* el ciclo de la primera marca, y 1 en `marca` desde ahí */
    int      marca;
    FILE    *anota;             /* los accesos a la RAM, como programa_m6809.lua */
    int      fin;               /* se escribió en 0FFA */
    uint8_t  ram[0x1000];
    uint8_t  rom[BANCO_ROM];
} Banco;

/* Tras cada instrucción: terminó, o el programa se perdió */
static inline int banco_despues(Banco *b)
{
#ifdef M6809_ES_6309
    if (b->cyc > 1000) m6809_linea_nmi(&b->cpu, 1);
#endif
    return b->fin || b->cyc > 100000000u;
}

#endif
