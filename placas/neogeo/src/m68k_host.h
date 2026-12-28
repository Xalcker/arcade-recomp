/*
 * Lo que el núcleo común del 68000 (nucleos/m68k) toma de Neo Geo: el tipo de la placa, su cabecera y cómo se anota la traza del
 * intérprete.
 */
#ifndef NEOGEO_M68K_HOST_H
#define NEOGEO_M68K_HOST_H

#define M68K_HOST        Neogeo
#define M68K_HOST_HEADER "neogeo.h"

/* Para la métrica (metrica.h): es ROM el programa del cartucho y la BIOS, con sus espejos; lo demás es RAM */
#define NG_PC_EN_ROM(pc) ((pc) < NG_ROM_TAM || (pc) - NG_BIOS_BASE < 0x100000u)
#define M68K_PC_EN_ROM(g, pc) ((void)(g), NG_PC_EN_ROM(pc))

/* Con la traza activa: marca la palabra del programa del cartucho (la que el recompilador guarda en `trace`) */
#define M68K_TRACE(g, pc) do {                                              \
        if ((pc) < NG_ROM_TAM && (g)->trace && !(g)->trace[(pc) >> 1])      \
            (g)->trace[(pc) >> 1] = 0x80000000u | (pc);                     \
    } while (0)

#endif
