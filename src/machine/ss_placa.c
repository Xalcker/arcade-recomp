/*
 * Control de la placa: reset, cuadro, IRQ de vblank y watchdog. Los tiempos son los de MAME
 * (ver SS_CICLOS_* en ss.h).
 */
#include "ss.h"
#include "ss_placa.h"

void ss_encender(Ss *g, const u8 *eeprom)
{
    er5911_init(&g->eeprom, eeprom);
    /* PROVISIONAL (F2): el estado del sonido que escribe el Z80 (bit 7 = listo). El juego espera ese bit
     * al arrancar (bucle en 0x194C-0x1952: move.b $5C0601,d0 / bpl). Con 0 el juego se queda en ese bucle.
     * Se sustituye por el Z80 real en F5: el arranque necesita ese handshake antes de habilitar la IRQ. */
    for (int i = 0; i < 4; i++) g->k53260[i] = 0;
    g->k53260[2] = 0x80;
    ss_reset(g);
}

void ss_reset(Ss *g)
{
    er5911_reset(&g->eeprom);
    g->irq_k52109 = 0;
    g->cpu.ipl = 0;
    g->wd_ultimo = g->cyc;
    m68k_reset(g);
}

/* La IRQ de vblank: solo si el juego tiene habilitado el bit 2 de 0x1D00 */
static void vblank_inicio(Ss *g)
{
    if (g->irq_k52109 & 0x04u) {
        g->cpu.ipl = 4;
        g->est_irq++;
    }
}

/* Se llama después de cada instrucción: decide el vblank y el watchdog, y cuándo acaba el cuadro */
static int despues(Ss *g)
{
    u64 t = g->cyc - g->cuadro_ini;

    if (!g->vblank_hecho && t >= SS_CICLOS_VBLANK) {
        g->vblank_hecho = 1;
        vblank_inicio(g);
    }
    if (g->cyc - g->wd_ultimo >= SS_CICLOS_WATCHDOG) {
        g->est_wd_reset++;
        ss_reset(g);                 /* MAME: schedule_soft_reset(); aquí, el reinicio del 68000 */
    }
    return t >= SS_CICLOS_CUADRO;
}

void ss_cuadro(Ss *g)
{
    g->cuadro_ini = g->cyc;
    g->vblank_hecho = 0;
    m68k_run(g, despues);
    g->cuadros++;
}
