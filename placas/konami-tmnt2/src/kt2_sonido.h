/*
 * Sonido de la placa konami-tmnt2: el de nucleos/konami_sonido, con el mapa de MAME (ssriders_audio_map, que usan los dos juegos) y los
 * relojes de z80_host.h. Los dos juegos solo cambian en la mezcla del K053260 (KT2_AUD_K260_GANANCIA) y en el tamaño de las muestras.
 *
 * MAME no emula el ciclo de espera de la ROM y la RAM del Z80 que dice su comentario de tmnt2_state::tmnt2; aquí tampoco (ver las fichas).
 */
#ifndef KT2_SONIDO_H
#define KT2_SONIDO_H

#include "konami_sonido.h"
#include "kt2.h"

/* El ciclo en que empieza el acceso del 68000 que está en curso: 4 antes de lo que ya cuenta g->cyc */
static inline u64 kt2_ciclo_del_acceso(const Kt2 *g) { return g->cyc > 4u ? g->cyc - 4u : 0; }

/* El 68000 lee uno de los dos bytes que le deja el Z80 (0x5C0601 y 0x5C0603), escribe uno de los suyos o le pide la IRQ (0x5C0604) */
static inline u8 kt2_sonido_leer(Kt2 *g, unsigned i) { return ks_leer(g, i, kt2_ciclo_del_acceso(g)); }
static inline void kt2_sonido_escribir(Kt2 *g, unsigned i, u8 dato) { ks_escribir(g, i, dato, kt2_ciclo_del_acceso(g)); }
static inline void kt2_sonido_kludge(Kt2 *g) { ks_pedir_irq(g, kt2_ciclo_del_acceso(g)); }

#endif
