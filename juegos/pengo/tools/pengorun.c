/*
 * Lo que pone este juego en su programa sin ventana (placas/comun/src/run.h). `pengorun --ayuda` dice las opciones.
 *
 * Las entradas de prueba son las mismas que repite mame/entrada.lua: la de la ficha y, con MAME_ENTRADA=avanzar, --avanzar.
 */
#include <stdio.h>
#include <string.h>

#include "pengo_estado.h"
#include "pengo_load.h"
#include "pengo_oraculo.h"
#include "pengo_placa.h"
#include "pengo_video.h"
#include "run.h"
#ifdef PENGO_CON_RECOMP
#include "pengo_recomp.h"
#endif

/* La de la ficha: moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332 y P1 con un control distinto cada 40
 * fotogramas, pulsado los 8 primeros (el valor 7 no pulsa nada) */
static void ficha(Pengo *g, long k, const RunOpciones *o)
{
    const unsigned b = (unsigned)((k / 40) * 7 + o->seed) % 8u;
    const u8 mando[4] = { (u8)(k % 40 < 8 && b < 7 ? 1u << b : 0) };
    pengo_entradas(g, mando, k % 500 >= 300 && k % 500 < 303, k % 500 >= 330 && k % 500 < 333);
}

/* POR COMPLETAR (G6): la que juega de verdad y pasa el primer nivel. Aquí, cada jugador mete su moneda y su Start, camina 90
 * fotogramas a cada lado y pulsa B1 y B2 */
static void avanzar(Pengo *g, long k, const RunOpciones *o)
{
    u8 mando[4] = {0}, monedas = 0, start = 0;
    for (int j = 0; j < o->jugadores; j++) {
        const long f = k % 500, h = k + (long)o->seed * 17 + j * 53;
        if (f >= 300 + 12 * j && f < 303 + 12 * j) monedas |= (u8)(1u << j);
        if (f >= 330 + 12 * j && f < 333 + 12 * j) start |= (u8)(1u << j);
        mando[j] = (u8)((h / 90) % 2 ? 0x04 : 0x08);
        if (h % 8 < 4) mando[j] |= 0x10;
        if (h % 48 < 6) mando[j] |= 0x20;
    }
    pengo_entradas(g, mando, monedas, start);
}

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda, Start y un control distinto cada 40 fotogramas)", 0, ficha },
    { "--avanzar", "camina de un lado al otro y pulsa B1 y B2", 1, avanzar },
};

static int cargar(Pengo *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn)
{
    (void)nvram;
    if (o->imagen ? pengo_cargar_imagen(g, o->imagen, err, errn) : pengo_cargar_set(g, o->carpeta, o->set, err, errn)) return 1;
    pengo_encender(g);
    return 0;
}

/* POR COMPLETAR (G3): además del Z80 y la RAM de trabajo, que ya se comparan, cada memoria y cada chip de la placa */
static const char *comparar(const Pengo *a, const Pengo *b)
{
    if (memcmp(a->mando, b->mando, sizeof a->mando) || a->monedas != b->monedas || a->start != b->start) return "entradas";
    return NULL;
}

static const uint8_t *dibujar(Pengo *g, long k)
{
    static u8 rgb[PENGO_ANCHO * PENGO_ALTO * 3];
    (void)k;
    pengo_video_dibujar(g, rgb);
    return rgb;
}

static void medir_irq(Pengo *g) { g->plan.fijo.al_atender = run_vector; }

static void resumen(const Pengo *g, const char *set)
{
    printf("%s: IRQ atendidas:", set);
    for (int n = 1; n < 8; n++) if (g->plan.atendidas[n]) printf(" nivel %d, %lu;", n, (unsigned long)g->plan.atendidas[n]);
    printf(" reinicios del perro guardián: %lu\n", (unsigned long)g->plan.reinicios);
}

static const RunRegion REGIONES[] = {
    RUN_REGION("gfx1", rom_gfx1),
    RUN_REGION("proms", rom_proms),
    RUN_REGION("namco", rom_namco),
};

const RunPlaca run_placa = {
    .sets = &pengo_roms,
#ifdef PENGO_CON_RECOMP
    .set_recomp = PENGO_SET_RECOMP, .cuadro_nativo = plan_cuadro_nativo,
#endif
    .frames = 600, .ram_base = PENGO_RAM_BASE,
    .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS),
    .cargar = cargar, .comparar = comparar, .oraculo = pengo_oraculo_abrir,
    .estado = pengo_estado, .audio = pengo_audio, .dibujar = dibujar, .medir_irq = medir_irq, .resumen = resumen,
    .regiones = REGIONES, .n_regiones = ROM_N(REGIONES),
};
