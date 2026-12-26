/*
 * El vídeo: la imagen de un fotograma, sacada de las memorias de la placa. Sale como la dibuja el circuito, acostada: el monitor del
 * mueble va girado 90 grados.
 */
#ifndef PUCKMAN_VIDEO_H
#define PUCKMAN_VIDEO_H

#include "puckman.h"

#define PM_ANCHO 288
#define PM_ALTO  224

/* Dibuja la imagen en rgb (PM_ANCHO * PM_ALTO * 3 bytes, fila a fila) */
void puckman_video_dibujar(const Puckman *g, u8 *rgb);

#endif
