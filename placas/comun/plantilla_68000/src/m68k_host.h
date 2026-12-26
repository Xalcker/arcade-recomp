/*
 * Lo que el núcleo común del 68000 (nucleos/m68k) toma de este juego: el tipo de la placa, su cabecera y cómo se anota la traza.
 */
#ifndef MIJUEGO_M68K_HOST_H
#define MIJUEGO_M68K_HOST_H

#define M68K_HOST        Mijuego
#define M68K_HOST_HEADER "mijuego.h"

/* Para la métrica (metrica.h): dónde corre ROM */
#define M68K_PC_EN_ROM(g, pc) ((void)(g), (pc) < MIJUEGO_ROM_TAM)

/* Con la traza activa: marca la palabra de ROM de la instrucción (la RAM no se marca) */
#define M68K_TRACE(g, pc) do {                                                      \
        if ((pc) < MIJUEGO_ROM_TAM && (g)->trace && !(g)->trace[(pc) >> 1])         \
            (g)->trace[(pc) >> 1] = 0x80000000u | (pc);                             \
    } while (0)

#endif
