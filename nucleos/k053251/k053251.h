/*
 * Konami K053251: codificador de prioridades. Da la base de color de cada una de sus cinco entradas (CI0 a CI4) y su prioridad.
 * Núcleo común del repo (Simpsons, konami-tmnt2 y X-Men). Ver PROCEDENCIA.md.
 */
#ifndef K053251_H
#define K053251_H

#include <stdint.h>

enum { K053251_CI0, K053251_CI1, K053251_CI2, K053251_CI3, K053251_CI4 };

typedef struct K053251 {
    uint8_t regs[16];
    int palidx[5];       /* base de color (en códigos de 16 plumas) de CI0 a CI4 */
} K053251;

void k053251_reset(K053251 *k);
void k053251_write(K053251 *k, int off, uint8_t v);

/* Lo mismo sobre los 16 registros tal como los guarda una placa (se miran los 6 bits bajos) */
int k053251_base_de_color(const uint8_t *regs, int ci);
int k053251_prioridad(const uint8_t *regs, int ci);

/* konami_sortlayers3: ordena tres capas de mayor a menor valor de prioridad (se dibuja primero la de atrás) */
void k053251_ordenar3(int capa[3], int pri[3]);

#endif
