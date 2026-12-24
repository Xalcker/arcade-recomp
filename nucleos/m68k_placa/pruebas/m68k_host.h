/* La placa de las pruebas de nucleos/m68k_placa (test_m68k_placa.c), para nucleos/m68k */
#ifndef M68K_HOST_H
#define M68K_HOST_H

#define M68K_HOST        Placa
#define M68K_HOST_HEADER "placa.h"

/* Para la métrica: lo que corre con el PC bajo 0x8000 cuenta como ROM */
#define M68K_PC_EN_ROM(g, pc) ((void)(g), (pc) < 0x8000u)
#define M68K_TRACE(g, pc) ((void)(g), (void)(pc))

#endif
