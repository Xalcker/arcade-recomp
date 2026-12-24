/*
 * Control de la placa de X-Men (ver xmen_placa.h). Los tiempos del 68000 siguen lo que se aprendió con CPS1
 * (docs/ALTA-JUEGO.md, «G2 en la práctica»): la IRQ por autovector espera al reloj E, se decide antes de terminar la
 * instrucción (nucleos/m68k_irq) y ADDQ.L/SUBQ.L #,An duran 8 ciclos.
 */
#include <string.h>

#include "m68k_irq.h"
#include "xmen_oraculo.h"
#include "xmen_placa.h"

#define LINEA_0 24u     /* la línea 0 de la pantalla, contada desde el vblank */

static void chips_a_cero(Xmen *g)
{
    k052109_reset(&g->k052109);
    k053247_reset(&g->k053247);
    k053251_reset(&g->k053251);
    g->k052109.rom = g->tiles;
    g->k052109.rom_mask = XM_TILES_TAM - 1u;
    g->k053247.rom = g->sprites;
    g->k053247.rom_mask = XM_SPRITES_TAM - 1u;
}

static void empezar_cpu(Xmen *g)
{
    g->irq_pend = 0;
    g->cpu.ipl = 0;
    g->irq_hasta = 0;
    m68k_reset(g);
    g->wd_armado = 0;
    g->ins_ini = g->cyc;
    g->ins_op = m68k_peek16(g, g->cpu.pc);
}

void xmen_encender(Xmen *g, const u8 *nv)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->ram2, 0, sizeof g->ram2);
    memset(g->spr, 0, sizeof g->spr);
    memset(g->pal, 0, sizeof g->pal);
    memset(g->pal_escrita, 0, sizeof g->pal_escrita);
    memset(g->exc_count, 0, sizeof g->exc_count);
    memset(g->irq_por_nivel, 0, sizeof g->irq_por_nivel);
    xmen_puertos_en_reposo(g);
    chips_a_cero(g);
    er5911_init(&g->ee, nv ? nv : g->nv_fabrica);
    g->control = 0;
    g->ee_listo_en = 0;
    g->latch_z80[0] = g->latch_z80[1] = 0;
    g->latch_68k = 0;
    xmen_sonido_encender(g);
    g->cyc = 0;
    g->jb = NULL;
    g->unmapped = 0;
    g->ult_sin_dispositivo = 0;
    g->cuadros = 0;
    g->fin_cuadro = 0;
    g->evento = 0;
    g->entradas = g->entradas_vistas = 0;
    g->wd_ini = 0;
    g->wd_reinicios = 0;
    g->reinicio_wd = 0;
    g->met_c0 = 0;
    empezar_cpu(g);
    /* MAME empieza la primera instrucción en el ciclo 34 y el núcleo cuenta 40 (el dato del manual): se ajusta para que la
     * fase con el vblank y con el reloj E sea la misma */
    g->cyc = 34;
    g->ins_ini = g->cyc;
}

void xmen_reiniciar(Xmen *g)
{
    chips_a_cero(g);
    xmen_sonido_reiniciar(g);
    er5911_reset(&g->ee);
    empezar_cpu(g);
}

void xmen_perro(Xmen *g)
{
    g->wd_ini = g->cyc;
    g->wd_armado = 1;
    if (g->al_tocar_wd) g->al_tocar_wd(g);
}

static void pedir(Xmen *g, int nivel, u64 ciclo)
{
    if (!g->k052109.irq_enable) return;
    if (!(g->irq_pend & (1u << nivel))) g->irq_ciclo[nivel] = ciclo;
    g->irq_pend |= (u8)(1u << nivel);
}

/* La línea más alta que el 68000 ya puede ver: una que llega después del punto de decisión de la instrucción espera a la
 * siguiente. Parado en STOP la ve al momento */
static void actualizar_ipl(Xmen *g)
{
    int nivel = 0;
    for (int l = 7; l >= 1; l--)
        if ((g->irq_pend >> l & 1u) && (g->cpu.stopped || g->irq_hasta >= g->irq_ciclo[l])) { nivel = l; break; }
    g->cpu.ipl = (uint8_t)nivel;
}

/* Lo que acaba de ejecutarse: su duración y hasta qué ciclo veía una IRQ */
static void anotar_instruccion(Xmen *g)
{
    if (g->entradas != g->entradas_vistas) {    /* el paso fue la entrada a una interrupción */
        g->entradas_vistas = g->entradas;
        g->irq_hasta = g->cyc;
    } else {
        /* ADDQ.L y SUBQ.L #q,An: MAME 0.289 y el manual del 68000 cuentan 8 ciclos; el núcleo, 6 */
        if ((g->ins_op & 0xF0F8) == 0x5088 && g->cyc - g->ins_ini == 6) g->cyc += 2;
        g->irq_hasta = g->ins_ini + m68k_irq_punto(g->ins_op, (u32)(g->cyc - g->ins_ini));
    }
    g->ins_ini = g->cyc;
    g->ins_op = m68k_peek16(g, g->cpu.pc);      /* de memoria y no de cpu.ir: así vale también para el código generado */
}

int xmen_despues(Xmen *g)
{
    anotar_instruccion(g);
    if (!g->evento) {
        u64 c = xmen_ciclo_de(g->cuadros, LINEA_0);
        if (g->cyc >= c) {
            pedir(g, 5, c);
            g->evento = 1;
        }
    }
    actualizar_ipl(g);
    if (xmen_oraculo_activo) xmen_oraculo_despues(g);
    if (g->wd_armado && g->cyc - g->wd_ini >= XM_CICLOS_WATCHDOG) {
        g->wd_reinicios++;
        g->reinicio_wd = 1;
        xmen_reiniciar(g);
    }
    if (g->cyc < g->fin_cuadro) return 0;
    if (xmen_oraculo_activo) {
        xmen_sonido_hasta(g, g->fin_cuadro);     /* la RAM del Z80 del oráculo es la del instante del vblank */
        xmen_oraculo_vblank(g);
    }
    xmen_sonido_hasta(g, g->cyc);     /* al acabar el fotograma, el Z80 queda al día */
    return 1;
}

/* El 68000 atiende la IRQ por autovector: espera al reloj E, que va a la décima parte del reloj. La línea se suelta al
 * atenderla (HOLD_LINE en MAME) */
void m68k_int_ack(Xmen *g, int level)
{
    u64 fin_iack = (g->cyc + 23u) / 10u * 10u;
    g->cyc = fin_iack + 35u - 44u;
    g->irq_pend &= (u8)~(1u << level);
    g->entradas++;
    g->irq_por_nivel[level & 7]++;
    if (xmen_oraculo_activo) xmen_oraculo_irq(g, level);
}

void xmen_cuadro_inicio(Xmen *g)
{
    g->fin_cuadro = xmen_ciclo_de(g->cuadros + 1, 0);
    g->evento = 0;
    if (g->cuadros > 0) {       /* cada fotograma empieza en un vblank, menos el primero (que empieza en el reset) */
        pedir(g, 3, xmen_ciclo_de(g->cuadros, 0));
        actualizar_ipl(g);
    }
}

void xmen_cuadro(Xmen *g)
{
    xmen_cuadro_inicio(g);
    m68k_run(g, xmen_despues);
    g->cuadros++;
}
