/*
 * El driver de X-Men para la ventana común (frontal/arcade_juego.h). Aquí no hay ventana, teclas ni archivos de datos: solo la
 * traducción entre el contrato y la placa.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"
#include "xmen_estado.h"
#include "xmen_load.h"
#include "xmen_placa.h"
#include "xmen_sonido.h"
#include "xmen_video.h"
#ifdef XMEN_CON_RECOMP
#include "xmen_recomp.h"
#endif
#ifndef XMEN_SET_RECOMP
#define XMEN_SET_RECOMP "xmen"
#endif

#define PUERTO_PRUEBA 0x4000u       /* del puerto 0x10A004; en 0 el juego entra al modo de prueba */

typedef struct {
    Xmen g;                         /* unos 10 MB con las ROM: va en el montón */
    int usar_recomp;
    int prueba;                     /* el interruptor de prueba del gabinete */
    u8 rgb[XM_ANCHO * XM_ALTO * 3];
    uint32_t pixeles[XM_ANCHO * XM_ALTO];
} Maquina;

static void cerrar(void *p) { free(p); }

static void *abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    Maquina *m = calloc(1, sizeof *m);
    if (!m) { snprintf(err, errn, "sin memoria"); return NULL; }
    if (xmen_cargar_set(&m->g, roms, set, err, errn)) { free(m); return NULL; }
#ifdef XMEN_CON_RECOMP
    m->usar_recomp = !interprete && !strcmp(set, XMEN_SET_RECOMP);
#else
    (void)interprete;
#endif
    return m;
}

static int recompilado(const void *p) { return ((const Maquina *)p)->usar_recomp; }

static void encender(void *p, const uint8_t *nv, size_t n)
{
    xmen_encender(&((Maquina *)p)->g, nv && n == XM_NV_TAM ? nv : NULL);
}

static void reiniciar(void *p) { xmen_reiniciar(&((Maquina *)p)->g); }

/* Cuatro jugadores (los sets de dos ignoran el 3 y el 4): 1 y 3 en un puerto y 2 y 4 en el otro, con su moneda; sus Start van
 * con el interruptor de prueba. Todo activo en bajo */
static void controles(Maquina *m, const ArcadeEntradas *e)
{
    static const struct { unsigned control; u16 bit; } bits[] = {
        { ARCADE_ARR, 0x01 }, { ARCADE_ABA, 0x02 }, { ARCADE_IZQ, 0x04 }, { ARCADE_DER, 0x08 },
        { ARCADE_B1, 0x10 }, { ARCADE_B2, 0x20 }, { ARCADE_B3, 0x40 },
    };
    u16 p1p3 = 0, p2p4 = 0, resto = 0;
    for (int j = 0; j < 4; j++) {
        u16 mando = 0;
        for (size_t b = 0; b < sizeof bits / sizeof bits[0]; b++)
            if (e->jugador[j] & bits[b].control) mando |= bits[b].bit;
        if (e->monedas >> j & 1u) mando |= 0x80u;
        mando = (u16)(mando << (j >= 2 ? 8 : 0));
        if (j & 1) p2p4 |= mando;
        else p1p3 |= mando;
        if (e->jugador[j] & ARCADE_START) resto |= (u16)(0x100u << j);
    }
    if (m->prueba) resto |= PUERTO_PRUEBA;
    xmen_puertos_en_reposo(&m->g);
    m->g.p1p3 = (u16)~p1p3;
    m->g.p2p4 = (u16)~p2p4;
    m->g.eeprom_puerto = (u16)(0xFFFFu & ~resto);
}

static void cuadro(void *p, const ArcadeEntradas *e)
{
    Maquina *m = p;
    controles(m, e);
#ifdef XMEN_CON_RECOMP
    if (m->usar_recomp) { xmen_cuadro_nativo(&m->g); return; }
#endif
    xmen_cuadro(&m->g);
}

static const uint32_t *imagen(void *p)
{
    Maquina *m = p;
    xmen_video_dibujar(&m->g, m->rgb);
    for (int i = 0; i < XM_ANCHO * XM_ALTO; i++)
        m->pixeles[i] = (uint32_t)m->rgb[3 * i] << 16 | (uint32_t)m->rgb[3 * i + 1] << 8 | m->rgb[3 * i + 2];
    return m->pixeles;
}

static size_t audio(void *p, int16_t *dst, size_t max) { return xmen_sonido_audio(&((Maquina *)p)->g, dst, max); }

static size_t estado_tam(const void *p)
{
    EstadoPlaca e;
    xmen_estado(&((Maquina *)p)->g, &e);
    return estado_placa_tam(&e);
}

static size_t estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    EstadoPlaca e;
    xmen_estado(&((Maquina *)p)->g, &e);
    return estado_placa_escribir(&e, dst, n);
}

static int estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    Maquina *m = p;
    EstadoPlaca e;
    xmen_estado(&m->g, &e);
    if (estado_placa_leer(&e, src, n, err, errn)) return 1;
    m->g.son.aud_leidas = m->g.son.aud_n;       /* sin el sonido que quedaba por sacar */
    return 0;
}

/* La EEPROM: los ajustes del operador y los récords */
static size_t nv(const void *p, uint8_t *dst, size_t max)
{
    if (max < XM_NV_TAM) return 0;
    memcpy(dst, ((const Maquina *)p)->g.ee.datos, XM_NV_TAM);
    return XM_NV_TAM;
}

static void resumen(const void *p, char *dst, size_t n)
{
    snprintf(dst, n, "reinicios por watchdog: %lu", (unsigned long)((const Maquina *)p)->g.wd_reinicios);
}

static int servicio(void *p)
{
    Maquina *m = p;
    m->prueba = !m->prueba;
    return m->prueba;
}

const ArcadeJuego arcade_juego = {
    "xmen", XMEN_SET_RECOMP, XM_ANCHO, XM_ALTO, (double)XM_RELOJ / (XM_LINEAS * XM_CICLOS_LINEA), XM_AUD_HZ,
    abrir, cerrar, recompilado, encender, reiniciar, cuadro, imagen, audio,
    estado_tam, estado_guardar, estado_cargar, nv, resumen,
    .servicio = servicio,
    .botones = 3                    /* de lo demás opcional no usa nada: queda en NULL */
};
