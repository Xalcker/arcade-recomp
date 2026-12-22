/*
 * Funciones de los ganchos de src/mods/hooks.txt.
 *
 * Solo se llaman con el mod correspondiente activo (el código generado y el
 * intérprete comprueban g_mods antes). Devuelven 0 = ejecutar la instrucción,
 * 1 = omitirla, 2 = el gancho fijó c->pc.
 *
 * Direcciones de la RAM del juego (CPU principal):
 *  - objetos de los jugadores (0xC0 bytes cada uno): 4A40, 4B00, 4BC0, 4C80;
 *    +27 es la energía (0x28 al máximo) y +28 el daño que causa al golpear;
 *  - bloques de estado (8 bytes) desde 49D0: +0/+1 vidas más una (la pantalla
 *    muestra el valor menos uno), +2 copia de la energía para el marcador.
 */
#include "mods.h"
#include "../cpu/kgen.h"

static int is_player_object(uint16_t p)
{
    return p == 0x4A40 || p == 0x4B00 || p == 0x4BC0 || p == 0x4C80;
}

/* Guarda la energía restada en el objeto X: se omite si es de un jugador. */
int mh_damage_x(KCpu *c)
{
    return is_player_object(c->x) ? 1 : 0;
}

/* Lo mismo con el objeto U. */
int mh_damage_u(KCpu *c)
{
    return is_player_object(c->u) ? 1 : 0;
}

/* DECW [$1848]: el jugador pierde una vida. Se omite siempre. */
int mh_life_lost(KCpu *c)
{
    (void)c;
    return 1;
}
