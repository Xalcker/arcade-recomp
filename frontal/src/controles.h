/*
 * El teclado, los mandos y el guion de pruebas convertidos en acciones (logica.h). Lo usan la ventana de los juegos y el programa
 * `arcade`.
 */
#ifndef ARCADE_CONTROLES_H
#define ARCADE_CONTROLES_H

#include "config.h"
#include "logica.h"

/* Al conectar o desconectar un mando (SDL_EVENT_GAMEPAD_ADDED y REMOVED), y al terminar */
void controles_mando_abrir(SDL_JoystickID id);
void controles_mando_cerrar(SDL_JoystickID id);
void controles_cerrar(void);

/* Marca lo que está pulsado ahora. `botones`: los que tiene el juego, que deciden cómo se reparten en un mando */
void controles_leer(const Config *c, int botones, uint8_t pulsada[AC_TOTAL]);

/* El guion en lugar del teclado y los mandos. Devuelve la tecla que empieza a pulsarse en esa vuelta, o ninguna */
SDL_Scancode controles_guion(const ArcadeGuion *g, long vuelta, const Config *c, uint8_t pulsada[AC_TOTAL]);

#endif
