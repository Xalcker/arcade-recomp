/*
 * Lo que pone Pac-Man en su programa sin ventana (placas/comun/src/run.h). `puckmanrun --ayuda` dice las opciones.
 *
 * La entrada de prueba es la misma que repite mame/entrada.lua.
 */
#include <stdio.h>
#include <string.h>

#include "puckman_estado.h"
#include "puckman_load.h"
#include "puckman_oraculo.h"
#include "puckman_placa.h"
#include "puckman_video.h"
#include "run.h"
#ifdef PUCKMAN_CON_RECOMP
#include "puckman_recomp.h"
#endif

/* La de la ficha: moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332 y la palanca 1 en una dirección distinta
 * cada 40 fotogramas, los 8 primeros (arriba, abajo, izquierda y derecha son los valores 0 a 3) */
static void ficha(Puckman *g, long k, const RunOpciones *o)
{
    const unsigned b = (unsigned)((k / 40) * 7 + o->seed) % 4u;
    puckman_entradas(g, (u8)(k % 40 < 8 ? 1u << b : 0), 0, k % 500 >= 300 && k % 500 < 303, k % 500 >= 330 && k % 500 < 333);
}

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda, Start y una dirección distinta cada 40 fotogramas)", 0, ficha },
};

static long dsw1 = -1;
static const RunOpcion OPCIONES[] = {
    { "--dsw1", RUN_HEX, &dsw1, 0, "HEX", "los interruptores DSW1, en vez de los de fábrica" },
};

static int cargar(Puckman *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn)
{
    (void)nvram;
    if (o->imagen ? puckman_cargar_imagen(g, o->imagen, err, errn) : puckman_cargar_set(g, o->carpeta, o->set, err, errn)) return 1;
    if (dsw1 >= 0) g->dsw1 = (u8)dsw1;
    puckman_encender(g);
    return 0;
}

static const char *comparar(const Puckman *a, const Puckman *b)
{
    if (memcmp(a->sprites_xy, b->sprites_xy, sizeof a->sprites_xy)) return "posición de los sprites";
    if (memcmp(&a->wsg, &b->wsg, sizeof a->wsg) || a->wsg_n != b->wsg_n) return "el chip de sonido";
    if (a->aud_n != b->aud_n || memcmp(a->salida, b->salida, sizeof a->salida)) return "audio";
    if (a->tardes != b->tardes || memcmp(a->tarde, b->tarde, sizeof a->tarde)) return "lo que no llegó a la imagen";
    if (a->latch != b->latch || a->vector != b->vector) return "latch o vector";
    if (a->p1 != b->p1 || a->p2 != b->p2 || a->monedas != b->monedas || a->start != b->start) return "entradas";
    return NULL;
}

static const uint8_t *dibujar(Puckman *g, long k)
{
    static u8 rgb[PM_ANCHO * PM_ALTO * 3];
    (void)k;
    puckman_video_dibujar(g, rgb);
    return rgb;
}

/* En los sets con IM 2, la primera IRQ que se atiende no es la del cuadro */
static void al_atender(Puckman *g, int nivel) { if (puckman_irq_del_cuadro(g)) run_vector(g, nivel); }
static void medir_irq(Puckman *g) { g->plan.fijo.al_atender = al_atender; }

static void resumen(const Puckman *g, const char *set)
{
    printf("%s: IRQ atendidas: %lu; reinicios del perro guardián: %lu\n", set, (unsigned long)g->plan.atendidas[1],
           (unsigned long)g->plan.reinicios);
}

static const RunRegion REGIONES[] = { RUN_REGION("gfx1", gfx), RUN_REGION("proms", proms), RUN_REGION("namco", ondas) };

const RunPlaca run_placa = {
    .sets = &puckman_roms,
#ifdef PUCKMAN_CON_RECOMP
    .set_recomp = PUCKMAN_SET_RECOMP, .cuadro_nativo = plan_cuadro_nativo,
#endif
    .frames = 600, .ram_base = PM_RAM_BASE,
    .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS),
    .cargar = cargar, .comparar = comparar, .oraculo = puckman_oraculo_abrir,
    .estado = puckman_estado, .audio = puckman_audio, .dibujar = dibujar, .medir_irq = medir_irq, .resumen = resumen,
    .opciones = OPCIONES, .n_opciones = ROM_N(OPCIONES), .regiones = REGIONES, .n_regiones = ROM_N(REGIONES),
};
