/*
 * Temporizadores A y B, indicadores de estado y bit de ocupado del YM2151 (lo que no está en opm.h), para todas las placas que
 * lo llevan. Es la lógica de ymfm (Aaron Giles, BSD-3-Clause; el aviso está en opm_temporizadores.c), la que usa MAME 0.289:
 * A dura (1024 - NA) x 64 ciclos del chip y B (256 - NB) x 1024; el multiplicador de 16 de B corre libre, así que su primer
 * periodo es más corto en (muestras & 15) x 64; tras cada escritura el chip queda ocupado 64 ciclos.
 *
 * La unidad de tiempo la elige la placa, y `ciclo` es lo que dura en ella un ciclo del chip: 1 si ya cuenta en ciclos del chip.
 * Si su reloj no es múltiplo del del chip, se cuenta en la fracción de ciclo en que los dos son enteros (placas/konami-tmnt2):
 * redondear cada desbordamiento acumula deriva.
 */
#ifndef OPM_TEMPORIZADORES_H
#define OPM_TEMPORIZADORES_H

#include <stdint.h>

#include "opm.h"

#define OPM_NUNCA (~(uint64_t)0)

typedef struct {
    uint64_t a, b;              /* instante del próximo desbordamiento; OPM_NUNCA: parado */
    uint64_t ocupado_fin;
    uint8_t  estado;            /* bit 0: desbordó A; bit 1: desbordó B */
} OpmTemp;

void opm_temp_iniciar(OpmTemp *t);
/* Escritura del registro 0x14 en el instante `ahora` (además de opm_modo): borra indicadores (bits 4 y 5), arranca o para los
 * temporizadores (bits 0 y 1). `muestras` son las que el chip lleva en ese instante contando la del instante 0, como en ymfm
 * (m_total_clocks) */
void opm_temp_control(OpmTemp *t, const Opm *o, uint8_t dato, uint64_t ahora, uint32_t muestras, uint64_t ciclo);
/* El chip queda ocupado tras una escritura de dato */
void opm_temp_ocupar(OpmTemp *t, uint64_t ahora, uint64_t ciclo);
/* Instante del próximo desbordamiento */
uint64_t opm_temp_siguiente(const OpmTemp *t);
/* 1 si el próximo desbordamiento es el del A en modo CSM, que toca las teclas: antes hay que generar el audio hasta él */
int opm_temp_csm(const OpmTemp *t, const Opm *o);
/* Hace el desbordamiento de opm_temp_siguiente */
void opm_temp_vencer(OpmTemp *t, Opm *o, uint64_t ciclo);
/* Cuenta desde `cuanto` más tarde: para una unidad tan fina que en 64 bits caben pocos segundos. Ningún desbordamiento puede ser anterior */
void opm_temp_mover(OpmTemp *t, uint64_t cuanto);
/* Lo que se lee del registro de estado. En línea: el Z80 lo espera en un bucle, miles de lecturas por cuadro */
static inline uint8_t opm_temp_estado(const OpmTemp *t, uint64_t ahora)
{
    return (uint8_t)(t->estado | (ahora < t->ocupado_fin ? 0x80u : 0u));
}
/* La línea IRQ del chip (de nivel) */
int opm_temp_irq(const OpmTemp *t);

#endif
