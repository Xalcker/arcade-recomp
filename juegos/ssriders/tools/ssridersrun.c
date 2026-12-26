/*
 * Lo que pone Sunset Riders en su programa sin ventana (placas/konami-tmnt2/tools/kt2run.h y placas/comun/src/run.h).
 * `ssridersrun --ayuda` dice las opciones.
 *
 * Las entradas dependen solo del cuadro y de la semilla, no del azar de la corrida: así, una traza y una corrida de prueba con
 * otra semilla recorren código distinto, que es lo que mide el criterio de G3. Las repite mame/entrada.lua, que usan
 * todos los guiones de MAME (MAME_ENTRADA=ficha, juego, juego2 o pasar).
 */
#include <stdio.h>
#include <string.h>

#include "kt2run.h"

/* --- Las entradas de prueba --- */

/* Una moneda por jugador (monedas 1-4: bits 0-3); en un set de 2 jugadores las monedas 3 y 4 no hacen nada */
static void monedas(Kt2 *g, long k, const RunOpciones *o)
{
    kt2_pulsar_monedas(g, (u8)((1u << o->jugadores) - 1u), k % 500 >= 100 && k % 500 < 103);
}

/* La de la ficha: un botón o una dirección de P1 cada 40 cuadros. Solo los seis bits que tiene el puerto P1 de MAME (cuatro
 * direcciones y dos botones; sin los bits 6 y 7) y todo suelto al empezar cada cuadro. Si no, la RAM de entradas del juego se
 * separa de la de MAME: el bit 6 u 7 llena un historial que MAME nunca ve, y un botón que cambia de máscara (el Start del cuadro
 * 800) se queda pulsado hasta que la máscara vuelve a ser la suya. Los bits 4 y 5 de P1 gastan el crédito y arrancan la partida;
 * los demás jugadores, con su Start si el set lo trae */
static void ficha(Kt2 *g, long k, const RunOpciones *o)
{
    const int empieza = k >= 800 && k < 810;
    const u8 mascara = empieza ? 0x10 : (u8)((1u << (((unsigned)(k / 40) * 7u + o->seed) % 8u)) & 0x3Fu);
    monedas(g, k, o);
    kt2_pulsar(g, 0, 0xFF, 0);
    kt2_pulsar(g, 0, mascara, k % 40 < 8 || empieza);
    for (int j = 1; j < o->jugadores; j++) kt2_pulsar(g, j, 0x80, empieza && kt2_run_start);
}

/* Las que juegan: la de la ficha hasta que arranca la partida (cuadro 810) y después `p1`; los demás suben, disparan y saltan */
static void jugar(Kt2 *g, long k, const RunOpciones *o, u8 p1)
{
    if (k < 810) { ficha(g, k, o); return; }
    monedas(g, k, o);
    for (int j = 1; j < o->jugadores; j++) {
        kt2_pulsar(g, j, 0xFF, 0);
        kt2_pulsar(g, j, (u8)(0x01 | (k % 6 < 3 ? 0x10 : 0) | (k % 50 < 5 ? 0x20 : 0)), 1);
    }
    kt2_pulsar(g, 0, 0x3F, 0);
    kt2_pulsar(g, 0, p1, 1);
}

/* Derecha fija, disparo 3 de cada 6, salto 5 de cada 50 y, cada 400 cuadros, arriba y abajo 20 cuadros */
static void avanzar(Kt2 *g, long k, const RunOpciones *o)
{
    int arriba = (k / 100) % 4 == 1 && k % 100 < 20, abajo = (k / 100) % 4 == 3 && k % 100 < 20;
    jugar(g, k, o, (u8)(0x02 | (k % 6 < 3 ? 0x10 : 0) | (k % 50 < 5 ? 0x20 : 0) | (arriba ? 0x04 : 0) | (abajo ? 0x08 : 0)));
}

/* Más hábil: avanza, dispara y salta con el salto sostenido; arriba y abajo en tandas más largas para rodear obstáculos */
static void rodear(Kt2 *g, long k, const RunOpciones *o)
{
    int fase = (int)(k / 60) % 8;
    u8 m = 0x02;
    if (k % 6 < 3) m |= 0x10;
    if (k % 60 < 25) m |= 0x20;
    if (fase == 2 || fase == 3) m |= 0x04;
    if (fase == 6) m |= 0x08;
    jugar(g, k, o, m);
}

/* Al azar (un generador fijo): cada 12 cuadros cambia la dirección; dispara mucho y salta a ratos */
static void al_azar(Kt2 *g, long k, const RunOpciones *o)
{
    u32 r = (u32)(k / 12) * 2654435761u + o->seed;
    r ^= r >> 15; r *= 2246822519u; r ^= r >> 13;
    u8 m = (u8)(1u << (r & 3));
    if (r & 0x100) m |= (u8)(1u << ((r >> 4) & 3));
    if (k % 6 < 3) m |= 0x10;
    if ((r >> 9) & 1 && k % 24 < 10) m |= 0x20;
    jugar(g, k, o, m);
}

/* La que pasa el primer nivel: cada 12 cuadros sortea hacia dónde va, casi siempre a la derecha o apuntando arriba, donde se pone el jefe.
 * Los sets con botón de Start no arrancan ni continúan con el botón 1: P1 pulsa también el suyo, una vez por segundo */
static void pasar(Kt2 *g, long k, const RunOpciones *o)
{
    static const u8 hacia[8] = { 0x02, 0x02, 0x02, 0x01, 0x04, 0x04, 0x06, 0x05 };
    u32 r = (u32)(k / 12) * 2654435761u + o->seed;
    r ^= r >> 15; r *= 2246822519u; r ^= r >> 13;
    u8 m = hacia[r & 7];
    if (k % 6 < 3) m |= 0x10;
    if ((r >> 9) & 1 && k % 24 < 10) m |= 0x20;
    jugar(g, k, o, m);
    kt2_pulsar(g, 0, 0x80, k >= 800 && k % 60 < 5 && kt2_run_start);
}

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda y un botón o una dirección cada 40 fotogramas)", 1, ficha },
    { "--juego", "avanza, dispara y salta", 1, avanzar },
    { "--juego2", "lo mismo, rodeando obstáculos", 1, rodear },
    { "--juego3", "direcciones y botones al azar", 1, al_azar },
    { "--pasar", "al azar, pero hacia la derecha y disparando arriba: pasa el primer nivel", 1, pasar },
};

/* --- Lo que solo tiene Sunset: los créditos, que vigila mientras corre, y la protección --- */

static unsigned cred_max, cred_min = 255;

static void antes(Kt2 *g, long k)
{
    kt2_run_antes(g, k);
    const u8 c = g->ram[0x104044u - KT2_RAM_BASE];
    if (c > cred_max) cred_max = c;
    if (k > 600 && c < cred_min) cred_min = c;
}

static void resumen(const Kt2 *g, const char *set)
{
    kt2_run_resumen(g, set);
    printf("%s: créditos: máximo %u, mínimo tras el fotograma 600 %u\n", set, cred_max, cred_min);
}

/* Lo que anota para sscheck, sin los PC, que el código recompilado no lleva instrucción a instrucción */
static const char *comparar(const Kt2 *a, const Kt2 *b)
{
    const char *d = kt2_run_comparar(a, b);
    if (d) return d;
    if (a->irq_reg_val != b->irq_reg_val || a->est_prot_lecturas != b->est_prot_lecturas ||
        a->est_prot_desconocida != b->est_prot_desconocida || a->prot_cmd != b->prot_cmd ||
        a->est_prot_prio != b->est_prot_prio) return "estadística de la placa o de la protección";
    return NULL;
}

static const RunOpcion OPCIONES[] = { KT2_RUN_OPCIONES };

const RunPlaca run_placa = {
    KT2_RUN, .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS), .comparar = comparar,
    .resumen = resumen, .revisar = kt2_run_revisar, .antes = antes, .opciones = OPCIONES, .n_opciones = ROM_N(OPCIONES),
};
