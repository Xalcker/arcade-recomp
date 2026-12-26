/*
 * Lo que pone Double Dragon en su programa sin ventana (placas/technos-ddragon/tools/ddrun.h y placas/comun/src/run.h). `ddragonrun --ayuda` dice
 * las opciones. Las entradas de prueba están repetidas en mame/entrada.lua.
 */
#include <stdio.h>
#include <string.h>

#include "ddrun.h"

/* La de la ficha: moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332 y P1 con un control distinto cada 40 fotogramas,
 * pulsado los 8 primeros */
static void ficha(Dd *g, long k, const RunOpciones *o)
{
    g->mando[0] = g->mando[1] = 0;
    if (k % 40 < 8) g->mando[0] = (u8)(1u << ((unsigned)((k / 40) * 7 + o->seed) % 7u));
    if (k % 500 >= 330 && k % 500 < 333) g->mando[0] |= DD_START;
    g->monedas = k % 500 >= 300 && k % 500 < 303;
}

/* Con la que se juega (G6): el jugador j va 12·j fotogramas después, mete su moneda y pulsa Start cada 600 (300 y 330), que también sirve para
 * continuar, y camina a la derecha, con ratos hacia arriba y hacia abajo. Ataca cada 10 fotogramas, y cada 120 cambia de golpe */
static void avanzar(Dd *g, long k, const RunOpciones *o)
{
    static const u8 golpes[] = { DD_B1, DD_B3, DD_B2 | DD_B3, DD_B1, DD_B2 | DD_B3 };
    g->mando[0] = g->mando[1] = g->monedas = 0;
    for (int j = 0; j < o->jugadores; j++) {
        const long t = k - 12 * j, f = (k + 40 * j) % 240;
        unsigned m = DD_DER | (f >= 150 && f < 180 ? DD_ARR : f >= 180 && f < 210 ? DD_ABA : 0);
        if (k % 10 < 4) m |= golpes[((k / 120) * 7 + o->seed + j) % 5];
        if (t >= 0 && t % 600 >= 330 && t % 600 < 333) m |= DD_START;
        if (t >= 0 && t % 600 >= 300 && t % 600 < 303) g->monedas |= (u8)(1u << j);
        g->mando[j] = (u8)m;
    }
}

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda, Start y un control distinto cada 40 fotogramas)", 0, ficha },
    { "--avanzar", "camina a la derecha y pega", 1, avanzar },
};

static const char *comparar(const Dd *a, const Dd *b)
{
    const char *que = dd_run_comparar(a, b);
    if (que) return que;
    return memcmp(&a->sub, &b->sub, sizeof a->sub) ? "segunda CPU" : memcmp(&a->son, &b->son, sizeof a->son) ? "sonido" : NULL;
}

static void resumen(const Dd *g, const char *set)
{
    dd_run_resumen(g, set);
    printf("%s: accesos sin dispositivo de la segunda CPU: %lu (el último, %04X); de la del sonido: %lu (el último, %04X)\n", set,
           (unsigned long)g->sub.ajenos, g->sub.ult_ajeno, (unsigned long)g->son.ajenos, g->son.ult_ajeno);
    if (g->son.cpu.ilegal) printf("%s: la CPU del sonido pasó por un código que no existe, en %04X\n", set, g->son.cpu.ilegal_pc);
}

static const RunOpcion OPCIONES[] = { DD_RUN_OPCIONES };

static const RunRegion REGIONES[] = {
    RUN_REGION("sub", segunda_rom), RUN_REGION("soundcpu", sonido_rom), RUN_REGION("chars", chars), RUN_REGION("sprites", sprites),
    RUN_REGION("tiles", tiles), RUN_REGION("adpcm1", adpcm1), RUN_REGION("adpcm2", adpcm2),
};

const RunPlaca run_placa = {
    DD_RUN, .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS), .comparar = comparar, .resumen = resumen,
    .opciones = OPCIONES, .n_opciones = ROM_N(OPCIONES), .regiones = REGIONES, .n_regiones = ROM_N(REGIONES),
};
