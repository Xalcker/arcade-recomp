/*
 * El vídeo (ver puckman_video.h). El circuito es nucleos/pacman_video: aquí solo se dice de dónde sale cada cosa.
 */
#include "puckman_video.h"

u8 puckman_video_control(const Puckman *g) { return g->latch >> PM_L_VOLTEO & 1 ? PACV_VOLTEO : 0; }

void puckman_video_dibujar(const Puckman *g, u8 *rgb)
{
    const PacmanVideo p = {
        .losetas = g->ram + PM_VIDEO, .paletas = g->ram + PM_COLOR, .formas = g->ram + PM_SPRITES, .lugares = g->sprites_xy,
        .control = puckman_video_control(g), .gfx_losetas = g->gfx, .gfx_sprites = g->gfx + PACV_GFX_BANCO, .proms = g->proms, .corridos = 3,
    };
    pacv_dibujar(&p, &g->corte, rgb);
}
