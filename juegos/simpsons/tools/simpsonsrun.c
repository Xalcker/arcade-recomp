/*
 * Lo que pone The Simpsons en su programa sin ventana (placas/comun/src/run.h). `simpsonsrun --ayuda` dice las opciones.
 *
 * Las entradas de prueba son las mismas que repite mame/entrada.lua. La EEPROM sale de fábrica (la imagen del set) o de --nvram.
 */
#include <stdio.h>
#include <string.h>

#include "run.h"
#include "simpsons_estado.h"
#include "simpsons_load.h"
#include "simpsons_oraculo.h"
#include "simpsons_placa.h"
#include "simpsons_video.h"
#ifdef SIMPSONS_CON_RECOMP
#include "simpsons_recomp.h"
#endif

/* --- Las entradas de prueba --- */

/* La de la ficha: moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332 y P1 con un control distinto cada 40
 * fotogramas, pulsado los 8 primeros */
static void ficha(Simpsons *g, long k, const RunOpciones *o)
{
    memset(g->mando, 0, sizeof g->mando);
    if (k % 40 < 8) g->mando[0] = (u8)(1u << ((unsigned)((k / 40) * 7 + o->seed) % 6u));
    if (k % 500 >= 330 && k % 500 < 333) g->mando[0] |= SI_START;
    g->monedas = k % 500 >= 300 && k % 500 < 303;
    g->prueba = 0;
}

/* Con la que se juega (G6): el jugador j va 12·j fotogramas después, mete su moneda y pulsa Start cada 600 fotogramas (300 y 330) y
 * camina a la derecha, sube y baja un poco, golpea y salta */
static void avanzar(Simpsons *g, long k, const RunOpciones *o)
{
    memset(g->mando, 0, sizeof g->mando);
    g->monedas = g->prueba = 0;
    for (int j = 0; j < o->jugadores; j++) {
        const long t = k - 12 * j, f = (k + 30 * j) % 240;
        unsigned m = f < 150 ? SI_DER : f < 180 ? SI_DER | SI_ARR : f < 210 ? SI_DER | SI_ABA : SI_IZQ;
        if (k % 10 < 4) m |= SI_B1;
        if (k % 90 < 4) m |= SI_B2;
        if (t >= 0 && t % 600 >= 330 && t % 600 < 333) m |= SI_START;
        if (t >= 0 && t % 600 >= 300 && t % 600 < 303) g->monedas |= (u8)(1u << j);
        g->mando[j] = (u8)m;
    }
}

/* El modo de prueba: su interruptor, pulsado en los fotogramas 600-609; después, abajo en los 100-103 de cada 300 y el botón 1 en los
 * 200-203 */
static void prueba(Simpsons *g, long k, const RunOpciones *o)
{
    (void)o;
    memset(g->mando, 0, sizeof g->mando);
    g->mando[0] = k % 300 >= 100 && k % 300 < 104 ? SI_ABA : k % 300 >= 200 && k % 300 < 204 ? SI_B1 : 0;
    g->monedas = 0;
    g->prueba = k >= 600 && k < 610;
}

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda, Start y un control distinto cada 40 fotogramas)", 0, ficha },
    { "--avanzar", "camina a la derecha, golpea y salta", 1, avanzar },
    { "--prueba", "el modo de prueba", 0, prueba },
};

/* --- La placa --- */

static SimpsonsVideo video;

static int cargar(Simpsons *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn)
{
    if (o->imagen ? simpsons_cargar_imagen(g, o->imagen, err, errn) : simpsons_cargar_set(g, o->carpeta, o->set, err, errn)) return 1;
    if (o->png && !g->fijo.video) g->fijo.video = &video;
    simpsons_encender(g, nvram);
    return 0;
}

static const char *comparar(const Simpsons *a, const Simpsons *b)
{
    if (memcmp(a->pal, b->pal, sizeof a->pal) || memcmp(a->pal_escrita, b->pal_escrita, sizeof a->pal_escrita)) return "paleta";
    if (memcmp(a->spr, b->spr, sizeof a->spr)) return "RAM de sprites";
    if (memcmp(a->ram3000, b->ram3000, sizeof a->ram3000)) return "RAM de 0x3000";
    if (a->banco != b->banco || a->ventana != b->ventana) return "bancos";
    if (a->firq_abierta != b->firq_abierta || a->con_dma != b->con_dma || a->fase != b->fase || a->vblank_ciclo != b->vblank_ciclo) return "FIRQ";
    if (memcmp(a->mando, b->mando, sizeof a->mando) || a->monedas != b->monedas || a->prueba != b->prueba) return "puertos";
    if (memcmp(a->k052109.ram, b->k052109.ram, sizeof a->k052109.ram) || a->k052109.romsubbank != b->k052109.romsubbank ||
        memcmp(a->k052109.bankreg, b->k052109.bankreg, sizeof a->k052109.bankreg) || a->k052109.rmrd != b->k052109.rmrd ||
        a->k052109.irq_enable != b->k052109.irq_enable)
        return "K052109";
    if (memcmp(a->k053247.regs, b->k053247.regs, sizeof a->k053247.regs) || a->k053247.objcha != b->k053247.objcha ||
        memcmp(a->k053247.objram, b->k053247.objram, sizeof a->k053247.objram))
        return "K053246 y K053247";
    if (memcmp(a->k053251.regs, b->k053251.regs, sizeof a->k053251.regs)) return "K053251";
    if (memcmp(a->ee.datos, b->ee.datos, sizeof a->ee.datos) || a->ee.estado != b->ee.estado || a->ee.cs != b->ee.cs ||
        a->ee.clk != b->ee.clk || a->ee.di != b->ee.di || a->ee.do_linea != b->ee.do_linea || a->ee_listo_en != b->ee_listo_en)
        return "EEPROM";
    if (memcmp(&a->z80, &b->z80, sizeof a->z80) || memcmp(a->zram, b->zram, sizeof a->zram) || a->zbanco != b->zbanco || a->zreloj != b->zreloj)
        return "Z80";
    if (memcmp(a->k53260, b->k53260, sizeof a->k53260) || memcmp(&a->opm, &b->opm, sizeof a->opm) || memcmp(&a->k260, &b->k260, sizeof a->k260))
        return "chips de sonido";
    if (a->aud_n != b->aud_n || memcmp(a->aud_anillo, b->aud_anillo, sizeof a->aud_anillo)) return "audio";
    return NULL;
}

static const uint8_t *dibujar(Simpsons *g, long k)
{
    static u8 rgb[SI_ANCHO * SI_ALTO * 3];
    (void)k;
    if (!g->fijo.video) return NULL;
    simpsons_video_imagen(g->fijo.video, rgb);
    return rgb;
}

static void medir_irq(Simpsons *g) { g->plan.fijo.al_atender = run_vector; }
static uint8_t *nvram(Simpsons *g) { return g->ee.datos; }

static const RunRegion REGIONES[] = {
    RUN_REGION("audiocpu", zrom), RUN_REGION("k052109", tiles), RUN_REGION("k053246", sprites), RUN_REGION("k053260", pcm),
};

static void resumen(const Simpsons *g, const char *set)
{
    printf("%s: IRQ atendidas: %lu; FIRQ: %lu; reinicios del perro guardián: %lu\n", set, (unsigned long)g->plan.atendidas[KON_LA_IRQ],
           (unsigned long)g->plan.atendidas[KON_LA_FIRQ], (unsigned long)g->plan.reinicios);
}

const RunPlaca run_placa = {
    .sets = &simpsons_roms,
#ifdef SIMPSONS_CON_RECOMP
    .set_recomp = SIMPSONS_SET_RECOMP, .cuadro_nativo = plan_cuadro_nativo,
#endif
    .frames = 1500, .ram_base = SI_RAM_BASE,
    .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS),
    .cargar = cargar, .comparar = comparar, .oraculo = simpsons_oraculo_abrir,
    .estado = simpsons_estado, .audio = ks_audio, .dibujar = dibujar, .medir_irq = medir_irq, .resumen = resumen,
    .nvram = nvram, .nvram_tam = SI_NV_TAM, .regiones = REGIONES, .n_regiones = ROM_N(REGIONES),
};
