/*
 * konami_gen: el recompilador estático de la CPU Konami (nucleos/konami) para las placas que la llevan como CPU principal. Lee el programa
 * de un set, con sus bancos, y escribe C99 con una función por tramo de código. Lo que hace cada instrucción es el texto de
 * konami_tabla.h, el mismo que compila el intérprete. Cada placa pone lo suyo en un KonamiGenPlaca y un programa de pocas líneas.
 * Procedencia en PROCEDENCIA.md.
 *
 * Se usa y escribe lo mismo que los otros (nucleos/gen/gen.h). El código generado incluye <prefijo>_recomp.h, que es de la placa e incluye
 * nucleos/konami_placa/konami_placa.h.
 *
 * El código que sale es del programa de tu set: no se versiona.
 */
#ifndef KONAMI_GEN_H
#define KONAMI_GEN_H

#include "../familia6809/familia6809_placa.h"

/* La ventana del banco la eligen las líneas de SETLN */
typedef F6809GenPlaca KonamiGenPlaca;

/* El main del recompilador de una placa */
int konami_gen(int argc, char **argv, const KonamiGenPlaca *placa);

#endif
