/*
 * m6809_gen: el recompilador estático del 6809 (nucleos/m6809) para las placas que lo llevan como CPU principal. Lee el programa de un set,
 * con sus bancos, y escribe C99 con una función por tramo de código. Lo que hace cada instrucción es el texto de m6809_tabla.h, el mismo que
 * compila el intérprete. Cada placa pone lo suyo en un M6809GenPlaca y un programa de pocas líneas. Procedencia en PROCEDENCIA.md.
 *
 * Se usa y escribe lo mismo que los otros (nucleos/gen/gen.h). El código generado incluye <prefijo>_recomp.h, que es de la placa e incluye
 * nucleos/m6809_placa/m6809_placa.h.
 *
 * El código que sale es del programa de tu set: no se versiona.
 */
#ifndef M6809_GEN_H
#define M6809_GEN_H

#include "../familia6809/familia6809_placa.h"

/* La ventana del banco la elige una escritura en banco_puerto. Sin bancos, banco_tam es el tamaño de la parte fija y banco_mascara, 0 */
typedef F6809GenPlaca M6809GenPlaca;

/* El main del recompilador de una placa */
int m6809_gen(int argc, char **argv, const M6809GenPlaca *placa);

#endif
