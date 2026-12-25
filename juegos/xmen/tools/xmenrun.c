/*
 * Lo que pone X-Men en su programa sin ventana (placas/comun/src/run.h). `xmenrun --ayuda` dice las opciones.
 *
 * Las entradas de prueba son las mismas que repite mame/entrada.lua: la de la ficha, --avanzar (MAME_ENTRADA=avanzar y
 * MAME_JUGADORES) y --prueba (MAME_PRUEBA=1). Los ciclos de --medir-irq y --medir-watchdog se comparan con los de
 * mame/medir_tiempos.lua (G2.2). La EEPROM sale de fábrica (la imagen del set) o de --nvram.
 */
#include <stdio.h>
#include <string.h>

#include "run.h"
#include "xmen_estado.h"
#include "xmen_load.h"
#include "xmen_oraculo.h"
#include "xmen_placa.h"
#include "xmen_video.h"
#ifdef XMEN_CON_RECOMP
#include "xmen_recomp.h"
#endif

/* --- Las entradas de prueba. Los puertos son activos bajos --- */

/* La de la ficha: moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332 y P1 con un mando distinto cada 40
 * fotogramas, pulsado los 8 primeros (bits 0-6: arriba, abajo, izquierda, derecha, B1, B2 y B3; el valor 7 no pulsa nada) */
static void ficha(Xmen *g, long k, const RunOpciones *o)
{
    int moneda = k % 500 >= 300 && k % 500 < 303;
    int start = k % 500 >= 330 && k % 500 < 333;
    unsigned b = (unsigned)((k / 40) * 7 + o->seed) % 8u;
    u16 p1 = (u16)((k % 40 < 8 && b < 7) ? 1u << b : 0);
    xmen_puertos_en_reposo(g);
    g->p1p3 = (u16)(0xFFFFu & ~(p1 | (moneda ? 0x80u : 0)));
    if (start) g->eeprom_puerto = (u16)(0xFFFFu & ~0x100u);
}

/* Con la que se pasa el nivel (G6): el jugador j va 12·j fotogramas después, mete su moneda y su Start cada 600 fotogramas (300 y
 * 330) y camina hacia la derecha, sube y baja un poco, golpea y salta */
static void avanzar(Xmen *g, long k, const RunOpciones *o)
{
    u16 p1p3 = 0, p2p4 = 0, start = 0;
    for (int j = 0; j < o->jugadores; j++) {
        const long t = k - 12 * j, f = (k + 30 * j) % 240;
        const unsigned dir = f < 150 ? 0x08u : f < 180 ? 0x09u : f < 210 ? 0x0Au : 0x04u;
        const unsigned moneda = t >= 0 && t % 600 >= 300 && t % 600 < 303 ? 0x80u : 0u;
        const unsigned m = dir | (k % 10 < 4 ? 0x10u : 0u) | (k % 90 < 4 ? 0x20u : 0u) | (k % 137 < 4 ? 0x40u : 0u) | moneda;
        const u16 bits = (u16)(m << (j >= 2 ? 8 : 0));
        if (j & 1) p2p4 |= bits;
        else p1p3 |= bits;
        if (t >= 0 && t % 600 >= 330 && t % 600 < 333) start |= (u16)(0x100u << j);
    }
    xmen_puertos_en_reposo(g);
    g->p1p3 = (u16)~p1p3;
    g->p2p4 = (u16)~p2p4;
    g->eeprom_puerto = (u16)(0xFFFFu & ~start);
}

/* El menú de prueba, con su interruptor puesto: derecha en los fotogramas 100-103 de cada 300 y B1 en los 200-203 */
static void prueba(Xmen *g, long k, const RunOpciones *o)
{
    (void)o;
    const unsigned p1 = k % 300 >= 100 && k % 300 < 104 ? 0x08 : k % 300 >= 200 && k % 300 < 204 ? 0x10 : 0;
    xmen_puertos_en_reposo(g);
    g->p1p3 = (u16)(0xFFFFu & ~p1);
    g->eeprom_puerto = (u16)(0xFFFFu & ~0x4000u);
}

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda, Start y un mando distinto cada 40 fotogramas)", 0, ficha },
    { "--avanzar", "camina a la derecha, golpea y salta", 1, avanzar },
    { "--prueba", "el menú de prueba", 0, prueba },
};

/* --- La placa --- */

static int cargar(Xmen *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn)
{
    if (o->imagen ? xmen_cargar_imagen(g, o->imagen, err, errn) : xmen_cargar_set(g, o->carpeta, o->set, err, errn)) return 1;
    xmen_encender(g, nvram);
    return 0;
}

static const char *comparar(const Xmen *a, const Xmen *b)
{
    if (memcmp(a->ram2, b->ram2, sizeof a->ram2)) return "RAM de 0x101000";
    if (memcmp(a->pal, b->pal, sizeof a->pal) || memcmp(a->pal_escrita, b->pal_escrita, sizeof a->pal_escrita))
        return "paleta";
    if (memcmp(a->spr, b->spr, sizeof a->spr)) return "RAM de sprites";
    if (memcmp(a->k052109.ram, b->k052109.ram, sizeof a->k052109.ram) || a->k052109.romsubbank != b->k052109.romsubbank ||
        memcmp(a->k052109.bankreg, b->k052109.bankreg, sizeof a->k052109.bankreg) || a->k052109.rmrd != b->k052109.rmrd ||
        a->k052109.irq_enable != b->k052109.irq_enable)
        return "K052109";
    if (memcmp(a->k053247.regs, b->k053247.regs, sizeof a->k053247.regs) || a->k053247.objcha != b->k053247.objcha ||
        memcmp(a->k053251.regs, b->k053251.regs, sizeof a->k053251.regs))
        return "K053246 o K053251";
    if (memcmp(a->ee.datos, b->ee.datos, sizeof a->ee.datos) || a->ee.estado != b->ee.estado || a->ee.cs != b->ee.cs ||
        a->ee.clk != b->ee.clk || a->ee.di != b->ee.di || a->ee.do_linea != b->ee.do_linea || a->ee_listo_en != b->ee_listo_en)
        return "EEPROM";
    if (a->p1p3 != b->p1p3 || a->p2p4 != b->p2p4 || a->eeprom_puerto != b->eeprom_puerto || a->control != b->control)
        return "puertos o control";
    if (memcmp(&a->son, &b->son, sizeof a->son)) return "sonido";
    if (a->irq_pend != b->irq_pend || a->irq_hasta != b->irq_hasta || a->ins_ini != b->ins_ini || a->evento != b->evento)
        return "IRQ";
    if (a->entradas != b->entradas) return "entradas a la IRQ";
    if (a->wd_ini != b->wd_ini || a->wd_armado != b->wd_armado || a->wd_reinicios != b->wd_reinicios) return "perro guardián";
    return NULL;
}

static int jugadores(const char *set) { (void)set; return 4; }      /* en los sets de dos, los otros dos no llegan al juego */

static const uint8_t *dibujar(Xmen *g, long k)
{
    static u8 rgb[XM_ANCHO * XM_ALTO * 3];
    (void)k;
    xmen_video_dibujar(g, rgb);
    return rgb;
}

static void medir_irq(Xmen *g) { g->al_leer_vector = run_vector; }
static void medir_watchdog(Xmen *g) { g->al_tocar_wd = run_watchdog; }
static uint8_t *nvram(Xmen *g) { return g->ee.datos; }

static void resumen(const Xmen *g, const char *set)
{
    printf("%s: IRQ: nivel 3 %lu, nivel 5 %lu; reinicios del perro guardián: %lu;\n", set, (unsigned long)g->irq_por_nivel[3],
           (unsigned long)g->irq_por_nivel[5], (unsigned long)g->wd_reinicios);
}

const RunPlaca run_placa = {
    .roms = &xmen_roms,
#ifdef XMEN_CON_RECOMP
    .set_recomp = XMEN_SET_RECOMP, .cuadro_nativo = xmen_cuadro_nativo,
#endif
    .con_roms = "XMEN_ROMS",
    .frames = 1500, .ram_base = XM_RAM_BASE, .irqs = 1u << 3 | 1u << 5,
    .ancho = XM_ANCHO, .alto = XM_ALTO, .audio_hz = (int)XM_AUD_HZ,
    .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS),
    .cargar = cargar, .cuadro = xmen_cuadro, .comparar = comparar, .jugadores = jugadores, .oraculo = xmen_oraculo_abrir,
    .estado = xmen_estado, .audio = xmen_sonido_audio, .dibujar = dibujar, .medir_irq = medir_irq, .resumen = resumen,
    .medir_watchdog = medir_watchdog, .inicio = xmen_cuadro_inicio, .despues = xmen_despues,
    .nvram = nvram, .nvram_tam = XM_NV_TAM,
};
