/*
 * Control de la placa de Snow Bros (ver snowbros_placa.h). Los tiempos del 68000 siguen lo que se aprendió con CPS1
 * (docs/ALTA-JUEGO.md, «G2 en la práctica»): la IRQ por autovector espera al reloj E, se decide antes de terminar la
 * instrucción (nucleos/m68k_irq) y ADDQ.L/SUBQ.L #,An duran 8 ciclos.
 */
#include <string.h>

#include "m68k_irq.h"
#include "snowbros_oraculo.h"
#include "snowbros_placa.h"
#include "snowbros_sonido.h"

/* Las dos IRQ que se piden a mitad del cuadro, en la línea contada desde el vblank; la de nivel 2 se pide al empezarlo */
static const struct { u32 n; int nivel; } eventos[2] = {
    { 54, 4 },      /* línea 32 */
    { 150, 3 },     /* línea 128 */
};

void snowbros_encender(Snowbros *g)
{
    memset(g->ram, 0, sizeof g->ram);
    memset(g->pal, 0, sizeof g->pal);
    memset(g->pal_escrita, 0, sizeof g->pal_escrita);
    memset(g->spr, 0, sizeof g->spr);
    memset(g->spr_vblank, 0, sizeof g->spr_vblank);
    memset(g->exc_count, 0, sizeof g->exc_count);
    memset(g->irq_por_nivel, 0, sizeof g->irq_por_nivel);
    g->p1 = g->p2 = g->monedas = g->start = g->tilt = 0;
    snowbros_sonido_encender(g);
    g->volteo = 0x80;           /* sin voltear: el juego escribe 0x8000 al arrancar */
    g->cyc = 0;
    g->jb = NULL;
    g->unmapped = 0;
    g->ult_sin_dispositivo = 0;
    g->cuadros = 0;
    g->fin_cuadro = 0;
    g->evento = 0;
    g->irq_pend = 0;
    g->irq_hasta = 0;
    g->entradas = g->entradas_vistas = 0;
    g->wd_ini = 0;
    g->wd_armado = 0;
    g->wd_reinicios = 0;
    g->reinicio_wd = 0;
    g->met_c0 = 0;
    m68k_reset(g);
    /* MAME empieza la primera instrucción en el ciclo 34 y el núcleo cuenta 40 (el dato del manual): se ajusta para que la
     * fase con el vblank y con el reloj E sea la misma */
    g->cyc = 34;
    g->ins_ini = g->cyc;
    g->ins_op = m68k_peek16(g, g->cpu.pc);
}

void snowbros_entradas(Snowbros *g, u8 p1, u8 p2, u8 monedas, u8 start)
{
    g->p1 = p1;
    g->p2 = p2;
    g->monedas = monedas;
    g->start = start;
}

/* El perro guardián reinicia la máquina si nadie lo toca en 3 s (en una partida normal se toca cada cuadro). Como en MAME,
 * no cuenta hasta el primer toque (medido: parado sin tocarlo, no reinicia) */
void snowbros_reiniciar(Snowbros *g)
{
    snowbros_sonido_reiniciar(g);
    g->irq_pend = 0;
    g->cpu.ipl = 0;
    m68k_reset(g);
    g->wd_armado = 0;
    g->ins_ini = g->cyc;
    g->ins_op = m68k_peek16(g, g->cpu.pc);
    g->irq_hasta = 0;
}

static void reinicio_del_perro(Snowbros *g)
{
    g->wd_reinicios++;
    snowbros_reiniciar(g);
    g->reinicio_wd = 1;
}

void snowbros_perro(Snowbros *g)
{
    g->wd_ini = g->cyc;
    g->wd_armado = 1;
    if (g->al_tocar_wd) g->al_tocar_wd(g);
}

void snowbros_irq_reconocer(Snowbros *g, int nivel)
{
    g->irq_pend &= (u8)~(1u << nivel);
}

static void pedir(Snowbros *g, int nivel, u64 ciclo)
{
    if (!(g->irq_pend & (1u << nivel))) g->irq_ciclo[nivel] = ciclo;
    g->irq_pend |= (u8)(1u << nivel);
}

/* La línea más alta que el 68000 ya puede ver: una que llega después del punto de decisión de la instrucción espera a la
 * siguiente. Parado en STOP la ve al momento */
static void actualizar_ipl(Snowbros *g)
{
    int nivel = 0;
    for (int l = 4; l >= 2; l--)
        if ((g->irq_pend >> l & 1u) && (g->cpu.stopped || g->irq_hasta >= g->irq_ciclo[l])) { nivel = l; break; }
    g->cpu.ipl = (uint8_t)nivel;
}

/* Lo que acaba de ejecutarse: su duración y hasta qué ciclo veía una IRQ */
static void anotar_instruccion(Snowbros *g)
{
    if (g->entradas != g->entradas_vistas) {    /* el paso fue la entrada a una interrupción */
        g->entradas_vistas = g->entradas;
        g->irq_hasta = g->cyc;
    } else {
        /* ADDQ.L y SUBQ.L #q,An: MAME 0.289 y el manual del 68000 cuentan 8 ciclos; el núcleo, 6 (lo que dan las
         * SingleStepTests). Se suman los 2 que faltan */
        if ((g->ins_op & 0xF0F8) == 0x5088 && g->cyc - g->ins_ini == 6) g->cyc += 2;
        g->irq_hasta = g->ins_ini + m68k_irq_punto(g->ins_op, (u32)(g->cyc - g->ins_ini));
    }
    g->ins_ini = g->cyc;
    g->ins_op = m68k_peek16(g, g->cpu.pc);      /* de memoria y no de cpu.ir: así vale también para el código generado */
}

int snowbros_despues(Snowbros *g)
{
    anotar_instruccion(g);
    while (g->evento < 2) {
        u64 c = snowbros_ciclo_de(g->cuadros, eventos[g->evento].n);
        if (g->cyc < c) break;
        pedir(g, eventos[g->evento].nivel, c);
        g->evento++;
    }
    actualizar_ipl(g);
    if (snowbros_oraculo_activo) snowbros_oraculo_despues(g);
    if (g->cyc >= g->fin_cuadro) snowbros_sonido_hasta(g, g->cyc);
    if (g->wd_armado && g->cyc - g->wd_ini >= SB_CICLOS_WATCHDOG) reinicio_del_perro(g);
    return g->cyc >= g->fin_cuadro;
}

/* El 68000 atiende la IRQ por autovector: espera al reloj E, que va a la décima parte del reloj */
void m68k_int_ack(Snowbros *g, int level)
{
    u64 fin_iack = (g->cyc + 23u) / 10u * 10u;
    g->cyc = fin_iack + 35u - 44u;
    g->entradas++;
    g->irq_por_nivel[level & 7]++;
    if (snowbros_oraculo_activo) snowbros_oraculo_irq(g, level);
}

void snowbros_cuadro_inicio(Snowbros *g)
{
    g->fin_cuadro = snowbros_ciclo_de(g->cuadros + 1, 0);
    g->evento = 0;
    memcpy(g->spr_vblank, g->spr, sizeof g->spr);      /* el Pandora dibuja al empezar el vblank */
    if (g->cuadros > 0) {       /* cada fotograma empieza en un vblank, menos el primero (que empieza en el reset) */
        pedir(g, 2, snowbros_ciclo_de(g->cuadros, 0));
        actualizar_ipl(g);
    }
}

void snowbros_cuadro(Snowbros *g)
{
    snowbros_cuadro_inicio(g);
    m68k_run(g, snowbros_despues);
    g->cuadros++;
}
