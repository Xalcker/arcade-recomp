/*
 * El driver para la ventana común (frontal/arcade_juego.h). Aquí no hay ventana, teclas ni archivos de datos: solo la traducción
 * entre el contrato y la placa.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"
#include "puckman_estado.h"
#include "puckman_load.h"
#include "puckman_placa.h"
#include "puckman_video.h"
#ifdef PUCKMAN_CON_RECOMP
#include "puckman_recomp.h"
#endif
#ifndef PUCKMAN_SET_RECOMP
#define PUCKMAN_SET_RECOMP "puckman"
#endif

typedef struct {
    Puckman g;
    int usar_recomp;
    u8 rgb[PM_ANCHO * PM_ALTO * 3];
    uint32_t pixeles[PM_ANCHO * PM_ALTO];
} Maquina;

static void cerrar(void *p) { free(p); }

static void *abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    Maquina *m = calloc(1, sizeof *m);
    if (!m) { snprintf(err, errn, "sin memoria"); return NULL; }
    if (puckman_cargar_set(&m->g, roms, set, err, errn)) { free(m); return NULL; }
#ifdef PUCKMAN_CON_RECOMP
    m->usar_recomp = !interprete && !strcmp(set, PUCKMAN_SET_RECOMP);
#else
    (void)interprete;
#endif
    return m;
}

static int recompilado(const void *p) { return ((const Maquina *)p)->usar_recomp; }

/* La placa no conserva nada al apagarse: el récord se pierde, como en la máquina */
static void encender(void *p, const uint8_t *nv, size_t n)
{
    (void)nv;
    (void)n;
    puckman_encender(&((Maquina *)p)->g);
}

static size_t nv(const void *p, uint8_t *dst, size_t max)
{
    (void)p;
    (void)dst;
    (void)max;
    return 0;
}

static void reiniciar(void *p) { puckman_reiniciar(&((Maquina *)p)->g); }

/* La ventana hace de mueble vertical: los dos jugadores se turnan con la misma palanca, y aquí la mueve cualquiera de los dos */
static void controles(Maquina *m, const ArcadeEntradas *e)
{
    u8 p[2], start = 0;
    for (int j = 0; j < 2; j++) {
        const unsigned c = e->jugador[j];
        p[j] = (u8)(!!(c & ARCADE_ARR) | !!(c & ARCADE_ABA) << 1 | !!(c & ARCADE_IZQ) << 2 | !!(c & ARCADE_DER) << 3);
        if (c & ARCADE_START) start |= (u8)(1u << j);
    }
    puckman_entradas(&m->g, p[0] | p[1], 0, e->monedas & 3, start);
}

static void cuadro(void *p, const ArcadeEntradas *e)
{
    Maquina *m = p;
    controles(m, e);
#ifdef PUCKMAN_CON_RECOMP
    if (m->usar_recomp) { plan_cuadro_nativo(&m->g); return; }
#endif
    plan_cuadro(&m->g);
}

static const uint32_t *imagen(void *p)
{
    Maquina *m = p;
    puckman_video_dibujar(&m->g, m->rgb);
    for (int i = 0; i < PM_ANCHO * PM_ALTO; i++)
        m->pixeles[i] = (uint32_t)m->rgb[3 * i] << 16 | (uint32_t)m->rgb[3 * i + 1] << 8 | m->rgb[3 * i + 2];
    return m->pixeles;
}

static size_t audio(void *p, int16_t *dst, size_t max) { return puckman_audio(&((Maquina *)p)->g, dst, max); }

static size_t estado_tam(const void *p)
{
    EstadoPlaca e;
    puckman_estado(&((Maquina *)p)->g, &e);
    return estado_placa_tam(&e);
}

static size_t estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    EstadoPlaca e;
    puckman_estado(&((Maquina *)p)->g, &e);
    return estado_placa_escribir(&e, dst, n);
}

static int estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    EstadoPlaca e;
    puckman_estado(&((Maquina *)p)->g, &e);
    return estado_placa_leer(&e, src, n, err, errn);
}

/* F2: el interruptor de prueba, que muestra la carta de ajuste y los interruptores */
static int servicio(void *p)
{
    Puckman *g = &((Maquina *)p)->g;
    g->servicio = !g->servicio;
    return g->servicio;
}

static void resumen(const void *p, char *dst, size_t n)
{
    snprintf(dst, n, "reinicios por watchdog: %lu", (unsigned long)((const Maquina *)p)->g.plan.reinicios);
}

static uint8_t *interruptor(void *p, int banco) { return puckman_interruptor(&((Maquina *)p)->g, banco); }

const ArcadeJuego arcade_juego = {
    &puckman_roms, PUCKMAN_SET_RECOMP, abrir, cerrar, recompilado, encender, reiniciar, cuadro, imagen, audio,
    estado_tam, estado_guardar, estado_cargar, nv, resumen,
    .servicio = servicio, .interruptor = interruptor        /* de lo demás opcional no usa nada: queda en NULL */
};
