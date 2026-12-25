/*
 * Lo que pone Snow Bros en su programa sin ventana (placas/comun/src/run.h). `snowbrosrun --ayuda` dice las opciones.
 *
 * Las entradas de prueba son las mismas que repite mame/entrada.lua: la de la ficha y, con MAME_ENTRADA=avanzar, --avanzar. Los
 * ciclos de --medir-irq y --medir-watchdog se comparan con los de mame/medir_tiempos.lua (G2.2).
 */
#include <stdio.h>
#include <string.h>

#include "run.h"
#include "snowbros_estado.h"
#include "snowbros_load.h"
#include "snowbros_oraculo.h"
#include "snowbros_placa.h"
#include "snowbros_sonido.h"
#include "snowbros_video.h"
#ifdef SNOWBROS_CON_RECOMP
#include "snowbros_recomp.h"
#endif

/* La de la ficha: moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332 y P1 con un mando distinto cada 40
 * fotogramas, pulsado los 8 primeros (bits 0-6: arriba, abajo, izquierda, derecha, B1, B2 y B3; el valor 7 no pulsa nada) */
static void ficha(Snowbros *g, long k, const RunOpciones *o)
{
    u8 monedas = (u8)((k % 500 >= 300 && k % 500 < 303) ? 1 : 0);
    u8 start = (u8)((k % 500 >= 330 && k % 500 < 333) ? 1 : 0);
    unsigned b = (unsigned)((k / 40) * 7 + o->seed) % 8u;
    u8 p1 = (u8)((k % 40 < 8 && b < 7) ? 1u << b : 0);
    snowbros_entradas(g, p1, 0, monedas, start);
}

/* Con la que se juega de verdad (G6): cada jugador mete su moneda y su Start y camina 90 fotogramas a cada lado, salta cada 48 y
 * dispara 4 de cada 8. Los desfases hacen que los dos jugadores no vayan juntos */
static void avanzar(Snowbros *g, long k, const RunOpciones *o)
{
    u8 mando[2] = {0, 0}, monedas = 0, start = 0;
    for (int j = 0; j < o->jugadores; j++) {
        long f = k % 500, h = k + (long)o->seed * 17 + j * 53;
        if (f >= 300 + 12 * j && f < 303 + 12 * j) monedas |= (u8)(1u << j);
        if (f >= 330 + 12 * j && f < 333 + 12 * j) start |= (u8)(1u << j);
        mando[j] = (u8)((h / 90) % 2 ? 0x04 : 0x08);            /* izquierda o derecha */
        if (h % 48 < 6) mando[j] |= 0x20;                       /* B2: saltar */
        if (h % 8 < 4) mando[j] |= 0x10;                        /* B1: disparar */
    }
    snowbros_entradas(g, mando[0], mando[1], monedas, start);
}

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda, Start y un mando distinto cada 40 fotogramas)", 0, ficha },
    { "--avanzar", "camina de un lado al otro, salta y dispara", 1, avanzar },
};

static long dsw1 = -1, dsw2 = -1;
static const RunOpcion OPCIONES[] = {
    { "--dsw1", RUN_HEX, &dsw1, 0, "HEX", "los interruptores DSW1, en vez de los de fábrica" },
    { "--dsw2", RUN_HEX, &dsw2, 0, "HEX", "los interruptores DSW2 (BF: invulnerable)" },
};

static int cargar(Snowbros *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn)
{
    (void)nvram;
    if (o->imagen ? snowbros_cargar_imagen(g, o->imagen, err, errn) : snowbros_cargar_set(g, o->carpeta, o->set, err, errn))
        return 1;
    if (dsw1 >= 0) g->dip_a = (u8)dsw1;
    if (dsw2 >= 0) g->dip_b = (u8)dsw2;
    snowbros_encender(g);
    return 0;
}

static const char *comparar(const Snowbros *a, const Snowbros *b)
{
    if (memcmp(a->pal, b->pal, sizeof a->pal) || memcmp(a->pal_escrita, b->pal_escrita, sizeof a->pal_escrita)) return "paleta";
    if (memcmp(a->spr, b->spr, sizeof a->spr)) return "sprites";
    if (memcmp(a->zram, b->zram, sizeof a->zram) || a->zt != b->zt || a->z80.pc != b->z80.pc || a->z80.sp != b->z80.sp ||
        a->z80.a != b->z80.a || a->z80.f != b->z80.f || a->z80.nmi != b->z80.nmi || a->z80.iff1 != b->z80.iff1)
        return "Z80";
    if (memcmp(a->opl_reg, b->opl_reg, sizeof a->opl_reg) || a->opl.estado != b->opl.estado || a->opl.t1 != b->opl.t1)
        return "YM3812";
    if (a->ym_n != b->ym_n || a->aud_n != b->aud_n || a->ym.env_cont != b->ym.env_cont ||
        memcmp(a->salida, b->salida, sizeof a->salida))
        return "audio";
    if (a->latch_z80 != b->latch_z80 || a->latch_68k != b->latch_68k || a->latch_pendiente != b->latch_pendiente || a->volteo != b->volteo)
        return "latch o volteo";
    if (a->irq_pend != b->irq_pend || a->irq_hasta != b->irq_hasta || a->ins_ini != b->ins_ini) return "IRQ";
    if (a->entradas != b->entradas) return "entradas a la IRQ";
    if (a->wd_ini != b->wd_ini || a->wd_armado != b->wd_armado || a->wd_reinicios != b->wd_reinicios) return "perro guardián";
    return NULL;
}

static int jugadores(const char *set) { (void)set; return 2; }

static const uint8_t *dibujar(Snowbros *g, long k)
{
    static u8 rgb[SB_ANCHO * SB_ALTO * 3];
    (void)k;
    snowbros_video_dibujar(g, rgb);
    return rgb;
}

static void medir_irq(Snowbros *g) { g->al_leer_vector = run_vector; }
static void medir_watchdog(Snowbros *g) { g->al_tocar_wd = run_watchdog; }

static void resumen(const Snowbros *g, const char *set)
{
    printf("%s: irq nivel 4 %lu, nivel 3 %lu, nivel 2 %lu; reinicios_watchdog=%lu\n", set, (unsigned long)g->irq_por_nivel[4],
           (unsigned long)g->irq_por_nivel[3], (unsigned long)g->irq_por_nivel[2], (unsigned long)g->wd_reinicios);
}

const RunPlaca run_placa = {
    .roms = &snowbros_roms,
#ifdef SNOWBROS_CON_RECOMP
    .set_recomp = SNOWBROS_SET_RECOMP, .cuadro_nativo = snowbros_cuadro_nativo,
#endif
    .con_roms = "SNOWBROS_ROMS",
    .frames = 600, .ram_base = SB_RAM_BASE, .irqs = 1u << 4 | 1u << 3 | 1u << 2,
    .ancho = SB_ANCHO, .alto = SB_ALTO, .audio_hz = (int)SB_AUD_HZ,
    .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS),
    .cargar = cargar, .cuadro = snowbros_cuadro, .comparar = comparar, .jugadores = jugadores, .oraculo = snowbros_oraculo_abrir,
    .estado = snowbros_estado, .audio = snowbros_sonido_audio, .dibujar = dibujar, .medir_irq = medir_irq, .resumen = resumen,
    .medir_watchdog = medir_watchdog, .inicio = snowbros_cuadro_inicio, .despues = snowbros_despues,
    .opciones = OPCIONES, .n_opciones = ROM_N(OPCIONES),
};
