/* La parte FM del YM2610, por dentro del núcleo (ver ym2610_fm.c) */
#ifndef YM2610_FM_H
#define YM2610_FM_H

#include "ym2610.h"

/* El reset del chip: operadores y canales parados y los registros con su valor de reset */
void ym2610_fm_reiniciar(Ym2610 *y);
/* Una escritura de un registro de FM (0x1D a 0xFF, y 0x130 a 0x1FF) */
void ym2610_fm_escribir(Ym2610 *y, unsigned registro, uint8_t dato);
/* El desbordamiento del temporizador A en el modo CSM: pulsa las teclas del canal 2 */
void ym2610_fm_csm(Ym2610 *y);
/* El reloj de una muestra (cuenta las muestras y la envolvente) y lo que sacan los canales, sin recortar */
void ym2610_fm_muestra(Ym2610 *y, int32_t salida[2]);

#endif
