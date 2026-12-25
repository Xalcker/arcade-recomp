#include <stdint.h>
#include <stdio.h>

#include "foto.h"

int foto_guardar(SDL_Renderer *render, const char *ruta)
{
    SDL_Surface *leida = SDL_RenderReadPixels(render, NULL);
    SDL_Surface *rgb = leida ? SDL_ConvertSurface(leida, SDL_PIXELFORMAT_RGB24) : NULL;
    FILE *f = rgb ? fopen(ruta, "wb") : NULL;
    int mal = !f;
    if (f) {
        fprintf(f, "P6\n%d %d\n255\n", rgb->w, rgb->h);
        for (int y = 0; y < rgb->h; y++)
            if (fwrite((const uint8_t *)rgb->pixels + (size_t)y * (size_t)rgb->pitch, 3, (size_t)rgb->w, f) != (size_t)rgb->w) mal = 1;
        if (fclose(f) != 0) mal = 1;
    }
    SDL_DestroySurface(rgb);
    SDL_DestroySurface(leida);
    return mal;
}
