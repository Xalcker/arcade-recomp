/*
 * El driver de la placa para la ventana común (dd_driver.h): la traducción entre el contrato y la placa.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dd_driver.h"
#include "dd_estado.h"
#include "dd_load.h"
#include "dd_placa.h"
#include "dd_video.h"
#ifdef DD_CON_RECOMP
#include "dd_recomp.h"
#endif

typedef struct {
    Dd g;                       /* más de 1 MB: va en el montón */
    DdVideo video;
    int usar_recomp;
    uint32_t pixeles[DD_ANCHO * DD_ALTO];
} Maquina;

void dd_drv_cerrar(void *p) { free(p); }

void *dd_drv_abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    Maquina *m = calloc(1, sizeof *m);
    if (!m) { snprintf(err, errn, "sin memoria"); return NULL; }
    if (dd_cargar_set(&m->g, roms, set, err, errn)) {
        free(m);
        return NULL;
    }
    m->g.dsw[0] = DD_DSW0;
    m->g.dsw[1] = DD_DSW1;
    m->g.fijo.video = &m->video;
#ifdef DD_CON_RECOMP
    m->usar_recomp = !interprete && !strcmp(set, DD_SET_RECOMP);
#else
    (void)interprete;
#endif
    return m;
}

int dd_drv_recompilado(const void *p) { return ((const Maquina *)p)->usar_recomp; }

void dd_drv_encender(void *p, const uint8_t *nv, size_t n)
{
    (void)nv;
    (void)n;
    dd_encender(&((Maquina *)p)->g);
}

void dd_drv_reiniciar(void *p) { dd_reiniciar(&((Maquina *)p)->g); }

static void controles(Dd *g, const ArcadeEntradas *e)
{
    static const struct { unsigned control; u8 bit; } bits[] = {
        { ARCADE_IZQ, DD_IZQ }, { ARCADE_DER, DD_DER }, { ARCADE_ARR, DD_ARR }, { ARCADE_ABA, DD_ABA },
        { ARCADE_B1, DD_B1 }, { ARCADE_B2, DD_B2 }, { ARCADE_B3, DD_B3 }, { ARCADE_START, DD_START },
    };
    for (int j = 0; j < 2; j++) {
        g->mando[j] = 0;
        for (size_t b = 0; b < sizeof bits / sizeof bits[0]; b++)
            if (e->jugador[j] & bits[b].control) g->mando[j] |= bits[b].bit;
    }
    g->monedas = (u8)(e->monedas & 3u);
}

void dd_drv_cuadro(void *p, const ArcadeEntradas *e)
{
    Maquina *m = p;
    controles(&m->g, e);
#ifdef DD_CON_RECOMP
    if (m->usar_recomp) { plan_cuadro_nativo(&m->g); return; }
#endif
    plan_cuadro(&m->g);
}

const uint32_t *dd_drv_imagen(void *p)
{
    Maquina *m = p;
    const u8 *rgb = m->video.rgb;
    for (int i = 0; i < DD_ANCHO * DD_ALTO; i++, rgb += 3) m->pixeles[i] = (uint32_t)rgb[0] << 16 | (uint32_t)rgb[1] << 8 | rgb[2];
    return m->pixeles;
}

size_t dd_drv_audio(void *p, int16_t *dst, size_t max) { return dd_audio_leer(&((Maquina *)p)->g, dst, max); }

size_t dd_drv_estado_tam(const void *p)
{
    EstadoPlaca e;
    dd_estado(&((Maquina *)p)->g, &e);
    return estado_placa_tam(&e);
}

size_t dd_drv_estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    EstadoPlaca e;
    dd_estado(&((Maquina *)p)->g, &e);
    return estado_placa_escribir(&e, dst, n);
}

int dd_drv_estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    EstadoPlaca e;
    dd_estado(&((Maquina *)p)->g, &e);
    if (estado_placa_leer(&e, src, n, err, errn)) return 1;
    dd_video_dibujar(&((Maquina *)p)->g);
    return 0;
}

void dd_drv_resumen(const void *p, char *dst, size_t n)
{
    const Dd *g = &((const Maquina *)p)->g;
    snprintf(dst, n, "%llu cuadros, %lu NMI, sin perro guardián (reinicios: 0), accesos sin dispositivo: %lu", (unsigned long long)g->cuadros,
             (unsigned long)g->plan.atendidas[M9_LA_NMI], (unsigned long)g->unmapped);
}

/* La placa no guarda nada al apagarse */
size_t dd_drv_nv(const void *p, uint8_t *dst, size_t max)
{
    (void)p;
    (void)dst;
    (void)max;
    return 0;
}

uint8_t *dd_drv_interruptor(void *p, int banco) { return dd_interruptor(&((Maquina *)p)->g, banco); }
