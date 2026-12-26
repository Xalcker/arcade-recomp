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
static u8 palanca_de_la_ficha(long k, const RunOpciones *o)
{
    return (u8)(k % 40 < 8 ? 1u << ((unsigned)((k / 40) * 7 + o->seed) % 4u) : 0);
}

static void ficha(Puckman *g, long k, const RunOpciones *o)
{
    puckman_entradas(g, palanca_de_la_ficha(k, o), 0, k % 500 >= 300 && k % 500 < 303, k % 500 >= 330 && k % 500 < 333);
}

/* Con la que se juega de verdad (G6): cada 500 fotogramas, la moneda de cada jugador y el Start de una partida de tantos como sean. Las
 * palancas van las dos igual: como dice --partida, una letra cada 8 fotogramas (a, b, i y d son arriba, abajo, izquierda y derecha), y
 * al acabarse, o si no hay, como en la ficha */
static const char *partida;
static char letras[8192];
static long n_letras;

static int leer_partida(char *err, size_t errn)
{
    FILE *f = fopen(partida, "rb");
    if (!f) { snprintf(err, errn, "no se pudo leer %s", partida); return 1; }
    n_letras = 0;
    for (int c; (c = fgetc(f)) != EOF && n_letras < (long)sizeof letras;) if (c && strchr("abid", c)) letras[n_letras++] = (char)c;
    fclose(f);
    return 0;
}

static void jugar(Puckman *g, long k, const RunOpciones *o)
{
    const long f = k % 500;
    const u8 p = k / 8 < n_letras ? (u8)(1u << (strchr("abid", letras[k / 8]) - "abid")) : palanca_de_la_ficha(k, o);
    u8 monedas = 0;
    for (int j = 0; j < o->jugadores; j++) if (f >= 300 + 12 * j && f < 303 + 12 * j) monedas |= (u8)(1u << j);
    puckman_entradas(g, p, o->jugadores > 1 ? p : 0, monedas, f >= 330 && f < 333 ? (u8)(1u << (o->jugadores - 1)) : 0);
}

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda, Start y una dirección distinta cada 40 fotogramas)", 0, ficha },
    { "--jugar", "la partida de --partida, y al acabarse, o sin ella, la palanca de la ficha", 1, jugar },
};

static long dsw1 = -1;
static int mesa, tableros;
static const RunOpcion OPCIONES[] = {
    { "--dsw1", RUN_HEX, &dsw1, 0, "HEX", "los interruptores DSW1, en vez de los de fábrica" },
    { "--partida", RUN_TEXTO, &partida, 0, "ARCHIVO", "lo que hace --jugar: una letra (a, b, i o d) cada 8 fotogramas (tests/partida.txt)" },
    { "--mesa", RUN_SI, &mesa, 1, NULL, "el mueble de mesa: la pantalla se voltea para el jugador 2" },
    { "--tableros", RUN_SI, &tableros, 1, NULL, "la prueba de tableros: pasa cada nivel al empezarlo" },
};

static int cargar(Puckman *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn)
{
    (void)nvram;
    if (o->imagen ? puckman_cargar_imagen(g, o->imagen, err, errn) : puckman_cargar_set(g, o->carpeta, o->set, err, errn)) return 1;
    if (partida && leer_partida(err, errn)) return 1;
    if (dsw1 >= 0) g->dsw1 = (u8)dsw1;
    g->mesa = (u8)mesa;
    g->tableros = (u8)tableros;
    puckman_encender(g);
    return 0;
}

static const char *comparar(const Puckman *a, const Puckman *b)
{
    if (memcmp(a->sprites_xy, b->sprites_xy, sizeof a->sprites_xy)) return "posición de los sprites";
    if (memcmp(&a->sonido.wsg, &b->sonido.wsg, sizeof a->sonido.wsg) || a->sonido.n != b->sonido.n) return "el chip de sonido";
    if (a->sonido.hechas != b->sonido.hechas || memcmp(a->sonido.salida, b->sonido.salida, sizeof a->sonido.salida)) return "audio";
    if (memcmp(&a->corte, &b->corte, sizeof a->corte)) return "lo que no llegó a la imagen";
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
