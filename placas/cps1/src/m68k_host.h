/*
 * Lo que el núcleo común del 68000 (nucleos/m68k) toma de la placa CPS1: el tipo, su cabecera y cómo se anota la traza
 * del intérprete. Mismo patrón que src/m68k_host.h de TMNT2 y de Sunset Riders.
 */
#ifndef CPS1_M68K_HOST_H
#define CPS1_M68K_HOST_H

#define M68K_HOST        Cps1
#define M68K_HOST_HEADER "cps1.h"

/* Para la métrica (metrica.h): el intérprete corre ROM con el PC bajo 0x400000 (la ventana de ROM); lo demás es RAM */
#define M68K_PC_EN_ROM(g, pc) ((void)(g), (pc) < 0x400000u)

/* Con la traza activa: marca la palabra de ROM de la instrucción, y la que corre desde la RAM la anota run.c */
#define M68K_TRACE(g, pc) do {                                              \
        if ((pc) >= 0x400000u) {                                            \
            if (m68k_ram_trace) m68k_ram_trace(g, pc);                      \
        } else if ((g)->trace && !(g)->trace[(pc) >> 1]) {                  \
            (g)->trace[(pc) >> 1] = 0x80000000u | (pc);                     \
        }                                                                   \
    } while (0)

#endif
