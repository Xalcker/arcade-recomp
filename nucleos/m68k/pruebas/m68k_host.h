/*
 * Anfitrión mínimo para compilar el núcleo común del 68000 en las pruebas de nucleos/m68k (test_m68k.c y m68ktest.c): cada
 * placa pone el suyo (TMNT2 y Sunset lo tienen en placas/konami-tmnt2/src) y define el tipo de la placa y su cabecera.
 * No forma parte del núcleo: el núcleo es m68k.c, m68k.h y m68k_ops.h (más el desensamblador y las ayudas del recompilador).
 */
#ifndef M68K_HOST_H
#define M68K_HOST_H

#define M68K_HOST        Placa
#define M68K_HOST_HEADER "placa.h"

/* Para la métrica (metrica.h): lo que corre con el PC bajo 0x800000 cuenta como ROM. Sin esta definición el núcleo usa
 * una por omisión que no lee el PC, y m68k.c da un aviso de variable sin usar */
#define M68K_PC_EN_ROM(g, pc) ((void)(g), (pc) < 0x800000u)

/* Sin traza de código: las pruebas no la usan (g->trace queda en NULL) */
#define M68K_TRACE(g, pc) ((void)(g), (void)(pc))

#endif
