/*
 * El driver de Snow Bros para la ventana común (frontal/arcade_juego.h). Aquí no hay ventana, teclas ni archivos de datos: solo
 * la traducción entre el contrato y la placa.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"
#include "snowbros_estado.h"
#include "snowbros_load.h"
#include "snowbros_placa.h"
#include "snowbros_sonido.h"
#include "snowbros_video.h"
#ifdef SNOWBROS_CON_RECOMP
#include "snowbros_recomp.h"
#endif
#ifndef SNOWBROS_SET_RECOMP
#define SNOWBROS_SET_RECOMP "snowbros"
#endif

#define DIP_SERVICIO 0x04u          /* de DSW1; en 0 entra el menú de prueba */

typedef struct {
    Snowbros g;                     /* casi 1 MB: va en el montón */
    int usar_recomp;
    u8 rgb[SB_ANCHO * SB_ALTO * 3];
    uint32_t pixeles[SB_ANCHO * SB_ALTO];
} Maquina;

static void cerrar(void *p) { free(p); }

static void *abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    Maquina *m = calloc(1, sizeof *m);
    if (!m) { snprintf(err, errn, "sin memoria"); return NULL; }
    if (snowbros_cargar_set(&m->g, roms, set, err, errn)) { free(m); return NULL; }
#ifdef SNOWBROS_CON_RECOMP
    m->usar_recomp = !interprete && !strcmp(set, SNOWBROS_SET_RECOMP);
#else
    (void)interprete;
#endif
    return m;
}

static int recompilado(const void *p) { return ((const Maquina *)p)->usar_recomp; }

/* La placa no tiene memoria no volátil */
static void encender(void *p, const uint8_t *nv, size_t n)
{
    (void)nv;
    (void)n;
    snowbros_encender(&((Maquina *)p)->g);
}

static void reiniciar(void *p) { snowbros_reiniciar(&((Maquina *)p)->g); }

/* Dos jugadores: los mandos en el orden de los bits de DSW1 y DSW2, sus Start y sus monedas */
static void controles(Maquina *m, const ArcadeEntradas *e)
{
    static const struct { unsigned control; u8 bit; } bits[] = {
        { ARCADE_ARR, 0x01 }, { ARCADE_ABA, 0x02 }, { ARCADE_IZQ, 0x04 }, { ARCADE_DER, 0x08 },
        { ARCADE_B1, 0x10 }, { ARCADE_B2, 0x20 }, { ARCADE_B3, 0x40 },
    };
    u8 mando[2] = {0, 0}, start = 0;
    for (int j = 0; j < 2; j++) {
        for (size_t b = 0; b < sizeof bits / sizeof bits[0]; b++)
            if (e->jugador[j] & bits[b].control) mando[j] |= bits[b].bit;
        if (e->jugador[j] & ARCADE_START) start |= (u8)(1u << j);
    }
    snowbros_entradas(&m->g, mando[0], mando[1], (u8)(e->monedas & 3u), start);
}

static void cuadro(void *p, const ArcadeEntradas *e)
{
    Maquina *m = p;
    controles(m, e);
#ifdef SNOWBROS_CON_RECOMP
    if (m->usar_recomp) { plan_cuadro_nativo(&m->g); return; }
#endif
    plan_cuadro(&m->g);
}

static const uint32_t *imagen(void *p)
{
    Maquina *m = p;
    snowbros_video_dibujar(&m->g, m->rgb);
    for (int i = 0; i < SB_ANCHO * SB_ALTO; i++)
        m->pixeles[i] = (uint32_t)m->rgb[3 * i] << 16 | (uint32_t)m->rgb[3 * i + 1] << 8 | m->rgb[3 * i + 2];
    return m->pixeles;
}

static size_t audio(void *p, int16_t *dst, size_t max) { return snowbros_sonido_audio(&((Maquina *)p)->g, dst, max); }

static size_t estado_tam(const void *p)
{
    EstadoPlaca e;
    snowbros_estado(&((Maquina *)p)->g, &e);
    return estado_placa_tam(&e);
}

static size_t estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    EstadoPlaca e;
    snowbros_estado(&((Maquina *)p)->g, &e);
    return estado_placa_escribir(&e, dst, n);
}

static int estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    Maquina *m = p;
    EstadoPlaca e;
    snowbros_estado(&m->g, &e);
    if (estado_placa_leer(&e, src, n, err, errn)) return 1;
    m->g.aud_leidas = m->g.aud_n;           /* sin el sonido que quedaba por sacar */
    return 0;
}

static size_t nv(const void *p, uint8_t *dst, size_t max)
{
    (void)p;
    (void)dst;
    (void)max;
    return 0;
}

static void resumen(const void *p, char *dst, size_t n)
{
    snprintf(dst, n, "reinicios por watchdog: %lu", (unsigned long)((const Maquina *)p)->g.plan.reinicios);
}

static int servicio(void *p)
{
    Maquina *m = p;
    m->g.dip_a ^= DIP_SERVICIO;
    return !(m->g.dip_a & DIP_SERVICIO);
}

static uint8_t *interruptor(void *p, int banco) { return snowbros_interruptor(&((Maquina *)p)->g, banco); }

const ArcadeJuego arcade_juego = {
    &snowbros_roms, SNOWBROS_SET_RECOMP, abrir, cerrar, recompilado, encender, reiniciar, cuadro, imagen, audio,
    estado_tam, estado_guardar, estado_cargar, nv, resumen,
    .servicio = servicio, .interruptor = interruptor        /* de lo demás opcional no usa nada: queda en NULL */
};
