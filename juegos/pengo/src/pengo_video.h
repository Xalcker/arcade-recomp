/*
 * El vídeo: la imagen de un fotograma, sacada de las memorias de la placa. Sale como la dibuja el circuito, acostada: el monitor del
 * mueble va girado 90 grados.
 */
#ifndef PENGO_VIDEO_H
#define PENGO_VIDEO_H

#include "pengo.h"

#define PENGO_ANCHO PACV_ANCHO
#define PENGO_ALTO  PACV_ALTO

/* Lo que el circuito toma del latch: el volteo y qué mitad de los gráficos, de las paletas y de los colores se usa */
u8 pengo_video_control(const Pengo *g);

/* Dibuja la imagen en rgb (PENGO_ANCHO * PENGO_ALTO * 3 bytes, fila a fila) */
void pengo_video_dibujar(const Pengo *g, u8 *rgb);

#endif
