/*
 * Lo que el núcleo común del Z80 (nucleos/z80) y el sonido (nucleos/konami_sonido, que dice qué es cada cosa) toman de la placa
 * konami-tmnt2. El Z80 del arcade no tiene E/S (MAME: ssriders_audio_map, que usan los dos juegos, solo tiene memoria), así que no define
 * Z80_IO_AT: el valor por defecto de z80_ops.h basta.
 */
#ifndef KT2_Z80_HOST_H
#define KT2_Z80_HOST_H

#include "oraculo.h"

#define Z80_HOST        Kt2
#define Z80_HOST_HEADER "kt2.h"

/* Los tiempos, en ciclos del 68000 (16 MHz) */
#define KS_UNIDADES 16000000u
#define KS_T        2u
#define KS_CHIP_NUM 3200000u            /* 16 / 3,579545 */
#define KS_CHIP_DEN 715909u

#define KS_YM_DIR      0xF800u
#define KS_K053260_DIR 0xFA00u
#define KS_NMI_DIR     0xFC00u          /* MAME: sound_arm_nmi_w */
#define KS_ROM(g, a)   ((int)(g)->zrom[a])
#define KS_VACIO       0xFFu

#define KS_MUESTRAS(g)      ((g)->kmuestras)
#define KS_MUESTRAS_TAM     KT2_KMUESTRAS_TAM
#define KS_GANANCIA_YM      1.0f
#define KS_GANANCIA_K053260 KT2_AUD_K260_GANANCIA
#define KS_YM_LADO(c)       (c)

#define KS_ANOTAR(g, a, v) do { if (oraculo_activo) oraculo_audio(g, a, v); } while (0)

#endif
