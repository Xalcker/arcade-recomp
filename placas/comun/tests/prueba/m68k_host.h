/* La placa de las pruebas del run común (placa.c), para nucleos/m68k */
#ifndef M68K_HOST_H
#define M68K_HOST_H

#define M68K_HOST        Prueba
#define M68K_HOST_HEADER "placa.h"

#define M68K_PC_EN_ROM(g, pc) ((void)(g), (pc) < 0x1000u)
#define M68K_TRACE(g, pc) do {                                             \
        if ((pc) < 0x1000u && (g)->trace && !(g)->trace[(pc) >> 1])        \
            (g)->trace[(pc) >> 1] = 0x80000000u | (pc);                    \
    } while (0)

#endif
