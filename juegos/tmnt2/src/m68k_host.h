/*
 * Lo que el núcleo común del 68000 (nucleos/m68k, de arcade-recomp) toma de TMNT2: el tipo de la placa, su cabecera y cómo se
 * anota la traza del intérprete. Mismo patrón que src/machine/m68k_host.h de Sunset Riders.
 */
#ifndef TMNT2_M68K_HOST_H
#define TMNT2_M68K_HOST_H

#define M68K_HOST        Tmnt2
#define M68K_HOST_HEADER "tmnt2.h"

/* Para la métrica (metrica.h): el intérprete corre ROM con el PC bajo 0x100000 (la ventana de ROM); lo demás es RAM */
#define M68K_PC_EN_ROM(g, pc) ((void)(g), (pc) < 0x100000u)

/* Con la traza activa: marca la palabra de ROM de la instrucción (la RAM no se marca todavía) */
#define M68K_TRACE(g, pc) do {                                              \
        if ((pc) < 0x100000u && (g)->trace && !(g)->trace[(pc) >> 1])       \
            (g)->trace[(pc) >> 1] = 0x80000000u | (pc);                     \
    } while (0)

#endif
