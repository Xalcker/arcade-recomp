/*
 * El vídeo: la imagen de un fotograma, sacada de las memorias de la placa. Sale como la dibuja el circuito, acostada: el monitor del
 * mueble va girado 90 grados.
 */
#ifndef PUCKMAN_VIDEO_H
#define PUCKMAN_VIDEO_H

#include "puckman.h"

#define PM_ANCHO PACV_ANCHO
#define PM_ALTO  PACV_ALTO

/* Lo que el circuito toma del latch: el volteo */
u8 puckman_video_control(const Puckman *g);

/* Dibuja la imagen en rgb (PM_ANCHO * PM_ALTO * 3 bytes, fila a fila) */
void puckman_video_dibujar(const Puckman *g, u8 *rgb);

#endif
