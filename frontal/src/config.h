/*
 * La configuración común a todos los juegos y al programa `arcade` (teclas de los jugadores, volumen, pantalla completa, suavizado
 * de la imagen y carpetas de ROM) y las teclas fijas del programa.
 * Las teclas son por posición física (scancodes de SDL), no por la letra que traiga el teclado.
 */
#ifndef ARCADE_CONFIG_H
#define ARCADE_CONFIG_H

#include <SDL3/SDL.h>

#include "logica.h"

#define CONFIG_ROMS 2048

typedef struct {
    int tecla[AC_TOTAL];          /* la de cada control de jugador (0 = ninguna); las órdenes no se asignan */
    int volumen;                  /* 0 a 100 */
    int completa;
    int suave;                    /* 1: imagen interpolada al escalar (se cambia en arcade.ini: filtro_suave) */
    char roms[CONFIG_ROMS];       /* dónde busca `arcade` las ROM: carpetas separadas por «;», como el rompath de MAME */
} Config;

void config_fabrica(Config *c);
void config_teclas_de_fabrica(Config *c);
/* Lee lo que haya sobre lo que ya tiene `c`; si no hay archivo, lo deja igual. Las líneas que no entiende se avisan y se saltan */
void config_leer(Config *c, const char *ruta);
int config_guardar(const Config *c, const char *ruta);    /* 0 si va bien */

/* Marca en `pulsada` todo lo que hace esa tecla. `mayus`: si Mayús está pulsada */
void config_tecla(const Config *c, SDL_Scancode s, int mayus, uint8_t pulsada[AC_TOTAL]);
/* Las teclas que no se pueden dar a un jugador */
const int *config_reservadas(int *n);

#endif
