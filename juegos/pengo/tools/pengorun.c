/*
 * Lo que pone Pengo en su programa sin ventana (placas/comun/src/run.h). `pengorun --ayuda` dice las opciones.
 *
 * La entrada de prueba es la misma que repite mame/entrada.lua.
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
 * fotogramas, los 8 primeros: arriba, abajo, izquierda, derecha y el botón son los valores 0 a 4 */
static u8 mando_de_la_ficha(long k, const RunOpciones *o)
{
    return (u8)(k % 40 < 8 ? 1u << ((unsigned)((k / 40) * 7 + o->seed) % 5u) : 0);
}

static void ficha(Pengo *g, long k, const RunOpciones *o)
{
    pengo_entradas(g, mando_de_la_ficha(k, o), 0, k % 500 >= 300 && k % 500 < 303, k % 500 >= 330 && k % 500 < 333);
}

/* Con la que se juega de verdad (G6): cada 500 fotogramas, la moneda de cada jugador y el Start de una partida de tantos como sean. Los
 * mandos van los dos igual: como dice --partida (a, b, i y d son arriba, abajo, izquierda y derecha; en mayúscula, con el botón, y el
 * punto, nada) y, al acabarse, o si no hay, como en la ficha */
static u8 mando_de_la_partida(int letra) { return (u8)(letra == 8 ? 0 : 1u << (letra & 3) | (letra & 4) << 2); }

static void jugar(Pengo *g, long k, const RunOpciones *o)
{
    const long f = k % 500;
    const int letra = run_letra(k);
    const u8 p = letra < 0 ? mando_de_la_ficha(k, o) : mando_de_la_partida(letra);
    u8 monedas = 0;
    for (int j = 0; j < o->jugadores; j++) if (f >= 300 + 12 * j && f < 303 + 12 * j) monedas |= (u8)(1u << j);
    pengo_entradas(g, p, o->jugadores > 1 ? p : 0, monedas, f >= 330 && f < 333 ? (u8)(1u << (o->jugadores - 1)) : 0);
}

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda, Start y un control distinto cada 40 fotogramas)", 0, ficha },
    { "--jugar", "la partida de --partida, y al acabarse, o sin ella, el mando de la ficha", 1, jugar },
};

static long dsw1 = -1, dsw2 = -1;
static int mesa, tableros;
static const RunOpcion OPCIONES[] = {
    { "--dsw1", RUN_HEX, &dsw1, 0, "HEX", "los interruptores DSW1, en vez de los de fábrica" },
    { "--dsw2", RUN_HEX, &dsw2, 0, "HEX", "y los DSW2: las monedas" },
    { "--mesa", RUN_SI, &mesa, 1, NULL, "el mueble de mesa: la pantalla se voltea para el jugador 2" },
    { "--tableros", RUN_SI, &tableros, 1, NULL, "la prueba de tableros: pasa cada nivel al empezarlo" },
};

static int cargar(Pengo *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn)
{
    (void)nvram;
    if (o->imagen ? pengo_cargar_imagen(g, o->imagen, err, errn) : pengo_cargar_set(g, o->carpeta, o->set, err, errn)) return 1;
    if (dsw1 >= 0) g->dsw1 = (u8)dsw1;
    if (dsw2 >= 0) g->dsw2 = (u8)dsw2;
    if (mesa) g->dsw1 |= PENGO_DSW1_MESA;
    if (tableros) g->dsw1 &= (u8)~PENGO_DSW1_TABLEROS;
    pengo_encender(g);
    return 0;
}

static const char *comparar(const Pengo *a, const Pengo *b)
{
    if (memcmp(a->sprites_xy, b->sprites_xy, sizeof a->sprites_xy)) return "posición de los sprites";
    if (memcmp(&a->sonido.wsg, &b->sonido.wsg, sizeof a->sonido.wsg) || a->sonido.n != b->sonido.n) return "el chip de sonido";
    if (a->sonido.hechas != b->sonido.hechas || memcmp(a->sonido.salida, b->sonido.salida, sizeof a->sonido.salida)) return "audio";
    if (memcmp(&a->corte, &b->corte, sizeof a->corte)) return "lo que no llegó a la imagen";
    if (a->latch != b->latch) return "latch";
    if (a->p1 != b->p1 || a->p2 != b->p2 || a->start != b->start) return "entradas";
    if (a->monedas != b->monedas || a->ranuras != b->ranuras || memcmp(a->pulso, b->pulso, sizeof a->pulso)) return "monedas";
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
    printf("%s: IRQ atendidas: %lu; reinicios del perro guardián: %lu\n", set, (unsigned long)g->plan.atendidas[1],
           (unsigned long)g->plan.reinicios);
}

static const RunRegion REGIONES[] = { RUN_REGION("gfx1", gfx), RUN_REGION("proms", proms), RUN_REGION("namco", ondas) };

const RunPlaca run_placa = {
    .sets = &pengo_roms,
#ifdef PENGO_CON_RECOMP
    .set_recomp = PENGO_SET_RECOMP, .cuadro_nativo = plan_cuadro_nativo,
#endif
    .frames = 600, .ram_base = PENGO_RAM_BASE,
    .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS),
    .cargar = cargar, .comparar = comparar, .oraculo = pengo_oraculo_abrir,
    .estado = pengo_estado, .audio = pengo_audio, .dibujar = dibujar, .medir_irq = medir_irq, .resumen = resumen,
    .interruptor = pengo_interruptor,
    .letras = "abidABID.", .opciones = OPCIONES, .n_opciones = ROM_N(OPCIONES), .regiones = REGIONES, .n_regiones = ROM_N(REGIONES),
};
