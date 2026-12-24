/*
 * Control de la placa CPS1 (ver cps1_placa.h).
 */
#include <string.h>

#include "cps1_es.h"
#include "cps1_oraculo.h"
#include "cps1_placa.h"
#include "cps1_sonido.h"
#include "cps1_video.h"
#include "m68k_tiempo.h"

void cps1_encender(Cps1 *g, const char *set)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->vram, 0, sizeof g->vram);
    if (g->ext) memset(g->ext, 0, CPS1_EXT_TAM + CPS1_EXT2_TAM);
    memset(g->pulsado, 0, sizeof g->pulsado);
    g->monedas = g->servicio = g->prueba = 0;
    g->ctl_monedas = 0;             /* con la entrada de monedas cerrada: el juego la abre al arrancar */
    g->monedas_abiertas = 0;
    memset(g->cps_a, 0, sizeof g->cps_a);
    memset(g->cps_b, 0, sizeof g->cps_b);
    memset(g->latch, 0, sizeof g->latch);
    cps1_video_encender(g);
    cps1_sonido_encender(g);
    memset(g->exc_count, 0, sizeof g->exc_count);
    g->cyc = 0;
    g->jb = NULL;
    g->unmapped = 0;
    g->ult_sin_dispositivo = 0;
    g->cuadro_ini = 0;
    g->cuadros = 0;
    g->irq_hasta = 0;
    g->vblank_pendiente = 0;
    g->est_irq = g->est_irq_ack = g->irq_vistas = 0;
    cps1_es_proteger(g, set);
    m68k_reset(g);
    g->cyc = M68K_CICLO_INICIAL;    /* la fase de MAME (medido con las primeras escrituras del arranque) */
    m68k_tiempo_empezar(g);
}

/*
 * El 68000 decide si atiende una interrupción antes de que termine la instrucción, casi siempre al pedir la palabra siguiente:
 * si el vblank llega después, no lo ve hasta la instrucción siguiente (y si esa lo enmascara, hasta que se vuelva a abrir).
 * nucleos/m68k_irq dice dónde, instrucción por instrucción, como MAME 0.289. Parado en STOP lo ve al momento.
 */
static void pedir_irq(Cps1 *g)
{
    if (g->vblank_pendiente && (g->cpu.stopped || g->irq_hasta >= g->cuadro_ini)) {
        g->vblank_pendiente = 0;
        g->cpu.ipl = 2;
        g->est_irq++;
    }
}

int cps1_despues(Cps1 *g)
{
    const int entrada = g->est_irq_ack != g->irq_vistas;    /* el paso fue la entrada a la interrupción */
    /* Casi siempre no hay nada que decidir: ni un vblank por ver, ni el fin del cuadro, ni un volcado */
    if (!entrada && !g->vblank_pendiente && !cps1_oraculo_activo &&
        g->cyc + M68K_AJUSTE_MAX - g->cuadro_ini < CPS1_CICLOS_CUADRO(g)) {
        m68k_tiempo_seguir(g);
        return 0;
    }
    g->irq_vistas = g->est_irq_ack;
    m68k_tiempo_anotar(g, entrada);
    pedir_irq(g);
    if (cps1_oraculo_activo) cps1_oraculo_despues(g);   /* si el 68000 acaba de entrar en la IRQ: muestra del volcado */
    return g->cyc - g->cuadro_ini >= CPS1_CICLOS_CUADRO(g);
}

void cps1_cuadro_inicio(Cps1 *g)
{
    /* Inicio nominal, no g->cyc: así no se acumula en cada cuadro lo que se pasa la última instrucción */
    g->cuadro_ini = g->cuadros * CPS1_CICLOS_CUADRO(g);
    if (g->cuadros > 0) {           /* cada cuadro empieza en un vblank, menos el primero (que empieza en el reset) */
        cps1_video_vblank(g);
        cps1_sonido_vblank(g);
        cps1_es_vblank(g);
        g->vblank_pendiente = 1;
        pedir_irq(g);
    }
}

void cps1_cuadro(Cps1 *g)
{
    cps1_cuadro_inicio(g);
    m68k_run(g, cps1_despues);
    g->cuadros++;
}
