/*
 * Control de la placa konami-tmnt2 (ver kt2_placa.h).
 */
#include <string.h>

#include "kt2_load.h"
#include "kt2_oraculo.h"
#include "kt2_placa.h"
#include "kt2_sonido.h"
#include "kt2_video.h"

/* Borra lo que no viene de las ROM ni es del planificador: la RAM, la memoria de los chips y las estadísticas */
static void borrar(Kt2 *g)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->pal, 0, sizeof g->pal);
    memset(g->spr, 0, sizeof g->spr);
    memset(g->k52109, 0, sizeof g->k52109);
    memset(g->k53244, 0, sizeof g->k53244);
    memset(g->k53245_buf, 0, sizeof g->k53245_buf);
    memset(g->k53251, 0, sizeof g->k53251);
    memset(g->ram1c, 0, sizeof g->ram1c);
    g->reg_1c0200 = g->reg_1c0300 = 0;
    memset(g->pulsado, 0, sizeof g->pulsado);
    g->monedas = 0;
    g->servicio = 0;
    g->est_irq_ack = g->est_irq_reg_w = 0;
    g->est_wd_toques = 0;
    g->est_sonido = g->est_sin_logica = 0;
    KT2_BORRAR_PROPIO(g);           /* lo que solo tiene el juego; lo del sonido lo borra kt2_sonido_encender */
}

/* Lo que se reinicia además del 68000, que ya hizo su reset. `ciclo`: el que era antes de él */
static void reiniciar_chips(Kt2 *g, u64 ciclo)
{
    er5911_reset(&g->eeprom);
    g->irq_k52109 = 0;
    /* El watchdog cuenta desde el reinicio. En MAME no cuenta hasta el primer toque */
    g->plan.perro_ciclo = ciclo;
    g->plan.perro_armado = 1;
}

void kt2_encender(Kt2 *g, const u8 *eeprom)
{
    if (KT2_ENCENDIDO_BORRA) borrar(g);
    er5911_init(&g->eeprom, eeprom);
    plan_encender(g, &kt2_maquina);
    kt2_sonido_encender(g);         /* el Z80, el YM2151 y el K053260 (y los latches del K053260) */
    reiniciar_chips(g, 0);
}

void kt2_reset(Kt2 *g)
{
    const u64 ciclo = g->cyc;
    kt2_sonido_reiniciar(g, ciclo); /* MAME: el reinicio de la placa también reinicia el Z80 */
    plan_reiniciar(g);
    reiniciar_chips(g, ciclo);
}

/* La foto del vídeo para el dibujo: el scroll se toma al terminar el vblank y lo demás, al empezar el siguiente, que es cuando
 * dibuja MAME */
static void cuadro(Kt2 *g) { if (g->video) kt2_video_inicio_cuadro(g); }
static void vblank(Kt2 *g)
{
    if (g->video) kt2_video_vblank(g);
    kt2_sonido_hasta(g, g->plan.evento_ciclo);      /* en MAME ahí también acaba una franja */
}

/* La IRQ de vblank, solo si el juego la tiene habilitada en el bit 2 de 0x1D00 */
static int irq_abierta(const Kt2 *g, int nivel) { (void)nivel; return g->irq_k52109 >> 2 & 1; }

/* El Z80 y el audio llegan hasta el final del cuadro aunque el 68000 no los mire */
static void fin(Kt2 *g) { kt2_sonido_franjas(g, g->cyc); }

const PlanPlaca plan_placa = {
    .reiniciar = kt2_reset, .cuadro = cuadro, .vblank = vblank, .irq_abierta = irq_abierta, .fin = fin,
    .volcado = kt2_oraculo_despues, .volcado_iack = kt2_oraculo_iack,
};
