/*
 * El driver de la placa para la ventana común (kt2_driver.h): la traducción entre el contrato y la placa.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kt2_driver.h"
#include "kt2_estado.h"
#include "kt2_io.h"
#include "kt2_load.h"
#include "kt2_placa.h"
#include "kt2_sonido.h"
#ifdef KT2_CON_RECOMP
#include "kt2_recomp.h"
#endif

#define EEPROM_TAM 128u

typedef struct {
    Kt2 g;                       /* varios MB: va en el montón */
    Kt2Video *vid;
    u8 fabrica[EEPROM_TAM];      /* la EEPROM que trae el set */
    int jugadores, start;        /* lo que el set tiene cableado */
    int usar_recomp;
    u8 rgb[KT2_ANCHO * KT2_ALTO * 3];
    uint32_t pixeles[KT2_ANCHO * KT2_ALTO];
} Maquina;

void kt2_drv_cerrar(void *p)
{
    Maquina *m = p;
    if (!m) return;
    if (m->vid) kt2_video_libre(m->vid);
    free(m);
}

void *kt2_drv_abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    Maquina *m = calloc(1, sizeof *m);
    if (!m) { snprintf(err, errn, "sin memoria"); return NULL; }
    if (kt2_cargar_set(&m->g, roms, set, m->fabrica, err, errn)) goto mal;
    kt2_controles_de_set(set, &m->jugadores, &m->start);
    m->vid = kt2_video_nuevo();
    if (!m->vid) { snprintf(err, errn, "sin memoria"); goto mal; }
    if (kt2_video_cargar(m->vid, roms, set, err, errn)) goto mal;
    m->g.video = m->vid;
#ifdef KT2_CON_RECOMP
    m->usar_recomp = !interprete && !strcmp(set, KT2_SET_RECOMP);
#else
    (void)interprete;
#endif
    return m;
mal:
    kt2_drv_cerrar(m);
    return NULL;
}

int kt2_drv_recompilado(const void *p) { return ((const Maquina *)p)->usar_recomp; }

void kt2_drv_encender(void *p, const uint8_t *nv, size_t n)
{
    Maquina *m = p;
    kt2_encender(&m->g, nv && n == EEPROM_TAM ? nv : m->fabrica);
}

void kt2_drv_reiniciar(void *p) { kt2_reset(&((Maquina *)p)->g); }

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
        kt2_pulsar(&m->g, j, 0xFF, 0);
        kt2_pulsar(&m->g, j, puerto, 1);
    }
    kt2_pulsar_monedas(&m->g, 0x0F, 0);
    kt2_pulsar_monedas(&m->g, (u8)(e->monedas & ((1u << m->jugadores) - 1u)), 1);
}

void kt2_drv_cuadro(void *p, const ArcadeEntradas *e)
{
    Maquina *m = p;
    controles(m, e);
#ifdef KT2_CON_RECOMP
    if (m->usar_recomp) { plan_cuadro_nativo(&m->g); return; }
#endif
    plan_cuadro(&m->g);
}

const uint32_t *kt2_drv_imagen(void *p)
{
    Maquina *m = p;
    if (kt2_video_dibujar(m->vid, m->rgb, NULL))
        for (int i = 0; i < KT2_ANCHO * KT2_ALTO; i++)
            m->pixeles[i] = (uint32_t)m->rgb[3 * i] << 16 | (uint32_t)m->rgb[3 * i + 1] << 8 | m->rgb[3 * i + 2];
    return m->pixeles;           /* sin foto todavía, la anterior (negro al empezar) */
}

size_t kt2_drv_audio(void *p, int16_t *dst, size_t max) { return kt2_audio_leer(&((Maquina *)p)->g, dst, max); }

size_t kt2_drv_estado_tam(const void *p)
{
    EstadoPlaca e;
    kt2_estado(&((Maquina *)p)->g, &e);
    return estado_placa_tam(&e);
}

size_t kt2_drv_estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    EstadoPlaca e;
    kt2_estado(&((Maquina *)p)->g, &e);
    return estado_placa_escribir(&e, dst, n);
}

int kt2_drv_estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    Maquina *m = p;
    EstadoPlaca e;
    kt2_estado(&m->g, &e);
    if (estado_placa_leer(&e, src, n, err, errn)) return 1;
    m->g.aud_leidas = m->g.aud_n;           /* sin el sonido que quedaba por sacar */
    return 0;
}

size_t kt2_drv_nv(const void *p, uint8_t *dst, size_t max)
{
    if (max < EEPROM_TAM) return 0;
    memcpy(dst, ((const Maquina *)p)->g.eeprom.datos, EEPROM_TAM);
    return EEPROM_TAM;
}

void kt2_drv_resumen(const void *p, char *dst, size_t n)
{
    snprintf(dst, n, "reinicios por watchdog: %lu", (unsigned long)((const Maquina *)p)->g.plan.reinicios);
}
