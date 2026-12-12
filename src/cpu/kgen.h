/* Encabezado común del código recompilado de la CPU principal. */
#ifndef KGEN_H
#define KGEN_H

#include "konami_cpu.h"
#include "mods/mods_flags.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Dentro de un bloque recompilado, saltar = fijar PC y regresar al despachador. */
#define JUMP(x) do { c->pc = (uint16_t)(x); return; } while (0)
#define RETDYN() return

void k_rt_illegal(KCpu *c);
void k_rt_badidx(KCpu *c);

typedef void (*KBlockFn)(KCpu *c);
typedef struct KBlockEntry {
    uint32_t key; /* banco << 16 | pc ; banco 0xFF = zona fija */
    KBlockFn fn;
} KBlockEntry;

extern const KBlockEntry k_block_table[];
extern const int k_block_count;

/* Ganchos de mods (src/mods/hooks.txt): ver mods_flags.h. La tabla la genera el
 * recompilador; el intérprete la consulta con el mismo significado del valor
 * devuelto (0 ejecutar, 1 omitir, 2 el gancho ya fijó PC). */
typedef int (*KHookFn)(KCpu *c);
typedef struct KHookEntry {
    uint32_t key;  /* banco << 16 | pc ; banco 0xFF = zona fija */
    uint32_t mask; /* el gancho actúa solo si (g_mods & mask) != 0 */
    KHookFn fn;
} KHookEntry;
extern const KHookEntry k_hook_table[];
extern const int k_hook_count;

#ifdef __cplusplus
}
#endif

#endif
