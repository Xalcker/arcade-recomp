/* Registro del código recompilado de cada versión del juego (lo genera CMake en kgen_sets.c). */
#ifndef KSET_H
#define KSET_H

#include "kgen.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Código de una versión: bloques de la CPU principal (el Z80 no se recompila: corre con el núcleo común). Los bloques
 * idénticos byte a byte entre versiones son una sola función. */
typedef struct KSetCode {
    const char *id;                /* id del set (romsets.def) */
    const KBlockEntry *blocks;
    const int *nblocks;
} KSetCode;

extern const KSetCode k_set_code[];
extern const int k_set_code_count;

#ifdef __cplusplus
}
#endif

#endif
