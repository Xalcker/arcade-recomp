/* ¿Están las ROM de un set? Las busca donde las buscará el cargador del juego (placas/comun/src/roms.c). */
#ifndef ARCADE_COMPROBAR_H
#define ARCADE_COMPROBAR_H

#include "carpetas.h"
#include "catalogo.h"

typedef struct {
    char carpeta[RUTA_MAX];     /* la que hay que darle al juego y a CMake, si no falta nada */
    int faltan, total;
    char motivo[400];           /* por qué no se puede jugar; vacío si no falta nada */
} Comprobacion;

/*
 * Busca los archivos del set en las carpetas de la lista `roms`. En cada una valen las dos formas de tener los sets:
 *
 *   <roms>/<padre>/<clon>/     los clones dentro de su padre
 *   <roms>/<clon>/             cada set en su carpeta, como en MAME
 *
 * En las dos, lo que no esté suelto se busca en los <set>.zip que haya (nucleos/zip/zip.h).
 *
 * Rápido, por nombre y tamaño (en un .zip, por el tamaño y el CRC-32 de su índice); con `a_fondo` lee cada archivo y comprueba también
 * su CRC-32. 0 si están todos.
 */
int comprobar_set(const CatJuego *j, const CatSet *s, const char *roms, int a_fondo, Comprobacion *r);

int hay_carpeta(const char *ruta);
int hay_archivo(const char *ruta);

#endif
