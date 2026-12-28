/*
 * m68k_gen: el recompilador estático del 68000, común a las placas. Lee el programa de un set y escribe C99 con una función
 * por tramo de código; cada instrucción llama a la de su código de operación, que es la k_* de nucleos/m68k/m68k_ops.h con el
 * código constante. Cada placa pone lo suyo en un M68kGenPlaca y un programa de pocas líneas (placas/cps1/tools/cps1recomp.c).
 * Procedencia en PROCEDENCIA.md.
 *
 * Cómo se usa y qué archivos escribe es lo mismo en todos los recompiladores: nucleos/gen/gen.h. El código generado incluye
 * <prefijo>_recomp.h, que es de la placa: dice qué hace tras cada instrucción e incluye nucleos/m68k_placa/m68k_placa.h, que
 * define lo que el código generado necesita:
 *
 *   - RecompFn (int (*)(<tipo> *g)) y las macros AFTER(npc) y LEAVE(pc) del fin de cada instrucción;
 *   - RecompFn ram_lookup(<tipo> *g, u32 pc), para un PC fuera del programa;
 *   - la declaración de recomp_lookup, que define dispatch.c.
 *
 * El código que sale es del programa de tu set: no se versiona.
 */
#ifndef M68K_GEN_H
#define M68K_GEN_H

#include <stddef.h>
#include <stdint.h>

#include "bus.h"

#define M68K_GEN_COPIAS 32

/* Una rutina que el programa arma en la RAM y ejecuta ahí: dónde queda y con qué bytes (en el orden del bus) */
typedef struct {
    uint32_t destino, largo;    /* el destino, de 24 bits */
    uint8_t alto;               /* el byte alto del PC mientras corre: 0, o FF si se llega con una dirección corta (jsr $1E4(a6), con a6 = FFFF90DA) */
    uint8_t bytes[4096];
} M68kGenCopia;

#define M68K_GEN_TRAMOS 4

/* Otra ROM con código, fuera del programa: la BIOS de Neo Geo en $C00000. Se traduce como el programa, sin comprobar nada al
 * correr, y los saltos de una a otra se siguen */
typedef struct {
    uint32_t destino, largo;    /* dónde la ve la CPU (de 24 bits, detrás del programa) y cuánto mide; los dos pares */
    const uint8_t *bytes;       /* en el orden del bus; valen hasta que el programa termina */
    int vectores;               /* entradas de la tabla de vectores que trae al principio; 0 = ninguna */
} M68kGenTramo;

typedef struct {
    const char *programa;       /* nombre del ejecutable, para los mensajes ("sf2recomp") */
    const char *tipo;           /* la estructura de la placa ("Cps1") */
    const char *prefijo;        /* el código escribe <prefijo>_gen.h e incluye <prefijo>_recomp.h */
    const char *set_padre;      /* el set por omisión */
    int vectores;               /* entradas de la tabla de vectores que usa la placa: son las semillas del análisis */
    uint32_t codigo_desde;      /* la dirección más baja donde puede haber código (lo de antes es la tabla de vectores) */
    /* El mapa de la placa (nucleos/bus): una dirección absoluta fuera de él delata datos tomados por código, y un acceso a su
     * RAM o a sus chips es señal de que un tramo suelto es código */
    const BusMapa *mapa;
    /* Carga el programa de un set, o una imagen cruda si `imagen` no es NULL. 0 si va bien, y deja el programa (en el orden
     * del bus) y su tamaño, que es par; el puntero vale hasta que el programa termina */
    int (*cargar)(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn);
    /* Las rutinas que el programa arma en RAM, reconocidas en él (hasta M68K_GEN_COPIAS; devuelve cuántas). NULL si la placa
     * no conoce ninguna. El código generado solo las usa mientras la memoria tenga esos bytes */
    int (*copias)(const uint8_t *rom, size_t tam, M68kGenCopia *c);
    /* Las ROM con código fuera del programa (hasta M68K_GEN_TRAMOS, sin pisarse; devuelve cuántas). NULL si no hay. Se llama
     * después de cargar */
    int (*tramos)(M68kGenTramo *t);
} M68kGenPlaca;

/* El main del recompilador de una placa */
int m68k_gen(int argc, char **argv, const M68kGenPlaca *placa);

#endif
