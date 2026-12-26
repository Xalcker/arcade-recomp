/*
 * Lo que pone TMNT2 en su programa sin ventana (placas/konami-tmnt2/tools/kt2run.h y placas/comun/src/run.h). `tmnt2run --ayuda`
 * dice las opciones.
 *
 * Las entradas de prueba están repetidas en mame/volcado_cuadros.lua (MAME_ENTRADA). En la RAM de --ram-final, 0x104095 es el
 * número de nivel: 0 el primero, 1 el segundo.
 */
#include <stdio.h>
#include <string.h>

#include "kt2run.h"

/* --- Las entradas de prueba --- */

/* Una moneda por jugador (monedas 1-4: bits 0-3); en un set de 2 jugadores las monedas 3 y 4 no hacen nada */
static void monedas(Kt2 *g, long k, int jugadores)
{
    kt2_pulsar_monedas(g, (u8)((1u << jugadores) - 1u), k % 500 >= 100 && k % 500 < 103);
}

/* La de la ficha: P1 con un botón o una dirección distinta cada 40 fotogramas, solo de los seis bits que tiene su puerto en MAME,
 * y todo suelto al empezar cada fotograma; el botón 1, fijo en los fotogramas 800-809 */
static void ficha(Kt2 *g, long k, const RunOpciones *o)
{
    unsigned mascara = (1u << (((unsigned)(k / 40) * 7u + o->seed) % 8u)) & 0x3Fu;
    int pulsado = (k % 40 < 8);
    if (k >= 800 && k < 810) { mascara = 0x10; pulsado = 1; }
    monedas(g, k, 1);
    kt2_pulsar(g, 0, 0xFF, 0);
    kt2_pulsar(g, 0, (u8)mascara, pulsado);
}

/* El botón 1 (y Start, si lo hay) en los fotogramas 800-809 y, después, direcciones y botones al azar (un generador fijo por
 * semilla y jugador, que cambia cada 12 fotogramas). Sirve para que el código recompilado vea más entradas que la de la ficha */
static u8 mando_al_azar(long k, unsigned seed, int j)
{
    if (k >= 800 && k < 810) return (u8)(0x10 | (kt2_run_start ? 0x80 : 0));
    if (k < 810) return 0;
    u32 r = (u32)(k / 12) * 2654435761u + seed + (u32)j * 977u;
    r ^= r >> 15; r *= 2246822519u; r ^= r >> 13;
    u8 m = (u8)(1u << (r & 3));
    if (r & 0x100) m |= (u8)(1u << ((r >> 4) & 3));
    if (k % 6 < 3) m |= 0x10;
    if ((r >> 9) & 1 && k % 24 < 10) m |= 0x20;
    if (kt2_run_start && (r >> 12) & 1 && k % 300 < 5) m |= 0x80;
    return m;
}

/* Camina a la derecha atacando sin parar, salta de vez en cuando, sube y baja por el piso, se vuelve un momento hacia atrás y, con
 * Start, lo pulsa a ratos (para continuar cuando se muere). Cada jugador va con su desfase. Con ella se recorre el primer nivel
 * (G6) */
static u8 mando_de_avanzar(long k, unsigned seed, int j)
{
    if (k >= 800 && k < 810) return (u8)(0x10 | (kt2_run_start ? 0x80 : 0));
    if (k < 810) return 0;
    long f = k + (long)j * 37 + ((long)seed - 1) * 11;
    u8 m = (f % 240 >= 200 && f % 240 < 220) ? 0x01 : 0x02;
    if (f % 8 < 4) m |= 0x10;
    if (f % 90 < 6) m |= 0x20;
    if (f / 45 % 4 == 1) m |= 0x04;
    else if (f / 45 % 4 == 3) m |= 0x08;
    if (kt2_run_start && f % 300 < 5) m |= 0x80;
    return m;
}

static void todos(Kt2 *g, long k, const RunOpciones *o, u8 (*mando)(long, unsigned, int))
{
    monedas(g, k, o->jugadores);
    for (int j = 0; j < o->jugadores; j++) {
        kt2_pulsar(g, j, 0xFF, 0);
        kt2_pulsar(g, j, mando(k, o->seed, j), 1);
    }
}

static void al_azar(Kt2 *g, long k, const RunOpciones *o) { todos(g, k, o, mando_al_azar); }
static void avanzar(Kt2 *g, long k, const RunOpciones *o) { todos(g, k, o, mando_de_avanzar); }

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda y un botón o una dirección cada 40 fotogramas)", 0, ficha },
    { "--juego", "direcciones y botones al azar", 1, al_azar },
    { "--avanzar", "camina a la derecha atacando", 1, avanzar },
};

static const RunOpcion OPCIONES[] = { KT2_RUN_OPCIONES };

/* --- Lo que solo tiene TMNT2: la protección --- */

static const char *comparar(const Kt2 *a, const Kt2 *b)
{
    const char *d = kt2_run_comparar(a, b);
    if (d) return d;
    if (memcmp(a->prot, b->prot, sizeof a->prot)) return "protección";
    if (a->est_prot_escrituras != b->est_prot_escrituras || a->est_prot_sprites != b->est_prot_sprites ||
        a->est_prot_ignoradas != b->est_prot_ignoradas) return "estadística de la protección";
    return NULL;
}

static void resumen(const Kt2 *g, const char *set)
{
    kt2_run_resumen(g, set);
    printf("%s: protección: %lu escrituras, armó %lu sprites e ignoró %lu disparos\n", set, (unsigned long)g->est_prot_escrituras,
           (unsigned long)g->est_prot_sprites, (unsigned long)g->est_prot_ignoradas);
}

const RunPlaca run_placa = {
    KT2_RUN, .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS), .comparar = comparar,
    .resumen = resumen, .revisar = kt2_run_revisar, .antes = kt2_run_antes, .opciones = OPCIONES, .n_opciones = ROM_N(OPCIONES),
};
