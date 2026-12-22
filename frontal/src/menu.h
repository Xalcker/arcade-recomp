/*
 * El menú del juego, igual en todos: lógica y dibujo, sin SDL. `principal.c` le pasa las pulsaciones (bits MI_*), ejecuta la orden
 * que devuelve y pinta encima de la imagen la capa que dibuja, de tamaño fijo para que se vea igual en todos los juegos.
 */
#ifndef ARCADE_MENU_H
#define ARCADE_MENU_H

#include "logica.h"

#define MENU_ANCHO    320
#define MENU_ALTO     240
#define MENU_RANURAS  10
#define MENU_CONTROLES 8          /* arriba, abajo, izquierda, derecha, botón 1, botón 2, start, moneda */

typedef enum {
    MENU_NADA,
    MENU_CERRAR,                  /* seguir jugando */
    MENU_RANURA,                  /* cambió la ranura */
    MENU_GUARDAR,
    MENU_CARGAR,
    MENU_REINICIAR,
    MENU_VOLUMEN,                 /* cambió el volumen */
    MENU_PANTALLA,                /* alternar pantalla completa */
    MENU_ASIGNAR,                 /* esperar la tecla nueva para menu_control_elegido() */
    MENU_FABRICA,                 /* teclas de fábrica */
    MENU_SALIR
} MenuOrden;

typedef struct {
    int pagina;                   /* 0 la principal, 1 la de controles */
    int fila, fila_ctl;
    int jugador;                  /* en la de controles */
    int esperando;                /* 1: esperando la tecla nueva */
    int ranura, volumen, completa;
    unsigned ocupadas;            /* bit n: la ranura n tiene un estado guardado */
    char mensaje[80];
    char teclas[MENU_CONTROLES][24];   /* las del jugador elegido; las pone quien dibuja */
} Menu;

void menu_abrir(Menu *m, int ranura, int volumen, int completa, unsigned ocupadas);
MenuOrden menu_entrada(Menu *m, unsigned teclas);
/* La acción (AC_DE) del control número `fila` del jugador elegido, y la del que se está asignando */
int menu_control(const Menu *m, int fila);
int menu_control_elegido(const Menu *m);
void menu_mensaje(Menu *m, const char *texto);

/* Dibujan en una capa ARGB8888 de MENU_ANCHO x MENU_ALTO: el menú o un aviso suelto en la parte de abajo */
void menu_dibujar(const Menu *m, uint32_t *capa);
void menu_dibujar_aviso(const char *texto, uint32_t *capa);

#endif
