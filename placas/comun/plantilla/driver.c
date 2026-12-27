/*
 * El driver para la ventana común (frontal/arcade_juego.h). Aquí no hay ventana, teclas ni archivos de datos: solo la traducción
 * entre el contrato y la placa.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"
#include "mijuego_estado.h"
#include "mijuego_load.h"
#include "mijuego_placa.h"
#include "mijuego_video.h"
#ifdef MIJUEGO_CON_RECOMP
#include "mijuego_recomp.h"
#endif
#ifndef MIJUEGO_SET_RECOMP
#define MIJUEGO_SET_RECOMP "mijuego"
#endif

typedef struct {
    Mijuego g;
    int usar_recomp;
    u8 rgb[MIJUEGO_ANCHO * MIJUEGO_ALTO * 3];
    uint32_t pixeles[MIJUEGO_ANCHO * MIJUEGO_ALTO];
} Maquina;

static void cerrar(void *p) { free(p); }

static void *abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    Maquina *m = calloc(1, sizeof *m);
    if (!m) { snprintf(err, errn, "sin memoria"); return NULL; }
    if (mijuego_cargar_set(&m->g, roms, set, err, errn)) { free(m); return NULL; }
#ifdef MIJUEGO_CON_RECOMP
    m->usar_recomp = !interprete && !strcmp(set, MIJUEGO_SET_RECOMP);
#else
    (void)interprete;
#endif
    return m;
}

static int recompilado(const void *p) { return ((const Maquina *)p)->usar_recomp; }

/* POR COMPLETAR (G7): `nv` es lo que se guardó al apagar, si la placa conserva algo (EEPROM o NVRAM); el interruptor de prueba, si lo
 * tiene, en .servicio; y si hay más interruptores DIP, dónde está el byte de cada banco, en .interruptor. juegos/xmen/driver.c es el
 * ejemplo de lo primero y juegos/snowbros/driver.c, de los otros dos */
static void encender(void *p, const uint8_t *nv, size_t n)
{
    (void)nv; (void)n;
    mijuego_encender(&((Maquina *)p)->g);
}

static size_t nv(const void *p, uint8_t *dst, size_t max)
{
    (void)p; (void)dst; (void)max;
    return 0;
}

static void reiniciar(void *p) { mijuego_reiniciar(&((Maquina *)p)->g); }

static void controles(Maquina *m, const ArcadeEntradas *e)
{
    static const unsigned BITS[] = {
        ARCADE_ARR, ARCADE_ABA, ARCADE_IZQ, ARCADE_DER, ARCADE_B1, ARCADE_B2, ARCADE_B3, ARCADE_B4,
    };
    u8 mando[4] = {0}, start = 0;
    for (int j = 0; j < 4; j++) {
        for (size_t b = 0; b < sizeof BITS / sizeof BITS[0]; b++)
            if (e->jugador[j] & BITS[b]) mando[j] |= (u8)(1u << b);
        if (e->jugador[j] & ARCADE_START) start |= (u8)(1u << j);
    }
    mijuego_entradas(&m->g, mando, e->monedas, start);
}

static void cuadro(void *p, const ArcadeEntradas *e)
{
    Maquina *m = p;
    controles(m, e);
#ifdef MIJUEGO_CON_RECOMP
    if (m->usar_recomp) { plan_cuadro_nativo(&m->g); return; }
#endif
    plan_cuadro(&m->g);
}

static const uint32_t *imagen(void *p)
{
    Maquina *m = p;
    mijuego_video_dibujar(&m->g, m->rgb);
    for (int i = 0; i < MIJUEGO_ANCHO * MIJUEGO_ALTO; i++)
        m->pixeles[i] = (uint32_t)m->rgb[3 * i] << 16 | (uint32_t)m->rgb[3 * i + 1] << 8 | m->rgb[3 * i + 2];
    return m->pixeles;
}

static size_t audio(void *p, int16_t *dst, size_t max) { return mijuego_audio(&((Maquina *)p)->g, dst, max); }

static size_t estado_tam(const void *p)
{
    EstadoPlaca e;
    mijuego_estado(&((Maquina *)p)->g, &e);
    return estado_placa_tam(&e);
}

static size_t estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    EstadoPlaca e;
    mijuego_estado(&((Maquina *)p)->g, &e);
    return estado_placa_escribir(&e, dst, n);
}

static int estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    EstadoPlaca e;
    mijuego_estado(&((Maquina *)p)->g, &e);
    return estado_placa_leer(&e, src, n, err, errn);
}

static void resumen(const void *p, char *dst, size_t n)
{
    snprintf(dst, n, "reinicios por watchdog: %lu", (unsigned long)((const Maquina *)p)->g.plan.reinicios);
}

const ArcadeJuego arcade_juego = {
    &mijuego_roms, MIJUEGO_SET_RECOMP, abrir, cerrar, recompilado, encender, reiniciar, cuadro, imagen, audio,
    estado_tam, estado_guardar, estado_cargar, nv, resumen,
    .paginas = NULL                 /* lo que sigue en el contrato (ancho, opciones, servicio...) es opcional */
};
