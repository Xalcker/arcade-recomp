/*
 * Prepara un set: CMake y Ninja en build/juegos/<set>/, con la raíz del repo como carpeta de trabajo. Corre aparte, así que quien lo
 * pide puede seguir dibujando: empieza, se le pregunta de vez en cuando cómo va y, al acabar, el ejecutable está en
 * preparar_ejecutable(). Lo que escriben los dos programas queda en build/juegos/<set>/arcade.log.
 */
#ifndef ARCADE_PREPARAR_H
#define ARCADE_PREPARAR_H

#include <SDL3/SDL.h>

#include "catalogo.h"

#define PREPARAR_LINEAS 14
#define PREPARAR_LARGO  240

typedef struct {
    const CatJuego *juego;
    const CatSet *set;
    int paso;                   /* 0: CMake; 1: Ninja */
    int hechos, total;          /* los pasos de Ninja; total 0 si todavía no se sabe */
    char lineas[PREPARAR_LINEAS][PREPARAR_LARGO];      /* lo último que escribieron, en círculo */
    int escritas;
    char registro[200];         /* el archivo con todo */
    /* suyo */
    SDL_Process *proceso;
    void *grupo;                /* en Windows, ese programa y todo lo que lanza */
    SDL_IOStream *archivo;
    char media[PREPARAR_LARGO]; /* la línea que va llegando */
    size_t media_n;
} Preparacion;

typedef enum { PREPARAR_SIGUE, PREPARAR_LISTO, PREPARAR_MAL } PrepararEstado;

/* `carpeta`: la de las ROM que dio comprobar_set, con la ruta completa. 0 si arranca; si no, el motivo en err */
int preparar_empezar(Preparacion *p, const CatJuego *j, const CatSet *s, const char *carpeta, char *err, size_t errn);
/* Lee lo que haya llegado, sin esperar. Con LISTO y con MAL ya no hay nada corriendo */
PrepararEstado preparar_seguir(Preparacion *p);
void preparar_cancelar(Preparacion *p);
/* La i-ésima línea de lo último que escribieron, de la más vieja a la más nueva, o NULL */
const char *preparar_linea(const Preparacion *p, int i);

/* build/juegos/<set>/<id>[.exe], desde la raíz del repo */
void preparar_ejecutable(const CatJuego *j, const CatSet *s, char *dst, size_t n);

#endif
