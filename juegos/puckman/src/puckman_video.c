/*
 * El vídeo (ver puckman_video.h).
 */
#include <string.h>

#include "puckman_video.h"

/* POR COMPLETAR (G4): colores, losetas y sprites. Hasta entonces, la pantalla en negro */
void puckman_video_dibujar(const Puckman *g, u8 *rgb)
{
    (void)g;
    memset(rgb, 0, PM_ANCHO * PM_ALTO * 3);
}
