/*
 * OKI MSM5205: una voz ADPCM. No lee la ROM: a cada pulso de su reloj VCK toma el nibble que la placa le puso en las patas y saca la señal
 * siguiente por un DAC de 10 bits. Con la pata RESET alta, calla.
 *
 * El VCK lo hace el propio chip, y su frecuencia es la del cristal entre 96, 64 o 48, según dos patas. Al bajar, avisa a la placa, y
 * MSM5205_TRAS_VCK ciclos después toma el dato. Aquí no hay reloj: la placa lleva la cuenta y llama a msm5205_tomar.
 *
 * La cuenta del ADPCM es la de todos los chips de OKI (nucleos/oki_adpcm).
 */
#ifndef MSM5205_H
#define MSM5205_H

#include <stdint.h>

/* Los ciclos del cristal que dura un VCK, y los que pasan desde que baja hasta que el chip toma el dato */
enum { MSM5205_S96 = 96, MSM5205_S64 = 64, MSM5205_S48 = 48, MSM5205_TRAS_VCK = 6 };

typedef struct {
    int16_t senal;              /* 12 bits con signo */
    uint8_t paso;               /* de 0 a 48 */
    uint8_t dato;               /* lo que hay en las patas */
    uint8_t callado;            /* la pata RESET */
} Msm5205;

void msm5205_iniciar(Msm5205 *m);
static inline void msm5205_dato(Msm5205 *m, unsigned nibble) { m->dato = nibble & 15u; }
static inline void msm5205_callar(Msm5205 *m, int nivel) { m->callado = nivel != 0; }

/* Toma el dato y calcula la señal siguiente */
void msm5205_tomar(Msm5205 *m);

/* Lo que sale: los 10 bits altos de la señal, sobre un fondo de escala de MSM5205_ESCALA */
#define MSM5205_ESCALA 4096
static inline int msm5205_salida(const Msm5205 *m) { return m->senal & ~3; }

#endif
