/*
 * El vídeo (ver pac_video.h). El circuito es nucleos/pacman_video: aquí solo se dice de dónde sale cada cosa.
 */
#include "pac_video.h"

u8 pac_video_control(const Pac *g) { return g->latch >> PAC_L_VOLTEO & 1 ? PACV_VOLTEO : 0; }

void pac_video_dibujar(const Pac *g, u8 *rgb)
{
    const PacmanVideo p = {
        .losetas = g->ram + PAC_VIDEO, .paletas = g->ram + PAC_COLOR, .formas = g->ram + PAC_SPRITES, .lugares = g->sprites_xy,
        .control = pac_video_control(g), .gfx_losetas = g->gfx, .gfx_sprites = g->gfx + PACV_GFX_BANCO, .proms = g->proms, .corridos = 3,
    };
    pacv_dibujar(&p, &g->corte, rgb);
}
