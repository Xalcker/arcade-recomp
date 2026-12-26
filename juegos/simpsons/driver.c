/*
 * El driver de The Simpsons para la ventana común (frontal/arcade_juego.h). Aquí no hay ventana, teclas ni archivos de datos: solo la
 * traducción entre el contrato y la placa, y los ajustes que el arcade guarda en su EEPROM.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"
#include "simpsons_ajustes.h"
#include "simpsons_estado.h"
#include "simpsons_load.h"
#include "simpsons_placa.h"
#include "simpsons_video.h"
#ifdef SIMPSONS_CON_RECOMP
#include "simpsons_recomp.h"
#endif
#ifndef SIMPSONS_SET_RECOMP
#define SIMPSONS_SET_RECOMP "simpsons"
#endif

typedef struct {
    Simpsons g;                     /* unos 7 MB con las ROM: va en el montón */
    SimpsonsVideo video;
    int usar_recomp;
    int prueba;                     /* el interruptor de prueba del gabinete */
    u8 rgb[SI_ANCHO * SI_ALTO * 3];
    uint32_t pixeles[SI_ANCHO * SI_ALTO];
    ArcadeOpcion ajustes[SI_AJUSTES];
    ArcadePagina pagina;
} Maquina;

static void cerrar(void *p) { free(p); }

static void *abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    Maquina *m = calloc(1, sizeof *m);
    if (!m) { snprintf(err, errn, "sin memoria"); return NULL; }
    if (simpsons_cargar_set(&m->g, roms, set, err, errn)) { free(m); return NULL; }
    m->g.fijo.video = &m->video;
#ifdef SIMPSONS_CON_RECOMP
    m->usar_recomp = !interprete && !strcmp(set, SIMPSONS_SET_RECOMP);
#else
    (void)interprete;
#endif
    for (int i = 0; i < SI_AJUSTES; i++) {
        const SimpsonsAjuste *a = &simpsons_ajuste[i];
        m->ajustes[i] = (ArcadeOpcion){ a->clave, a->nombre, a->valores, a->n, NULL };
    }
    m->pagina = (ArcadePagina){ "Ajustes del juego", "Los cambios se aplican al reiniciar la partida", NULL, 1, SI_AJUSTES, m->ajustes };
    return m;
}

static int recompilado(const void *p) { return ((const Maquina *)p)->usar_recomp; }

static void encender(void *p, const uint8_t *nv, size_t n)
{
    simpsons_encender(&((Maquina *)p)->g, nv && n == SI_NV_TAM && simpsons_nv_vale(nv) ? nv : NULL);
}

static void reiniciar(void *p) { simpsons_reiniciar(&((Maquina *)p)->g); }

static void cuadro(void *p, const ArcadeEntradas *e)
{
    static const struct { unsigned control; u8 bit; } bits[] = {
        { ARCADE_IZQ, SI_IZQ }, { ARCADE_DER, SI_DER }, { ARCADE_ARR, SI_ARR }, { ARCADE_ABA, SI_ABA },
        { ARCADE_B1, SI_B1 }, { ARCADE_B2, SI_B2 }, { ARCADE_START, SI_START },
    };
    Maquina *m = p;
    for (int j = 0; j < 4; j++) {
        unsigned v = 0;
        for (size_t b = 0; b < sizeof bits / sizeof bits[0]; b++) if (e->jugador[j] & bits[b].control) v |= bits[b].bit;
        /* Una palanca no puede ir a los dos lados a la vez, y al juego lo confunde */
        if ((v & (SI_IZQ | SI_DER)) == (SI_IZQ | SI_DER)) v &= ~(unsigned)(SI_IZQ | SI_DER);
        if ((v & (SI_ARR | SI_ABA)) == (SI_ARR | SI_ABA)) v &= ~(unsigned)(SI_ARR | SI_ABA);
        m->g.mando[j] = (u8)v;
    }
    m->g.monedas = e->monedas & 0x0Fu;
    m->g.prueba = (u8)m->prueba;
#ifdef SIMPSONS_CON_RECOMP
    if (m->usar_recomp) { plan_cuadro_nativo(&m->g); return; }
#endif
    plan_cuadro(&m->g);
}

static const uint32_t *imagen(void *p)
{
    Maquina *m = p;
    simpsons_video_imagen(&m->video, m->rgb);
    for (int i = 0; i < SI_ANCHO * SI_ALTO; i++)
        m->pixeles[i] = (uint32_t)m->rgb[3 * i] << 16 | (uint32_t)m->rgb[3 * i + 1] << 8 | m->rgb[3 * i + 2];
    return m->pixeles;
}

static size_t audio(void *p, int16_t *dst, size_t max) { return ks_audio(&((Maquina *)p)->g, dst, max); }

/* --- El estado guardado y la EEPROM --- */

static size_t estado_tam(const void *p)
{
    EstadoPlaca e;
    simpsons_estado(&((Maquina *)p)->g, &e);
    return estado_placa_tam(&e);
}

static size_t estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    EstadoPlaca e;
    simpsons_estado(&((Maquina *)p)->g, &e);
    return estado_placa_escribir(&e, dst, n);
}

static int estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    Maquina *m = p;
    EstadoPlaca e;
    simpsons_estado(&m->g, &e);
    if (estado_placa_leer(&e, src, n, err, errn)) return 1;
    m->g.aud_leidas = m->g.aud_n;           /* sin el sonido que quedaba por sacar */
    simpsons_video_dibujar(&m->g);          /* la imagen no va en el estado */
    return 0;
}

static size_t nv(const void *p, uint8_t *dst, size_t max)
{
    if (max < SI_NV_TAM) return 0;
    memcpy(dst, ((const Maquina *)p)->g.ee.datos, SI_NV_TAM);
    return SI_NV_TAM;
}

/* --- Las opciones: los ajustes de la EEPROM, que el juego lee al arrancar --- */

static int paginas(void *p, const ArcadePagina **salida)
{
    *salida = &((Maquina *)p)->pagina;
    return 1;
}

static int opcion(const void *p, int pagina, int i)
{
    (void)pagina;
    return simpsons_ajuste_leer(((const Maquina *)p)->g.ee.datos, i);
}

static void poner(void *p, int pagina, int i, int valor)
{
    Maquina *m = p;
    (void)pagina;
    er5911_reset(&m->g.ee);                 /* si estaba a medias de una orden, la deja */
    simpsons_ajuste_poner(m->g.ee.datos, i, valor);
}

static int servicio(void *p)
{
    Maquina *m = p;
    m->prueba = !m->prueba;
    return m->prueba;
}

static void resumen(const void *p, char *dst, size_t n)
{
    snprintf(dst, n, "reinicios por watchdog: %lu", (unsigned long)((const Maquina *)p)->g.plan.reinicios);
}

const ArcadeJuego arcade_juego = {
    &simpsons_roms, SIMPSONS_SET_RECOMP, abrir, cerrar, recompilado, encender, reiniciar, cuadro, imagen, audio,
    estado_tam, estado_guardar, estado_cargar, nv, resumen,
    .paginas = paginas, .opcion = opcion, .poner = poner, .servicio = servicio      /* de lo demás opcional no usa nada: queda en NULL */
};
