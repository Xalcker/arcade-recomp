/*
 * Lo que ponen los juegos de la placa de Pac-Man en su programa sin ventana (pacrun.h).
 *
 * La entrada de prueba es la misma que repite mame/entrada.lua.
 */
#include <stdio.h>
#include <string.h>

#include "pac_video.h"
#include "pacrun.h"

/* La de la ficha: moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332 y, del jugador 1, un control distinto cada 40
 * fotogramas, los 8 primeros: arriba, abajo, izquierda, derecha y, si el juego lo tiene, el botón son los valores 0 a 4. En el fotograma 0
 * no se toca nada: un guion de MAME no puede hacerlo antes de que corra, y hay juegos que ya miran los mandos en él */
static u8 palanca_de_la_ficha(long k, const RunOpciones *o)
{
    return (u8)(k && k % 40 < 8 ? 1u << ((unsigned)((k / 40) * 7 + o->seed) % (pac_roms.sets[0].botones ? 5u : 4u)) : 0);
}

static void ficha(Pac *g, long k, const RunOpciones *o)
{
    pac_entradas(g, palanca_de_la_ficha(k, o), 0, k % 500 >= 300 && k % 500 < 303, k % 500 >= 330 && k % 500 < 333);
}

/* Con la que se juega de verdad (G6): cada 500 fotogramas, la moneda de cada jugador y el Start de una partida de tantos como sean. Las
 * mandos van los dos igual: como dice --partida y, al acabarse, o si no hay, como en la ficha. En una partida grabada, a, b, i y d son
 * arriba, abajo, izquierda y derecha; en mayúscula, con el botón, y x es solo el botón y el punto, nada */
static const u8 LETRAS[] = { 1, 2, 4, 8, 1 | PAC_BOTON, 2 | PAC_BOTON, 4 | PAC_BOTON, 8 | PAC_BOTON, PAC_BOTON, 0 };
static void jugar(Pac *g, long k, const RunOpciones *o)
{
    const long f = k % 500;
    const int letra = k ? run_letra(k) : -1;
    const u8 p = letra < 0 ? palanca_de_la_ficha(k, o) : LETRAS[letra];
    u8 monedas = 0;
    for (int j = 0; j < o->jugadores; j++) if (f >= 300 + 12 * j && f < 303 + 12 * j) monedas |= (u8)(1u << j);
    pac_entradas(g, p, o->jugadores > 1 ? p : 0, monedas, f >= 330 && f < 333 ? (u8)(1u << (o->jugadores - 1)) : 0);
}

const RunEntrada pac_run_entradas[] = {
    { NULL, "la de la ficha (moneda, Start y un control distinto cada 40 fotogramas)", 0, ficha },
    { "--jugar", "la partida de --partida, y al acabarse, o sin ella, los controles de la ficha", 1, jugar },
};

static int mesa, tableros;
const RunOpcion pac_run_opciones[] = {
    { "--mesa", RUN_SI, &mesa, 1, NULL, "el mueble de mesa, si no va en los interruptores: la pantalla se voltea para el jugador 2" },
    { "--tableros", RUN_SI, &tableros, 1, NULL, "la prueba de tableros, si el set la tiene: pasa cada nivel al empezarlo" },
};

int pac_run_cargar(Pac *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn)
{
    (void)nvram;
    if (o->imagen ? pac_cargar_imagen(g, o->imagen, err, errn) : pac_cargar_set(g, o->carpeta, o->set, err, errn)) return 1;
    g->mesa = (u8)mesa;
    g->tableros = (u8)tableros;
    pac_encender(g);
    return 0;
}

const char *pac_run_comparar(const Pac *a, const Pac *b)
{
    if (memcmp(a->sprites_xy, b->sprites_xy, sizeof a->sprites_xy)) return "posición de los sprites";
    if (memcmp(&a->sonido.wsg, &b->sonido.wsg, sizeof a->sonido.wsg) || a->sonido.n != b->sonido.n) return "el chip de sonido";
    if (a->sonido.hechas != b->sonido.hechas || memcmp(a->sonido.salida, b->sonido.salida, sizeof a->sonido.salida)) return "audio";
    if (memcmp(&a->corte, &b->corte, sizeof a->corte)) return "lo que no llegó a la imagen";
    if (a->latch != b->latch || a->vector != b->vector) return "latch o vector";
    if (a->p1 != b->p1 || a->p2 != b->p2 || a->monedas != b->monedas || a->start != b->start) return "entradas";
    return NULL;
}

const uint8_t *pac_run_dibujar(Pac *g, long k)
{
    static u8 rgb[PAC_ANCHO * PAC_ALTO * 3];
    (void)k;
    pac_video_dibujar(g, rgb);
    return rgb;
}

/* En los sets con IM 2, la primera IRQ que se atiende no es la del cuadro */
static void al_atender(Pac *g, int nivel) { if (pac_irq_del_cuadro(g)) run_vector(g, nivel); }
void pac_run_medir_irq(Pac *g) { g->plan.fijo.al_atender = al_atender; }

void pac_run_resumen(const Pac *g, const char *set)
{
    printf("%s: IRQ atendidas: %lu; reinicios del perro guardián: %lu\n", set, (unsigned long)g->plan.atendidas[1],
           (unsigned long)g->plan.reinicios);
}

const RunRegion pac_run_regiones[] = { RUN_REGION("gfx1", gfx), RUN_REGION("proms", proms), RUN_REGION("namco", ondas) };
