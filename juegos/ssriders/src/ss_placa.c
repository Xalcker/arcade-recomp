/*
 * Control de la placa: reset, cuadro, IRQ de vblank y watchdog. Los tiempos son los de MAME
 * (ver SS_CICLOS_* en ss.h).
 */
#include "ss.h"
#include "ss_oraculo.h"
#include "ss_placa.h"
#include "ss_sonido.h"
#include "ss_video.h"

void ss_encender(Ss *g, const u8 *eeprom)
{
    er5911_init(&g->eeprom, eeprom);
    ss_sonido_encender(g);
    ss_reset(g);
}

void ss_reset(Ss *g)
{
    er5911_reset(&g->eeprom);
    g->irq_k52109 = 0;
    g->cpu.ipl = 0;
    g->wd_ultimo = g->cyc;
    m68k_reset(g);
    ss_sonido_reiniciar(g);      /* MAME: el reinicio de la placa también reinicia el Z80 */
}

/* La IRQ de vblank: solo si el juego tiene habilitado el bit 2 de 0x1D00 */
static void vblank_inicio(Ss *g)
{
    if (g->video) ss_video_vblank(g);          /* la foto del vídeo para el dibujo (MAME dibuja al empezar el vblank) */
    if (g->irq_k52109 & 0x04u) {
        g->cpu.ipl = 4;
        g->est_irq++;
    }
}

/* Se llama después de cada instrucción: decide el vblank y el watchdog, y cuándo acaba el cuadro.
 * Si el watchdog reinicia el 68000, deja reinicio_wd = 1 (el código recompilado tiene que saltar al
 * PC del reinicio en vez de seguir con el suyo). */
int ss_despues(Ss *g)
{
    int64_t t = (int64_t)(g->cyc - g->cuadro_ini);    /* con signo: el primer cuadro empieza (nominal) después del reset */
    if (ss_oraculo_activo && !g->vblank_hecho && t >= (int64_t)SS_CICLOS_VBLANK) {
        /* La RAM del Z80 del volcado es la del instante del vblank (ver ss_oraculo.h): el Z80 llega hasta ahí antes de
         * seguir con el resto de la instrucción del 68000. No cambia el resultado: es el mismo avance en dos tramos. */
        ss_sonido_hasta(g, g->cuadro_ini + SS_CICLOS_VBLANK);
        ss_oraculo_vblank(g);
    }
    ss_sonido_al_dia(g);         /* el Z80 y el K053260 van al mismo ciclo que el 68000 */
    if (ss_oraculo_activo) ss_oraculo_despues(g);   /* si el 68000 acaba de entrar en la IRQ: muestra del volcado */

    if (!g->vblank_hecho && t >= (int64_t)SS_CICLOS_VBLANK) {
        g->vblank_hecho = 1;
        vblank_inicio(g);
    }
    if (g->cyc - g->wd_ultimo >= SS_CICLOS_WATCHDOG) {
        g->est_wd_reset++;
        g->reinicio_wd = 1;
        ss_reset(g);                 /* MAME: schedule_soft_reset(); aquí, el reinicio del 68000 */
    }
    return t >= (int64_t)SS_CICLOS_CUADRO;
}

void ss_cuadro_inicio(Ss *g)
{
    /* Inicio nominal del cuadro (ver SS_CICLOS_FASE): no g->cyc, que acumularía en cada cuadro lo que se pasa la última
     * instrucción (~0,45 µs por cuadro: tras 1500 cuadros, 0,68 ms de deriva respecto a MAME) */
    g->cuadro_ini = g->cuadros == 0 ? SS_CICLOS_FASE : g->cuadro_ini + SS_CICLOS_CUADRO;
    g->vblank_hecho = 0;
    if (g->video) ss_video_inicio_cuadro(g);   /* el scroll se toma al terminar el vblank anterior */
}

void ss_cuadro(Ss *g)
{
    ss_cuadro_inicio(g);
    m68k_run(g, ss_despues);
    ss_audio_hasta(g, g->cyc);                 /* el audio llega hasta el final del cuadro aunque el Z80 no escriba */
    g->cuadros++;
}
