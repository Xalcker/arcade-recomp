/*
 * Lo que el núcleo común del 68000 (nucleos/m68k) toma de la placa konami-tmnt2: el tipo de la placa, su cabecera y cómo se
 * anota la traza del intérprete. Mismo patrón que gen/src/runtime/m68k_host.h de GENRecomp.
 */
#ifndef KT2_M68K_HOST_H
#define KT2_M68K_HOST_H

#define M68K_HOST        Kt2
#define M68K_HOST_HEADER "kt2.h"

/* Para la métrica (metrica.h): el intérprete corre ROM con el PC dentro de la ventana de ROM; lo demás es RAM */
#define M68K_PC_EN_ROM(g, pc) ((void)(g), (pc) < KT2_ROM_TAM)

/* Con la traza activa: marca la palabra de ROM de la instrucción (la RAM no se marca todavía) */
#define M68K_TRACE(g, pc) do {                                              \
        if ((pc) < KT2_ROM_TAM && (g)->trace && !(g)->trace[(pc) >> 1])     \
            (g)->trace[(pc) >> 1] = 0x80000000u | (pc);                     \
    } while (0)

#endif
