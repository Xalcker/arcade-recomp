/*
 * z80_gen: el recompilador estático del Z80 para las placas que lo llevan como CPU principal. Lee el programa de un set y escribe C99
 * con una función por tramo de código. El descubrimiento y la semántica de cada instrucción son los de nucleos/z80 (z80_recomp.h,
 * z80_heuristicas.h y z80_ops.h, de retrorecomp); aquí está lo que falta para una placa: sus tramos de ROM, sus semillas y los
 * archivos. Cada placa pone lo suyo en un Z80GenPlaca y un programa de pocas líneas. Procedencia en PROCEDENCIA.md.
 *
 * De la estructura de la placa usa rom, donde pone el programa para probar con el intérprete las subrutinas que toman datos detrás de
 * su llamada.
 *
 * Se usa y escribe lo mismo que el del 68000 (nucleos/gen/gen.h). El código generado incluye <prefijo>_recomp.h, que es de la placa e
 * incluye nucleos/z80_placa/z80_placa.h.
 *
 * El código que sale es del programa de tu set: no se versiona.
 */
#ifndef Z80_GEN_H
#define Z80_GEN_H

#include <stddef.h>
#include <stdint.h>

#include "bus_z80.h"

#define Z80_GEN_COPIAS 32
#define Z80_GEN_COPIA_MAX 32

/* Una rutina que el programa arma en la RAM y ejecuta ahí: dónde queda y con qué bytes. Si la modifica al correr, va una por cada forma
 * que puede tomar */
typedef struct {
    uint16_t destino;
    uint8_t  largo, bytes[Z80_GEN_COPIA_MAX];
} Z80GenCopia;

typedef struct {
    const char *programa;       /* nombre del ejecutable, para los mensajes ("puckmanrecomp") */
    const char *prefijo;        /* el código escribe <prefijo>_gen.h e incluye <prefijo>_recomp.h */
    const char *set_padre;      /* el set por omisión */
    /* El mapa de la placa: cada fila de ROM es un tramo de código. Las que se repiten en un espejo se traducen una vez, en su
     * dirección base */
    const BusZ80Mapa *mapa;
    /* Las semillas, además del reset y de las rutinas de RST: `entradas` son direcciones de código ($0066 si hay NMI); `vectores`,
     * direcciones de la tabla de IM 2, donde está la de un manejador */
    const uint16_t *entradas, *vectores;
    int n_entradas, n_vectores;
    /* Carga el programa de un set, o una imagen cruda si `imagen` no es NULL. 0 si va bien, y deja el programa y su tamaño: el byte
     * de la dirección a está en rom[a], y lo que no es ROM no se mira. El puntero vale hasta que el programa termina */
    int (*cargar)(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn);
    /* Las rutinas que el programa arma en RAM, reconocidas en él (hasta Z80_GEN_COPIAS; devuelve cuántas). NULL si la placa no conoce
     * ninguna. El código generado solo las usa mientras la memoria tenga esos bytes */
    int (*copias)(const uint8_t *rom, size_t tam, Z80GenCopia *c);
} Z80GenPlaca;

/* El main del recompilador de una placa */
int z80_gen(int argc, char **argv, const Z80GenPlaca *placa);

#endif
