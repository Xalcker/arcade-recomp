/*
 * Los interruptores DIP en la ventana, sin SDL: la página del menú y el archivo donde se guardan, iguales en todos los juegos. Qué
 * interruptores tiene cada set lo dice su tabla (ArcadeSets.dips) y dónde está cada banco, el driver (ArcadeJuego.interruptor).
 */
#ifndef ARCADE_INTERRUPTORES_H
#define ARCADE_INTERRUPTORES_H

#include <stddef.h>

#include "arcade_juego.h"

typedef struct {
    const ArcadeJuego *j;
    void *m;
    const char *set;
    const ArcadeDips *dips;                     /* NULL: el set no tiene ninguno que se pueda cambiar */
    uint8_t fabrica[ARCADE_BANCOS], banco[ARCADE_BANCOS];
    ArcadePagina pagina;                        /* con n en 0 si no hay nada que enseñar */
    ArcadeOpcion opcion[ARCADE_OPCIONES];
    const ArcadeDip *de[ARCADE_OPCIONES];       /* el interruptor de cada opción */
} Interruptores;

/* Los de la placa recién abierta, que están como de fábrica */
void interruptores_iniciar(Interruptores *i, const ArcadeJuego *j, void *m, const char *set);
/* Vuelve a mirar la placa y rehace la página: qué interruptores hay puede depender de cómo esté otro, y F2 mueve alguno */
void interruptores_mirar(Interruptores *i);
int  interruptores_puesto(const Interruptores *i, int op);              /* la posición del valor de esa opción */
void interruptores_poner(Interruptores *i, int op, int valor);          /* también en la placa */

/* Una línea del archivo: 0 si vale. Las vacías y las que empiezan con # valen y no cambian nada */
int interruptores_linea(Interruptores *i, const char *linea);
/* El archivo: una línea por cada interruptor que no está como de fábrica. Devuelve los bytes, sin el cero final */
size_t interruptores_texto(const Interruptores *i, char *dst, size_t n);

#endif
