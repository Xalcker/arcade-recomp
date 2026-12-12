/* Registro del código recompilado de cada versión del juego (lo genera CMake en kgen_sets.c). */
#ifndef KSET_H
#define KSET_H

#include "kgen.h"

#ifdef __cplusplus
extern "C" {
#endif

struct ZEntry;

/* Código de una versión: bloques de la CPU principal y del Z80. Las versiones con el mismo
 * programa de sonido comparten la tabla del Z80, y los bloques de la CPU principal idénticos
 * byte a byte entre versiones son una sola función. */
typedef struct KSetCode {
    const char *id;                /* id del set (romsets.def) */
    const KBlockEntry *blocks;
    const int *nblocks;
    const struct ZEntry *zblocks;
    const int *znblocks;
} KSetCode;

extern const KSetCode k_set_code[];
extern const int k_set_code_count;

#ifdef __cplusplus
}
#endif

#endif
