/* Launcher: ventana de opciones previa al juego (dependiente de la plataforma). */
#ifndef LAUNCHER_H
#define LAUNCHER_H

#include "config.h"

enum {
    LAUNCH_QUIT = 0,     /* salir del programa */
    LAUNCH_NEW = 1,      /* partida nueva */
    LAUNCH_CONTINUE = 2  /* retomar la partida suspendida */
};

/* Muestra el launcher y devuelve LAUNCH_*. 'cfg' queda actualizada aunque se
 * salga. 'message' se muestra como aviso si no es NULL (por ejemplo, el error
 * de la partida anterior). Con 'can_resume', el botón principal es
 * «Continuar» y aparece «Nueva partida». */
int launcher_run(Config *cfg, int nblocks, int has_interp, const char *message, int can_resume);

#endif
