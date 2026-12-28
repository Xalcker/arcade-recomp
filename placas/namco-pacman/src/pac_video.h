/*
 * El vídeo: la imagen de un fotograma, sacada de las memorias de la placa. Sale como la dibuja el circuito, acostada: el monitor del
 * mueble va girado 90 grados.
 */
#ifndef PAC_VIDEO_H
#define PAC_VIDEO_H

#include "pac.h"

#define PAC_ANCHO PACV_ANCHO
#define PAC_ALTO  PACV_ALTO

/* Lo que el circuito toma del latch: el volteo */
u8 pac_video_control(const Pac *g);

/* Dibuja la imagen en rgb (PAC_ANCHO * PAC_ALTO * 3 bytes, fila a fila) */
void pac_video_dibujar(const Pac *g, u8 *rgb);

#endif
