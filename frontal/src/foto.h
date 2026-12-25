/* Lo que se ve en la ventana, a un archivo .ppm: para las pruebas (--foto) */
#ifndef ARCADE_FOTO_H
#define ARCADE_FOTO_H

#include <SDL3/SDL.h>

/* Lo dibujado que todavía no se ha presentado. 0 si va bien */
int foto_guardar(SDL_Renderer *render, const char *ruta);

#endif
