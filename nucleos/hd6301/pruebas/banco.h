/* El banco de pruebas del HD6301: 64 KB en los que solo se escribe la RAM (0040-013F y 8000-81FF), y lo que hace falta para anotar */
#ifndef BANCO_H
#define BANCO_H

#include <stdint.h>
#include <stdio.h>

#include "hd6301.h"

typedef struct Banco {
    Hd6301   cpu;
    uint64_t cyc;
    uint64_t inicio;            /* el ciclo de la marca, y 1 en `marca` desde ahí */
    int      marca, fin;
    FILE    *anota;             /* los accesos a la RAM, como programa_hd6301.lua. NULL: ninguno */
    const uint8_t *bancos;      /* los de 8 KB que se ponen en C000 al escribir su número en 81F0. NULL: no hay */
    int      cuantos;
    uint8_t  mem[0x10000];
} Banco;

#endif
