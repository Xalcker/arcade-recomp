/*
 * Lo que el núcleo común del 68000 (nucleos/m68k) toma de X-Men: el tipo de la placa, su cabecera y cómo se anota la traza
 * del intérprete. Mismo patrón que src/m68k_host.h de Snow Bros.
 */
#ifndef XMEN_M68K_HOST_H
#define XMEN_M68K_HOST_H

#define M68K_HOST        Xmen
#define M68K_HOST_HEADER "xmen.h"

/* Para la métrica (metrica.h): el intérprete corre ROM con el PC bajo 0x100000; lo demás es RAM */
#define M68K_PC_EN_ROM(g, pc) ((void)(g), (pc) < 0x100000u)

/* Con la traza activa: marca la palabra de ROM de la instrucción (la RAM no se marca) */
#define M68K_TRACE(g, pc) do {                                              \
        if ((pc) < 0x100000u && (g)->trace && !(g)->trace[(pc) >> 1])       \
            (g)->trace[(pc) >> 1] = 0x80000000u | (pc);                     \
    } while (0)

#endif
