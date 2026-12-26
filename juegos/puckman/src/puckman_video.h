/*
 * El vídeo: la imagen de un fotograma, sacada de las memorias de la placa. Sale como la dibuja el circuito, acostada: el monitor del
 * mueble va girado 90 grados.
 */
#ifndef PUCKMAN_VIDEO_H
#define PUCKMAN_VIDEO_H

#include "puckman.h"

#define PM_ANCHO 288
#define PM_ALTO  224

/* El Z80 está escribiendo algo que se ve: `donde`, un byte de la RAM desde PM_RAM_BASE, de sprites_xy o el latch; `antes`, lo que hay.
 * MAME corta el cuadro a media instrucción, y lo que se escribe después no sale en su imagen */
#define PM_VISTA_XY    PM_RAM_TAM
#define PM_VISTA_LATCH (PM_VISTA_XY + 16u)
void puckman_video_escribir(Puckman *g, unsigned donde, u8 antes, u64 ciclo);

/* Dibuja la imagen en rgb (PM_ANCHO * PM_ALTO * 3 bytes, fila a fila) */
void puckman_video_dibujar(const Puckman *g, u8 *rgb);

#endif
