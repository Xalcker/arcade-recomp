/*
 * Lo que el núcleo común del 68000 (src/cpu/m68k, copiado de retrorecomp/shared) toma de
 * Sunset Riders: el tipo de la placa, su cabecera y cómo se anota la traza del intérprete.
 * Mismo patrón que gen/src/runtime/m68k_host.h de GENRecomp.
 */
#ifndef SS_M68K_HOST_H
#define SS_M68K_HOST_H

#define M68K_HOST        Ss
#define M68K_HOST_HEADER "ss.h"

/* Para la métrica (metrica.h): el intérprete corre ROM con el PC en 0x000000-0x0BFFFF; lo demás es RAM */
#define M68K_PC_EN_ROM(g, pc) ((pc) < 0xC0000u)

/* Con la traza activa: marca la palabra de ROM de la instrucción (la RAM no se marca en F1) */
#define M68K_TRACE(g, pc) do {                                              \
        if ((pc) < 0xC0000u && (g)->trace && !(g)->trace[(pc) >> 1])        \
            (g)->trace[(pc) >> 1] = 0x80000000u | (pc);                     \
    } while (0)

#endif
