/*
 * Banderas de los mods (ajustes del usuario, no estado de la máquina).
 *
 * Este encabezado es mínimo a propósito: lo incluye el código recompilado
 * (kgen.h) y las máscaras de src/mods/hooks.txt se evalúan contra g_mods.
 */
#ifndef MODS_FLAGS_H
#define MODS_FLAGS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    MOD_LIVES      = 1u << 0, /* vidas infinitas */
    MOD_INVINCIBLE = 1u << 1, /* sin daño */
    MOD_STAGE      = 1u << 2  /* empezar en el nivel g_mod_stage */
};

/* Máscara de mods activos. 0 = el juego original, sin ningún efecto. */
extern uint32_t g_mods;

#if defined(__GNUC__) || defined(__clang__)
#define K_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
#define K_UNLIKELY(x) (x)
#endif

#ifdef __cplusplus
}
#endif

#endif
