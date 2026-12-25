/*
 * The Simpsons descrito como tabla (placas/comun/src/arcade_maquina.h): la máquina, escrita en simpsons_maquina.c, y los sets, que
 * salen de la ficha.md en simpsons_sets.c. Los archivos de cada set los sabe el cargador del juego (machine/romsets.def).
 */
#ifndef SIMPSONS_MAQUINA_H
#define SIMPSONS_MAQUINA_H

#include "arcade_maquina.h"

extern const ArcadeMaquina simpsons_maquina;
extern const ArcadeSets simpsons_sets;

/* El título de un set, o el mismo nombre si el juego no lo tiene (el de un estado guardado puede ser cualquiera) */
const char *simpsons_titulo(const char *set);

#endif
