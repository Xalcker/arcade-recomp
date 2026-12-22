/*
 * Rebobinado, igual en todos los juegos y sin SDL. Cada `cada` cuadros se guarda el estado completo junto con las entradas de los
 * cuadros que llevan desde la instantánea anterior. La imagen no es parte del estado: para retroceder se carga la instantánea de
 * antes y se repiten esas entradas; la placa es determinista, así que se llega al mismo estado, ya con su imagen.
 */
#ifndef ARCADE_REBOBINADO_H
#define ARCADE_REBOBINADO_H

#include "arcade_juego.h"

typedef struct Rebobinado Rebobinado;

/* presupuesto: lo más que pueden ocupar los estados guardados; al pasarlo se olvida lo más viejo. NULL sin memoria */
Rebobinado *rebobinado_nuevo(int cada, size_t presupuesto);
void rebobinado_libre(Rebobinado *r);
/* Tras reiniciar o cargar un estado: la historia ya no vale */
void rebobinado_olvidar(Rebobinado *r);

/* Tras cada cuadro jugado, con sus entradas. 1 si toca llamar a rebobinado_guardar con el estado */
int rebobinado_cuadro(Rebobinado *r, const ArcadeEntradas *e);
void rebobinado_guardar(Rebobinado *r, const uint8_t *estado, size_t n);

/* Un paso atrás. 1 si hay a dónde: carga *estado (de *n bytes) y corre los *cuantas cuadros de *entradas; lo posterior se olvida.
 * 0 si ya no queda historia (la placa se deja como está) */
int rebobinado_atras(Rebobinado *r, const uint8_t **estado, size_t *n, const ArcadeEntradas **entradas, int *cuantas);

int rebobinado_cuantas(const Rebobinado *r);     /* instantáneas guardadas */

#endif
