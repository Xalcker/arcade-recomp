/*
 * Lo que el núcleo común del 68000 (nucleos/m68k) toma de Snow Bros: el tipo de la placa, su cabecera y cómo se anota la
 * traza del intérprete. Mismo patrón que src/m68k_host.h de TMNT2.
 */
#ifndef SNOWBROS_M68K_HOST_H
#define SNOWBROS_M68K_HOST_H

#define M68K_HOST        Snowbros
#define M68K_HOST_HEADER "snowbros.h"

/* Para la métrica (metrica.h): el intérprete corre ROM con el PC bajo 0x40000; lo demás es RAM */
#define M68K_PC_EN_ROM(g, pc) ((void)(g), (pc) < 0x40000u)

/* Con la traza activa: marca la palabra de ROM de la instrucción (la RAM no se marca) */
#define M68K_TRACE(g, pc) do {                                              \
        if ((pc) < 0x40000u && (g)->trace && !(g)->trace[(pc) >> 1])        \
            (g)->trace[(pc) >> 1] = 0x80000000u | (pc);                     \
    } while (0)

#endif
