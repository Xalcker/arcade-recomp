/*
 * El driver de Sunset Riders para la ventana común (frontal/arcade_juego.h). Aquí no hay ventana, teclas ni archivos de datos:
 * solo la traducción entre el contrato y la placa.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"
#include "ss_estado.h"
#include "ss_io.h"
#include "ss_load.h"
#include "ss_placa.h"
#include "ss_sonido.h"
#include "ss_video.h"
#ifdef SS_CON_RECOMP
#include "ss_recomp.h"
#endif
#ifndef SS_SET_RECOMP
#define SS_SET_RECOMP "ssriders"
#endif

#define EEPROM_TAM 128u

typedef struct {
    Ss g;                        /* varios MB: va en el montón */
    SsVideo *vid;
    u8 fabrica[EEPROM_TAM];      /* la EEPROM que trae el set */
    int jugadores, start;        /* lo que el set tiene cableado */
    int usar_recomp;
    u8 rgb[SS_ANCHO * SS_ALTO * 3];
    uint32_t pixeles[SS_ANCHO * SS_ALTO];
} Maquina;

static void cerrar(void *p)
{
    Maquina *m = p;
    if (!m) return;
    if (m->vid) ss_video_libre(m->vid);
    free(m);
}

static void *abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    Maquina *m = calloc(1, sizeof *m);
    if (!m) { snprintf(err, errn, "sin memoria"); return NULL; }
    if (ss_controles_de_set(set, &m->jugadores, &m->start)) { snprintf(err, errn, "set desconocido: %s", set); goto mal; }
    if (ss_cargar_set(&m->g, roms, set, m->fabrica, err, errn)) goto mal;
    m->vid = ss_video_nuevo();
    if (!m->vid) { snprintf(err, errn, "sin memoria"); goto mal; }
    if (ss_video_cargar(m->vid, roms, err, errn)) goto mal;     /* los gráficos son los mismos en todos los sets */
    m->g.video = m->vid;
#ifdef SS_CON_RECOMP
    m->usar_recomp = !interprete && !strcmp(set, SS_SET_RECOMP);
#else
    (void)interprete;
#endif
    return m;
mal:
    cerrar(m);
    return NULL;
}

static int recompilado(const void *p) { return ((const Maquina *)p)->usar_recomp; }

static void encender(void *p, const uint8_t *nv, size_t n)
{
    Maquina *m = p;
    ss_encender(&m->g, nv && n == EEPROM_TAM ? nv : m->fabrica);
}

static void reiniciar(void *p) { ss_reset(&((Maquina *)p)->g); }

/* Los puertos P1-P4 y el de monedas: solo los jugadores que tiene el set, y Start solo si lo tiene */
static void controles(Maquina *m, const ArcadeEntradas *e)
{
    static const struct { unsigned control; u8 puerto; } bits[] = {
        { ARCADE_IZQ, 0x01 }, { ARCADE_DER, 0x02 }, { ARCADE_ARR, 0x04 }, { ARCADE_ABA, 0x08 },
        { ARCADE_B1, 0x10 }, { ARCADE_B2, 0x20 }, { ARCADE_START, 0x80 },
    };
    for (int j = 0; j < 4; j++) {
        u8 puerto = 0;
        for (size_t b = 0; b < sizeof bits / sizeof bits[0]; b++)
            if (j < m->jugadores && (e->jugador[j] & bits[b].control) && (m->start || bits[b].control != ARCADE_START))
                puerto |= bits[b].puerto;
        ss_pulsar(&m->g, j, 0xFF, 0);
        ss_pulsar(&m->g, j, puerto, 1);
    }
    ss_pulsar_monedas(&m->g, 0x0F, 0);
    ss_pulsar_monedas(&m->g, (u8)(e->monedas & ((1u << m->jugadores) - 1u)), 1);
}

static void cuadro(void *p, const ArcadeEntradas *e)
{
    Maquina *m = p;
    controles(m, e);
#ifdef SS_CON_RECOMP
    if (m->usar_recomp) { ss_cuadro_nativo(&m->g); return; }
#endif
    ss_cuadro(&m->g);
}

static const uint32_t *imagen(void *p)
{
    Maquina *m = p;
    if (ss_video_dibujar(m->vid, m->rgb, NULL))
        for (int i = 0; i < SS_ANCHO * SS_ALTO; i++)
            m->pixeles[i] = (uint32_t)m->rgb[3 * i] << 16 | (uint32_t)m->rgb[3 * i + 1] << 8 | m->rgb[3 * i + 2];
    return m->pixeles;           /* sin foto todavía, la anterior (negro al empezar) */
}

static size_t audio(void *p, int16_t *dst, size_t max) { return ss_audio_leer(&((Maquina *)p)->g, dst, max); }

static size_t estado_tam(const void *p) { (void)p; return ss_estado_tam(); }

static size_t estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    return ss_estado_escribir(&((const Maquina *)p)->g, dst, n);
}

static int estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    Maquina *m = p;
    if (ss_estado_leer(&m->g, src, n, err, errn)) return 1;
    m->g.aud_leidas = m->g.aud_n;           /* sin el sonido que quedaba por sacar */
    return 0;
}

static size_t nv(const void *p, uint8_t *dst, size_t max)
{
    if (max < EEPROM_TAM) return 0;
    memcpy(dst, ((const Maquina *)p)->g.eeprom.datos, EEPROM_TAM);
    return EEPROM_TAM;
}

static void resumen(const void *p, char *dst, size_t n)
{
    snprintf(dst, n, "reinicios por watchdog: %lu", (unsigned long)((const Maquina *)p)->g.est_wd_reset);
}

const ArcadeJuego arcade_juego = {
    "ssriders", SS_SET_RECOMP, SS_ANCHO, SS_ALTO, 16000000.0 / SS_CICLOS_CUADRO, SS_AUD_FRECUENCIA,
    abrir, cerrar, recompilado, encender, reiniciar, cuadro, imagen, audio,
    estado_tam, estado_guardar, estado_cargar, nv, resumen,
    .botones = 2                    /* de lo demás opcional no usa nada: queda en NULL */
};
