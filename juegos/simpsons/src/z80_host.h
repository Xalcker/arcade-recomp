/*
 * Lo que el núcleo común del Z80 (nucleos/z80) y el sonido (nucleos/konami_sonido, que dice qué es cada cosa) toman de The Simpsons. El Z80
 * no tiene E/S.
 */
#ifndef SIMPSONS_Z80_HOST_H
#define SIMPSONS_Z80_HOST_H

#include "oraculo.h"

#define Z80_HOST        Simpsons
#define Z80_HOST_HEADER "simpsons.h"

/* Los tiempos, en 1/2 147 727 000 000 de segundo: un ciclo de la CPU principal (3 MHz) y una T del Z80 (3,579545 MHz) son enteros */
#define KS_UNIDADES 2147727000000u
#define SI_CICLO    715909u
#define KS_T        600000u
#define KS_CHIP_NUM KS_T                /* el YM2151 y el K053260 llevan el reloj del Z80 */
#define KS_CHIP_DEN 1u

#define KS_YM_DIR      0xF800u
#define KS_NMI_DIR     0xFA00u
#define KS_K053260_DIR 0xFC00u
#define KS_BANCO_DIR   0xFE00u
#define KS_BANCO(g, v) ((g)->zbanco = (v) & 7u)
#define KS_ROM(g, a)   simpsons_zrom(g, a)
#define KS_VACIO       0x00u

#define KS_MUESTRAS(g)      ((g)->pcm)
#define KS_MUESTRAS_TAM     SI_PCM_TAM
/* Del YM2151 solo está conectada la salida izquierda, que suena en los dos lados */
#define KS_GANANCIA_YM      0.5f
#define KS_GANANCIA_K053260 0.5f
#define KS_YM_LADO(c)       0

#define KS_ANOTAR(g, a, v) do { if (oraculo_activo) oraculo_audio(g, a, v); } while (0)

#endif
