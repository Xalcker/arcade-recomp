/*
 * Mods de juego (vidas infinitas, invencibilidad, nivel inicial).
 *
 * Garantía: con g_mods == 0 el juego se comporta exactamente como el original
 * (cada cuadro de video, cada muestra de audio y todo el estado, bit a bit).
 * Los mods son un ajuste del usuario, NO parte del estado de la máquina: no
 * se guardan en los estados guardados ni en el rebobinado.
 *
 * Hay dos mecanismos:
 *  - ganchos en el código recompilado (src/mods/hooks.txt + hooks.c): el código
 *    generado llama a una función C en una instrucción concreta, detrás de una
 *    sola comparación contra g_mods;
 *  - parches de RAM una vez por cuadro (mods_frame), llamados al inicio de
 *    machine_run_frame.
 */
#ifndef MODS_H
#define MODS_H

#include "mods_flags.h"
#include "../machine/simpsons.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MOD_STAGE_MIN 1
#define MOD_STAGE_MAX 8

extern int g_mod_stage; /* nivel inicial 1..8 (solo se usa con MOD_STAGE) */

/* Activa los mods indicados (reemplaza el conjunto anterior). Se puede llamar
 * en cualquier momento, también con la partida en marcha. */
void mods_set(uint32_t flags, int stage);

/* Interpreta "vidas,invencible,nivel=3". Devuelve 0 si está bien; si
 * no, escribe el motivo en err y devuelve -1 (flags y stage no se tocan). */
int mods_parse(const char *spec, uint32_t *flags, int *stage, char *err, int errlen);
/* Operación inversa de mods_parse. */
void mods_format(uint32_t flags, int stage, char *out, int outlen);

/* Nombre para mostrar en la interfaz ("Vidas infinitas", ...) de un bit MOD_*. */
const char *mods_label(uint32_t bit);

/* Parches por cuadro; llamar al inicio de machine_run_frame. No hace nada con g_mods == 0. */
void mods_frame(Machine *m);

#ifdef __cplusplus
}
#endif

#endif
