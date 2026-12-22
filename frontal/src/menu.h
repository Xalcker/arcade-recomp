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
    MENU_OPCION,                  /* cambió la opción del juego (pag, op): su valor está en valor[pag][op] */
    MENU_APLICAR,                 /* «Guardar y reiniciar» en la página pag: sus valores están en valor[pag] */
    MENU_SALIR
} MenuOrden;

typedef struct {
    int pagina;                   /* 0 la principal, 1 la de controles, 2 una página de opciones del juego */
    int fila, fila_ctl, fila_op;
    /* las opciones del juego (arcade_juego.h): las pone menu_opciones() y quien abre el menú llena los valores */
    const ArcadePagina *paginas;
    int n_paginas;
    int valor[ARCADE_PAGINAS][ARCADE_OPCIONES];
    int antes[ARCADE_OPCIONES];   /* los de la página con «Guardar y reiniciar», al entrar */
    int pag, op;                  /* la página abierta y la opción que cambió */
    int jugador;                  /* en la de controles */
    int esperando;                /* 1: esperando la tecla nueva */
    int ranura, volumen, completa;
    unsigned ocupadas;            /* bit n: la ranura n tiene un estado guardado */
    char mensaje[80];
    char teclas[MENU_CONTROLES][24];   /* las del jugador elegido; las pone quien dibuja */
} Menu;

void menu_abrir(Menu *m, int ranura, int volumen, int completa, unsigned ocupadas);
/* Las opciones propias del juego, tras menu_abrir(). El menú principal admite ARCADE_FILAS_PROPIAS filas de ellas */
void menu_opciones(Menu *m, const ArcadePagina *paginas, int n);
MenuOrden menu_entrada(Menu *m, unsigned teclas);
/* La acción (AC_DE) del control número `fila` del jugador elegido, y la del que se está asignando */
int menu_control(const Menu *m, int fila);
int menu_control_elegido(const Menu *m);
void menu_mensaje(Menu *m, const char *texto);

/* Dibujan en una capa ARGB8888 de MENU_ANCHO x MENU_ALTO: el menú o un aviso suelto en la parte de abajo */
void menu_dibujar(const Menu *m, uint32_t *capa);
void menu_dibujar_aviso(const char *texto, uint32_t *capa);

#endif
