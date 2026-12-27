/*
 * El driver para la ventana común (frontal/arcade_juego.h). Aquí no hay ventana, teclas ni archivos de datos: solo la traducción
 * entre el contrato y la placa.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"
#include "pengo_estado.h"
#include "pengo_load.h"
#include "pengo_placa.h"
#include "pengo_video.h"
#ifdef PENGO_CON_RECOMP
#include "pengo_recomp.h"
#endif
#ifndef PENGO_SET_RECOMP
#define PENGO_SET_RECOMP "pengo"
#endif

typedef struct {
    Pengo g;
    int usar_recomp;
    u8 rgb[PENGO_ANCHO * PENGO_ALTO * 3];
    uint32_t pixeles[PENGO_ANCHO * PENGO_ALTO];
} Maquina;

static void cerrar(void *p) { free(p); }

static void *abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    Maquina *m = calloc(1, sizeof *m);
    if (!m) { snprintf(err, errn, "sin memoria"); return NULL; }
    if (pengo_cargar_set(&m->g, roms, set, err, errn)) { free(m); return NULL; }
#ifdef PENGO_CON_RECOMP
    m->usar_recomp = !interprete && !strcmp(set, PENGO_SET_RECOMP);
#else
    (void)interprete;
#endif
    return m;
}

static int recompilado(const void *p) { return ((const Maquina *)p)->usar_recomp; }

/* La placa no conserva nada al apagarse: el récord se pierde, como en la máquina */
static void encender(void *p, const uint8_t *nv, size_t n)
{
    (void)nv; (void)n;
    pengo_encender(&((Maquina *)p)->g);
}

static size_t nv(const void *p, uint8_t *dst, size_t max)
{
    (void)p; (void)dst; (void)max;
    return 0;
}

static void reiniciar(void *p) { pengo_reiniciar(&((Maquina *)p)->g); }

/* En el mueble vertical los dos jugadores se turnan con el mismo mando, y aquí lo mueve cualquiera de los dos; en la mesa cada uno tiene el
 * suyo */
static void controles(Maquina *m, const ArcadeEntradas *e)
{
    static const unsigned BITS[] = { ARCADE_ARR, ARCADE_ABA, ARCADE_IZQ, ARCADE_DER, ARCADE_B1 };
    const int mesa = (m->g.dsw1 & PENGO_DSW1_MESA) != 0;
    u8 mando[2] = { 0, 0 }, start = 0;
    for (int j = 0; j < 2; j++) {
        for (size_t b = 0; b < sizeof BITS / sizeof BITS[0]; b++)
            if (e->jugador[j] & BITS[b]) mando[mesa ? j : 0] |= (u8)(1u << b);
        if (e->jugador[j] & ARCADE_START) start |= (u8)(1u << j);
    }
    pengo_entradas(&m->g, mando[0], mando[1], e->monedas & 3, start);
}

static void cuadro(void *p, const ArcadeEntradas *e)
{
    Maquina *m = p;
    controles(m, e);
#ifdef PENGO_CON_RECOMP
    if (m->usar_recomp) { plan_cuadro_nativo(&m->g); return; }
#endif
    plan_cuadro(&m->g);
}

static const uint32_t *imagen(void *p)
{
    Maquina *m = p;
    pengo_video_dibujar(&m->g, m->rgb);
    for (int i = 0; i < PENGO_ANCHO * PENGO_ALTO; i++)
        m->pixeles[i] = (uint32_t)m->rgb[3 * i] << 16 | (uint32_t)m->rgb[3 * i + 1] << 8 | m->rgb[3 * i + 2];
    return m->pixeles;
}

static size_t audio(void *p, int16_t *dst, size_t max) { return pengo_audio(&((Maquina *)p)->g, dst, max); }

static size_t estado_tam(const void *p)
{
    EstadoPlaca e;
    pengo_estado(&((Maquina *)p)->g, &e);
    return estado_placa_tam(&e);
}

static size_t estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    EstadoPlaca e;
    pengo_estado(&((Maquina *)p)->g, &e);
    return estado_placa_escribir(&e, dst, n);
}

static int estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    EstadoPlaca e;
    pengo_estado(&((Maquina *)p)->g, &e);
    return estado_placa_leer(&e, src, n, err, errn);
}

/* F2: el interruptor de prueba */
static int servicio(void *p)
{
    Pengo *g = &((Maquina *)p)->g;
    g->servicio = !g->servicio;
    return g->servicio;
}

static void resumen(const void *p, char *dst, size_t n)
{
    snprintf(dst, n, "reinicios por watchdog: %lu", (unsigned long)((const Maquina *)p)->g.plan.reinicios);
}

static uint8_t *interruptor(void *p, int banco) { return pengo_interruptor(&((Maquina *)p)->g, banco); }

const ArcadeJuego arcade_juego = {
    &pengo_roms, PENGO_SET_RECOMP, abrir, cerrar, recompilado, encender, reiniciar, cuadro, imagen, audio,
    estado_tam, estado_guardar, estado_cargar, nv, resumen,
    .servicio = servicio, .interruptor = interruptor        /* de lo demás opcional no usa nada: queda en NULL */
};
