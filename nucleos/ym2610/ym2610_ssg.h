/* El SSG del YM2610, por dentro del núcleo (ver ym2610_ssg.c) */
#ifndef YM2610_SSG_H
#define YM2610_SSG_H

#include "ym2610.h"

/* El reset del chip: cuentas a cero; lo último que sacó se queda */
void ym2610_ssg_reiniciar(Ym2610 *y);
/* Una escritura de un registro del SSG (0x00 a 0x0F) */
void ym2610_ssg_escribir(Ym2610 *y, unsigned registro, uint8_t dato);
/* Lo que saca en la muestra en curso, ya contada en y->muestras */
int32_t ym2610_ssg_muestra(Ym2610 *y);

#endif
