/*
 * La pantalla del programa: la lista de juegos, las versiones de cada uno, las carpetas de ROM y lo que se ve mientras se prepara.
 * Sin SDL: recibe pulsaciones, dice qué hay que hacer y se dibuja en una capa de píxeles.
 */
#ifndef ARCADE_LISTA_H
#define ARCADE_LISTA_H

#include <stdint.h>

#include "catalogo.h"

#define LISTA_ANCHO   480
#define LISTA_ALTO    360
#define LISTA_DETALLE 14

/* Cómo está un set; van de menos a más, y un juego muestra lo mejor que tenga entre los suyos */
typedef enum { SET_SIN_MIRAR, SET_SIN_ROM, SET_INCOMPLETO, SET_COMPLETO, SET_LISTO } SetEstado;

typedef enum { LISTA_JUEGOS, LISTA_VERSIONES, LISTA_CARPETAS, LISTA_OCUPADA, LISTA_FALLO, LISTA_PAGINAS } ListaPagina;

typedef enum {
    LISTA_NADA,
    LISTA_ABRIR,            /* el set lista_juego(), lista_version() */
    LISTA_AGREGAR,          /* elegir una carpeta de ROM */
    LISTA_QUITAR,           /* la carpeta sel[LISTA_CARPETAS] */
    LISTA_CANCELAR,         /* lo que se está preparando */
    LISTA_SALIR
} ListaOrden;

typedef struct {
    const Catalogo *cat;
    uint8_t **estado;           /* SetEstado de cada set: estado[juego][i] */
    const char *roms;           /* las carpetas de ROM (carpetas.h) */
    ListaPagina pagina, antes;  /* antes: a la que se vuelve al acabar de preparar */
    int sel[LISTA_PAGINAS];
    int elegido;                /* el juego del que se ven las versiones */
    char mensaje[400];
    int malo;                   /* el mensaje es de algo que no se pudo hacer */
    char falta[400];            /* lo que le falta al set en el que se está; se ve si no hay mensaje */
    char titulo[160];           /* de lo que se prepara */
    int hechos, total;          /* total 0: todavía no se sabe */
    char detalle[LISTA_DETALLE][240];      /* al fallar, lo último que se escribió */
    int n_detalle;
} Lista;

int lista_nueva(Lista *l, const Catalogo *cat, const char *roms);      /* 0 si va bien */
void lista_libre(Lista *l);

/* `teclas`: bits MI_* de logica.h */
ListaOrden lista_entrada(Lista *l, unsigned teclas);

/* El juego y la versión en los que se está, o -1. En la lista de juegos, la versión es la que se abriría: el padre si tiene sus
 * ROM o, si no, la primera que las tenga */
int lista_juego(const Lista *l);
int lista_version(const Lista *l);

void lista_mensaje(Lista *l, int malo, const char *texto);
void lista_ocupar(Lista *l, const char *titulo);       /* empieza a preparar */
void lista_volver(Lista *l);                           /* a la página de antes */

void lista_dibujar(const Lista *l, uint32_t *capa);    /* ARGB8888, LISTA_ANCHO x LISTA_ALTO */

#endif
