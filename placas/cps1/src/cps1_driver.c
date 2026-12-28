/* La traducción entre el contrato de la ventana común y la placa (cps1_driver.h) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cps1_driver.h"
#include "cps1_es.h"
#include "cps1_estado.h"
#include "cps1_load.h"
#include "cps1_placa.h"
#include "cps1_qsound.h"
#include "cps1_sonido.h"
#include "cps1_video.h"
#ifdef CPS1_CON_RECOMP
#include "cps1_recomp.h"
#endif

typedef struct {
    Cps1 g;                     /* 4,6 MB: va en el montón */
    Cps1Imagen *im;
    char set[32];
    u32 programa;               /* CRC-32 del programa, para los estados */
    int usar_recomp;
    uint32_t pixeles[CPS1_ANCHO * CPS1_ALTO];
} Maquina;

void cps1_drv_cerrar(void *p)
{
    Maquina *m = p;
    if (!m) return;
    cps1_imagen_liberar(m->im);
    cps1_liberar(&m->g);
    free(m);
}

void *cps1_drv_abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    Maquina *m = calloc(1, sizeof *m);
    if (!m) { snprintf(err, errn, "sin memoria"); return NULL; }
    snprintf(m->set, sizeof m->set, "%s", set);
    if (cps1_cargar_set(&m->g, &cps1_juego, roms, set, err, errn)) goto mal;
    m->im = cps1_imagen_crear(&m->g);
    if (!m->im) { snprintf(err, errn, "sin memoria para la imagen"); goto mal; }
#ifdef CPS1_CON_RECOMP
    m->usar_recomp = !interprete && !strcmp(set, CPS1_SET_RECOMP);
#else
    (void)interprete;
#endif
    cps1_encender(&m->g);
    m->programa = cps1_estado_programa(&m->g);   /* tras encender: las protecciones de algunos piratas cambian la ROM */
    return m;
mal:
    cps1_drv_cerrar(m);
    return NULL;
}

int cps1_drv_recompilado(const void *p) { return ((const Maquina *)p)->usar_recomp; }

/* Solo la placa QSound tiene memoria que se conserva, su EEPROM. En las demás los récords se pierden al apagar, como en la original. Sin nada
 * guardado está borrada, y el juego la llena al arrancar */
void cps1_drv_encender(void *p, const uint8_t *nv, size_t n)
{
    u8 *ee = cps1_qsound_eeprom(&((Maquina *)p)->g);
    if (ee && nv && n == CPS1_QS_NV_TAM) memcpy(ee, nv, n);
    else if (ee) memset(ee, 0xFF, CPS1_QS_NV_TAM);
    cps1_drv_reiniciar(p);
}

size_t cps1_drv_nv(const void *p, uint8_t *dst, size_t max)
{
    const u8 *ee = cps1_qsound_eeprom(&((Maquina *)p)->g);
    if (!ee || max < CPS1_QS_NV_TAM) return 0;
    memcpy(dst, ee, CPS1_QS_NV_TAM);
    return CPS1_QS_NV_TAM;
}

/* El interruptor de prueba es del gabinete: ni reiniciar la placa ni cargar un estado lo mueven. La EEPROM guarda lo suyo */
void cps1_drv_reiniciar(void *p)
{
    Maquina *m = p;
    const int prueba = m->g.prueba;
    u8 guardado[CPS1_QS_NV_TAM];
    const size_t n = cps1_drv_nv(m, guardado, sizeof guardado);
    cps1_encender(&m->g);
    if (n) memcpy(cps1_qsound_eeprom(&m->g), guardado, n);
    m->g.prueba = prueba;
}

void cps1_drv_cuadro(void *p, const ArcadeEntradas *e)
{
    static const struct { unsigned control; u16 boton; } BOTONES[] = {
        { ARCADE_IZQ, CPS1_IZQ }, { ARCADE_DER, CPS1_DER }, { ARCADE_ARR, CPS1_ARR }, { ARCADE_ABA, CPS1_ABA },
        { ARCADE_B1, CPS1_B1 }, { ARCADE_B2, CPS1_B2 }, { ARCADE_B3, CPS1_B3 }, { ARCADE_B4, CPS1_B4 },
        { ARCADE_B5, CPS1_B5 }, { ARCADE_B6, CPS1_B6 }, { ARCADE_START, CPS1_START },
    };
    Maquina *m = p;
    for (int j = 0; j < CPS1_JUGADORES; j++) {
        u16 v = 0;
        for (size_t b = 0; b < sizeof BOTONES / sizeof BOTONES[0]; b++)
            if (e->jugador[j] & BOTONES[b].control) v |= BOTONES[b].boton;
        cps1_pulsar(&m->g, j, 0x7FF, 0);
        cps1_pulsar(&m->g, j, v, 1);
    }
    cps1_pulsar_monedas(&m->g, 0x0F, 0);
    cps1_pulsar_monedas(&m->g, (u8)(e->monedas & ((1u << CPS1_JUGADORES) - 1u)), 1);
#ifdef CPS1_CON_RECOMP
    if (m->usar_recomp) { plan_cuadro_nativo(&m->g); return; }
#endif
    plan_cuadro(&m->g);
}

const uint32_t *cps1_drv_imagen(void *p)
{
    Maquina *m = p;
    cps1_video_dibujar(&m->g, m->im);
    const u8 *rgb = m->im->rgb;
    for (int i = 0; i < CPS1_ANCHO * CPS1_ALTO; i++)
        m->pixeles[i] = (uint32_t)rgb[3 * i] << 16 | (uint32_t)rgb[3 * i + 1] << 8 | rgb[3 * i + 2];
    return m->pixeles;
}

size_t cps1_drv_audio(void *p, int16_t *dst, size_t max) { return cps1_sonido_audio(&((Maquina *)p)->g, dst, max); }

/* El estado, con el CRC-32 del programa que ya se calculó al abrir */
static void describir(const void *p, EstadoPlaca *e)
{
    Maquina *m = (Maquina *)p;
    cps1_estado(&m->g, e);
    e->rom = NULL;
    e->programa = m->programa;
}

size_t cps1_drv_estado_tam(const void *p)
{
    EstadoPlaca e;
    describir(p, &e);
    return estado_placa_tam(&e);
}

size_t cps1_drv_estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    EstadoPlaca e;
    describir(p, &e);
    return estado_placa_escribir(&e, dst, n);
}

int cps1_drv_estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    Maquina *m = p;
    const int prueba = m->g.prueba;
    EstadoPlaca e;
    describir(p, &e);
    if (estado_placa_leer(&e, src, n, err, errn)) return 1;
    m->g.prueba = prueba;
    if (m->g.son) m->g.son->aud_leidas = m->g.son->aud_n;       /* sin el sonido que quedaba por sacar */
    if (m->g.qs) m->g.qs->aud_leidas = m->g.qs->aud_n;
    return 0;
}

/* F2: el interruptor de prueba, que abre el menú de servicio del arcade */
int cps1_drv_servicio(void *p)
{
    Maquina *m = p;
    m->g.prueba = !m->g.prueba;
    return m->g.prueba;
}

uint8_t *cps1_drv_interruptor(void *p, int banco) { return cps1_interruptor(&((Maquina *)p)->g, banco); }

const char *cps1_drv_error(const void *p)
{
    return ((const Maquina *)p)->g.cpu.halted ? "el 68000 se detuvo (doble fallo)" : NULL;
}
