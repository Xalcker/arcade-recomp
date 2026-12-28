/*
 * El driver de la placa para la ventana común (neogeo_driver.h): la traducción entre el contrato y la placa.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "neogeo_driver.h"
#include "neogeo_estado.h"
#include "neogeo_placa.h"
#include "neogeo_sonido.h"
#include "neogeo_video.h"
#ifdef NEOGEO_CON_RECOMP
#include "neogeo_recomp.h"
#endif

typedef struct {
    Neogeo g;                   /* varios MB: va en el montón */
    int usar_recomp;
    uint32_t pixeles[NG_ANCHO * NG_ALTO];
} Maquina;

/* La hora con la que enciende, siempre la misma: 1 de enero de 2026, jueves, a mediodía */
static const Upd4990aHora ENCENDIDO = { 26, 1, 1, 5, 12, 0, 0 };

void neogeo_drv_cerrar(void *p)
{
    if (p) neogeo_descargar(&((Maquina *)p)->g);
    free(p);
}

void *neogeo_drv_abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    Maquina *m = calloc(1, sizeof *m);
    if (!m) { snprintf(err, errn, "sin memoria"); return NULL; }
    if (neogeo_cargar_set(&m->g, roms, set, err, errn)) {
        free(m);
        return NULL;
    }
#ifdef NEOGEO_CON_RECOMP
    m->usar_recomp = !interprete && !strcmp(set, NEOGEO_SET_RECOMP);
#else
    (void)interprete;
#endif
    return m;
}

int neogeo_drv_recompilado(const void *p) { return ((const Maquina *)p)->usar_recomp; }

/* La memoria no volátil es la RAM con pila: de fábrica, en ceros (como MAME) */
void neogeo_drv_encender(void *p, const uint8_t *nv, size_t n)
{
    Maquina *m = p;
    if (nv && n == sizeof m->g.sram) memcpy(m->g.sram, nv, sizeof m->g.sram);
    else memset(m->g.sram, 0, sizeof m->g.sram);
    neogeo_encender(&m->g, &ENCENDIDO);
}

void neogeo_drv_reiniciar(void *p) { neogeo_reiniciar(&((Maquina *)p)->g); }

static void controles(Neogeo *g, const ArcadeEntradas *e)
{
    static const struct { unsigned control; u8 bit; } bits[] = {
        { ARCADE_ARR, 0x01 }, { ARCADE_ABA, 0x02 }, { ARCADE_IZQ, 0x04 }, { ARCADE_DER, 0x08 },
        { ARCADE_B1, 0x10 }, { ARCADE_B2, 0x20 }, { ARCADE_B3, 0x40 }, { ARCADE_B4, 0x80 },
    };
    u8 mando[2] = { 0, 0 }, start = 0;
    for (int j = 0; j < 2; j++) {
        for (size_t b = 0; b < sizeof bits / sizeof bits[0]; b++)
            if (e->jugador[j] & bits[b].control) mando[j] |= bits[b].bit;
        if (e->jugador[j] & ARCADE_START) start |= (u8)(1u << (2 * j));
    }
    neogeo_entradas(g, mando[0], mando[1], (u8)(e->monedas & 3u), start);
}

void neogeo_drv_cuadro(void *p, const ArcadeEntradas *e)
{
    Maquina *m = p;
    controles(&m->g, e);
#ifdef NEOGEO_CON_RECOMP
    if (m->usar_recomp) { plan_cuadro_nativo(&m->g); return; }
#endif
    plan_cuadro(&m->g);
}

const uint32_t *neogeo_drv_imagen(void *p)
{
    Maquina *m = p;
    const u8 *rgb = neogeo_video_imagen(&m->g);
    for (int i = 0; i < NG_ANCHO * NG_ALTO; i++, rgb += 3) m->pixeles[i] = (uint32_t)rgb[0] << 16 | (uint32_t)rgb[1] << 8 | rgb[2];
    return m->pixeles;
}

size_t neogeo_drv_audio(void *p, int16_t *dst, size_t max) { return neogeo_sonido_audio(&((Maquina *)p)->g, dst, max); }

size_t neogeo_drv_estado_tam(const void *p)
{
    EstadoPlaca e;
    neogeo_estado(&((Maquina *)p)->g, &e);
    return estado_placa_tam(&e);
}

size_t neogeo_drv_estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    EstadoPlaca e;
    neogeo_estado(&((Maquina *)p)->g, &e);
    return estado_placa_escribir(&e, dst, n);
}

int neogeo_drv_estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    EstadoPlaca e;
    neogeo_estado(&((Maquina *)p)->g, &e);
    return estado_placa_leer(&e, src, n, err, errn);
}

void neogeo_drv_resumen(const void *p, char *dst, size_t n)
{
    const Neogeo *g = &((const Maquina *)p)->g;
    snprintf(dst, n, "%llu cuadros, %lu IRQ de vblank, %lu reinicios del perro guardián, %lu accesos sin dispositivo",
             (unsigned long long)g->cuadros, (unsigned long)g->plan.atendidas[NG_IRQ_VBLANK], (unsigned long)g->plan.reinicios,
             (unsigned long)g->unmapped);
}

size_t neogeo_drv_nv(const void *p, uint8_t *dst, size_t max)
{
    const Neogeo *g = &((const Maquina *)p)->g;
    if (max < sizeof g->sram) return 0;
    memcpy(dst, g->sram, sizeof g->sram);
    return sizeof g->sram;
}

uint8_t *neogeo_drv_interruptor(void *p, int banco) { return neogeo_interruptor(&((Maquina *)p)->g, banco); }
