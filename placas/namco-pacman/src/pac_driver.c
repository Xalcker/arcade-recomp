/*
 * El driver de la placa (ver pac_driver.h): solo la traducción entre el contrato de la ventana y la placa.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pac_driver.h"
#include "pac_estado.h"
#include "pac_juego.h"
#include "pac_load.h"
#include "pac_placa.h"
#include "pac_video.h"
#ifdef PAC_CON_RECOMP
#include "pac_recomp.h"
#endif

typedef struct {
    Pac g;
    int usar_recomp;
    u8 rgb[PAC_ANCHO * PAC_ALTO * 3];
    uint32_t pixeles[PAC_ANCHO * PAC_ALTO];
} Maquina;

void pac_drv_cerrar(void *p) { free(p); }

void *pac_drv_abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    Maquina *m = calloc(1, sizeof *m);
    if (!m) { snprintf(err, errn, "sin memoria"); return NULL; }
    if (pac_cargar_set(&m->g, roms, set, err, errn)) { free(m); return NULL; }
#ifdef PAC_CON_RECOMP
    m->usar_recomp = !interprete && !strcmp(set, PAC_SET_RECOMP);
#else
    (void)interprete;
#endif
    return m;
}

int pac_drv_recompilado(const void *p) { return ((const Maquina *)p)->usar_recomp; }

/* La placa no conserva nada al apagarse: el récord se pierde, como en la máquina */
void pac_drv_encender(void *p, const uint8_t *nv, size_t n)
{
    (void)nv;
    (void)n;
    pac_encender(&((Maquina *)p)->g);
}

size_t pac_drv_nv(const void *p, uint8_t *dst, size_t max)
{
    (void)p;
    (void)dst;
    (void)max;
    return 0;
}

void pac_drv_reiniciar(void *p) { pac_reiniciar(&((Maquina *)p)->g); }

/* En los juegos en los que los jugadores se turnan, el mueble vertical tiene unos solos mandos, los del 1, y aquí los mueve cualquiera de
 * los dos. En el de mesa, y si juegan a la vez, el 2 tiene los suyos */
static void controles(Maquina *m, const ArcadeEntradas *e)
{
    u8 p[2], start = 0;
    for (int j = 0; j < 2; j++) {
        const unsigned c = e->jugador[j];
        p[j] = (u8)(!!(c & ARCADE_ARR) | !!(c & ARCADE_ABA) << 1 | !!(c & ARCADE_IZQ) << 2 | !!(c & ARCADE_DER) << 3);
        if (c & ARCADE_B1) p[j] |= PAC_BOTON;
        if (c & ARCADE_START) start |= (u8)(1u << j);
    }
    pac_entradas(&m->g, pac_juego.a_la_vez ? p[0] : p[0] | p[1], p[1], e->monedas & 3, start);
}

void pac_drv_cuadro(void *p, const ArcadeEntradas *e)
{
    Maquina *m = p;
    controles(m, e);
#ifdef PAC_CON_RECOMP
    if (m->usar_recomp) { plan_cuadro_nativo(&m->g); return; }
#endif
    plan_cuadro(&m->g);
}

const uint32_t *pac_drv_imagen(void *p)
{
    Maquina *m = p;
    pac_video_dibujar(&m->g, m->rgb);
    for (int i = 0; i < PAC_ANCHO * PAC_ALTO; i++)
        m->pixeles[i] = (uint32_t)m->rgb[3 * i] << 16 | (uint32_t)m->rgb[3 * i + 1] << 8 | m->rgb[3 * i + 2];
    return m->pixeles;
}

size_t pac_drv_audio(void *p, int16_t *dst, size_t max) { return pac_audio(&((Maquina *)p)->g, dst, max); }

size_t pac_drv_estado_tam(const void *p)
{
    EstadoPlaca e;
    pac_estado(&((Maquina *)p)->g, &e);
    return estado_placa_tam(&e);
}

size_t pac_drv_estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    EstadoPlaca e;
    pac_estado(&((Maquina *)p)->g, &e);
    return estado_placa_escribir(&e, dst, n);
}

int pac_drv_estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    EstadoPlaca e;
    pac_estado(&((Maquina *)p)->g, &e);
    return estado_placa_leer(&e, src, n, err, errn);
}

/* F2: el interruptor de prueba. Hay juegos que no lo tienen, o que lo llevan en los DSW: en ellos no hace nada */
int pac_drv_servicio(void *p)
{
    Pac *g = &((Maquina *)p)->g;
    g->servicio = !g->servicio;
    return g->servicio;
}

void pac_drv_resumen(const void *p, char *dst, size_t n)
{
    snprintf(dst, n, "reinicios por watchdog: %lu", (unsigned long)((const Maquina *)p)->g.plan.reinicios);
}

uint8_t *pac_drv_interruptor(void *p, int banco) { return pac_interruptor(&((Maquina *)p)->g, banco); }
