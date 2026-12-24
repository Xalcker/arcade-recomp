/*
 * Control de la placa konami-tmnt2: reset, cuadro, IRQ de vblank y watchdog. La pantalla, el K052109 y el watchdog son los
 * mismos en TMNT2 y en Sunset Riders: 384 x 264 a 6 MHz, vblank desde la línea 240.
 */
#include <string.h>

#include "kt2_oraculo.h"
#include "kt2_placa.h"
#include "kt2_sonido.h"
#include "kt2_video.h"

/* Borra todo lo que no viene de las ROM: la RAM, la memoria de los chips y las estadísticas */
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
    memset(g->exc_count, 0, sizeof g->exc_count);
    g->cyc = 0;
    g->jb = NULL;
    g->unmapped = 0;
    g->ult_sin_dispositivo = 0;
    g->cuadro_ini = 0;
    g->vblank_hecho = 0;
    g->cuadros = 0;
    g->reinicio_wd = 0;
    g->est_irq = g->est_irq_ack = g->est_irq_reg_w = 0;
    g->est_wd_toques = g->est_wd_reset = 0;
    g->est_sonido = g->est_sin_logica = 0;
    KT2_BORRAR_PROPIO(g);           /* lo que solo tiene el juego; lo del sonido lo borra kt2_sonido_encender */
}

void kt2_encender(Kt2 *g, const u8 *eeprom)
{
    if (KT2_ENCENDIDO_BORRA) borrar(g);
    er5911_init(&g->eeprom, eeprom);
    kt2_sonido_encender(g);        /* el Z80, el YM2151 y el K053260 (y los latches del K053260) */
    kt2_reset(g);
}

void kt2_reset(Kt2 *g)
{
    er5911_reset(&g->eeprom);
    g->irq_k52109 = 0;
    g->cpu.ipl = 0;
    g->wd_ultimo = g->cyc;
    m68k_reset(g);
    kt2_sonido_reiniciar(g);       /* MAME: el reinicio de la placa también reinicia el Z80 */
}

/* La IRQ de vblank: solo si el juego tiene habilitado el bit 2 de 0x1D00 */
static void vblank_inicio(Kt2 *g)
{
    if (g->video) kt2_video_vblank(g);          /* la foto del vídeo para el dibujo (MAME dibuja al empezar el vblank) */
    if (g->irq_k52109 & 0x04u) {
        g->cpu.ipl = 4;
        g->est_irq++;
    }
}

int kt2_despues(Kt2 *g)
{
    int64_t t = (int64_t)(g->cyc - g->cuadro_ini);    /* con signo: el primer cuadro empieza (nominal) después del reset */
    if (kt2_oraculo_activo && !g->vblank_hecho && t >= (int64_t)KT2_CICLOS_VBLANK) {
        /* La RAM del Z80 del volcado es la del instante del vblank (ver kt2_oraculo.h): el Z80 llega hasta ahí antes de seguir
         * con el resto de la instrucción del 68000. No cambia el resultado: es el mismo avance en dos tramos. */
        kt2_sonido_hasta(g, g->cuadro_ini + KT2_CICLOS_VBLANK);
        kt2_oraculo_vblank(g);
    }
    kt2_sonido_al_dia(g);          /* el Z80 y el K053260 van al mismo ciclo que el 68000 */
    if (kt2_oraculo_activo) kt2_oraculo_despues(g);   /* si el 68000 acaba de entrar en la IRQ: muestra del volcado */

    if (!g->vblank_hecho && t >= (int64_t)KT2_CICLOS_VBLANK) {
        g->vblank_hecho = 1;
        vblank_inicio(g);
    }
    if (g->cyc - g->wd_ultimo >= KT2_CICLOS_WATCHDOG) {
        g->est_wd_reset++;
        g->reinicio_wd = 1;
        kt2_reset(g);              /* MAME: schedule_soft_reset(); aquí, el reinicio del 68000 y de la EEPROM */
    }
    return t >= (int64_t)KT2_CICLOS_CUADRO;
}

void kt2_cuadro_inicio(Kt2 *g)
{
    /* Inicio nominal del cuadro (ver KT2_CICLOS_FASE): no g->cyc, que acumularía en cada cuadro lo que se pasa la última
     * instrucción (~0,45 µs por cuadro: tras 1500 cuadros, 0,68 ms de deriva respecto a MAME) */
    g->cuadro_ini = g->cuadros == 0 ? KT2_CICLOS_FASE : g->cuadro_ini + KT2_CICLOS_CUADRO;
    g->vblank_hecho = 0;
    if (g->video) kt2_video_inicio_cuadro(g);   /* el scroll se toma al terminar el vblank anterior */
}

void kt2_cuadro(Kt2 *g)
{
    kt2_cuadro_inicio(g);
    m68k_run(g, kt2_despues);
    kt2_audio_hasta(g, g->cyc);    /* el audio llega hasta el final del cuadro aunque el Z80 no escriba */
    g->cuadros++;
}
