/*
 * Lo que pone CPS1 en el programa sin ventana de sus juegos (sf2run, sf2cerun...; placas/comun/src/run.h). Cada juego lo compila
 * con su tabla de sets. `<id>run --ayuda` dice las opciones.
 *
 * Las entradas de prueba están repetidas en mame/entrada.lua, que usan todos los guiones de MAME (MAME_ENTRADA=ficha, pelear o
 * avanzar).
 *
 * --estado-guardar no completa el audio del último fotograma, que sale en la corrida que cargue: el WAV de antes más el de
 * después es el de una corrida entera.
 */
#include <stdio.h>
#include <string.h>

#include "cps1_es.h"
#include "cps1_estado.h"
#include "cps1_load.h"
#include "cps1_oraculo.h"
#include "cps1_placa.h"
#include "cps1_qsound.h"
#include "cps1_sonido.h"
#include "cps1_video.h"
#include "run.h"
#ifdef CPS1_CON_RECOMP
#include "cps1_recomp.h"
#endif

/* --- Las entradas de prueba, por fotograma de MAME --- */

typedef void Regla(Cps1 *g, long k, const RunOpciones *o);

/* La de la ficha: moneda 1 en los fotogramas 100-102 de cada 500, Start 1 en los 130-132 y P1 con una dirección o un botón
 * distinto cada 40 fotogramas, pulsado 8 */
static void ficha(Cps1 *g, long k, const RunOpciones *o)
{
    static const u16 TECLAS[10] = { CPS1_DER, CPS1_IZQ, CPS1_ABA, CPS1_ARR, CPS1_B1, CPS1_B2, CPS1_B3, CPS1_B4, CPS1_B5,
                                    CPS1_B6 };
    cps1_pulsar_monedas(g, 1, k % 500 >= 100 && k % 500 < 103);
    cps1_pulsar(g, 0, CPS1_START, k % 500 >= 130 && k % 500 < 133);
    cps1_pulsar(g, 0, 0x3FF, 0);
    if (k % 40 < 8) cps1_pulsar(g, 0, TECLAS[((unsigned)(k / 40) * 7u + o->seed) % 10u], 1);
}

/* Con la que se juega de verdad (G6). Cada ciclo de 500 fotogramas, cada jugador mete su moneda y pulsa Start (así entra y
 * continúa) y, por si está eligiendo luchador, mueve el cursor un lugar (P1 queda en E. Honda en los SF2 y en Chun-Li en sfzch);
 * el resto del tiempo pulsa golpes sin parar (P1 solo el puñetazo flojo, con el que E. Honda suelta su ráfaga; P2 va pasando por
 * los seis botones), se acerca y se aleja, y salta de vez en cuando. Cada jugador va diez fotogramas detrás del anterior, y el 3 y el
 * 4 hacen lo que el 2 */
static void pelear(Cps1 *g, long k, const RunOpciones *o)
{
    static const u16 GOLPES[9] = { CPS1_B1, CPS1_B1, CPS1_B2, CPS1_B1, CPS1_B3, CPS1_B4, CPS1_B1, CPS1_B5, CPS1_B6 };
    long c = k % 500;
    cps1_pulsar_monedas(g, (u8)((1u << o->jugadores) - 1u), c >= 100 && c < 103);
    for (int j = 0; j < o->jugadores; j++) {
        long f = k + 41L * j + 7L * ((long)o->seed - 1), s = c - 10L * j;
        u16 m = 0;
        if (s >= 130 && s < 133) m |= CPS1_START;
        if (c >= 150 && c < 290) {       /* la selección aparece de 70 a 100 fotogramas después de Start */
            if (c >= 240 && c < 243) m |= j ? CPS1_IZQ : CPS1_DER;
        } else {
            if (f % 4 < 2) m |= j ? GOLPES[f / 300 % 9] : CPS1_B1;
            if (c < 133 || c >= 360) {
                if (f % 120 < 30) m |= j ? CPS1_IZQ : CPS1_DER;
                if (f % 600 < 8) m |= CPS1_ARR;
            }
        }
        cps1_pulsar(g, j, 0x7FF, 0);
        cps1_pulsar(g, j, m, 1);
    }
}

/* Con la que se juega un juego de caminar y pegar (G6). Cada jugador repite tramos de 200 fotogramas: camina a la derecha, pega,
 * se vuelve a la izquierda y pega (golpear frena, así que caminar y pegar no se mezclan), sube o baja para alcanzar a los
 * enemigos y salta de vez en cuando. Moneda cada 250 fotogramas y Start cada 60 (además del 120-132 de cada 500): así toma el
 * «continue» antes de que se agote la cuenta atrás, que los golpes aceleran. Cada jugador va 137 fotogramas desfasado */
static void avanzar(Cps1 *g, long k, const RunOpciones *o)
{
    cps1_pulsar_monedas(g, (u8)((1u << o->jugadores) - 1u), k % 250 >= 100 && k % 250 < 103);
    for (int j = 0; j < o->jugadores; j++) {
        const long f = k + 137L * j + 97L * ((long)o->seed - 1), c = k % 500, t = f % 200, v = f / 200 % 4;
        u16 m = 0;
        if ((c >= 120 && c < 133) || (k + 30L * j) % 60 < 3) m |= CPS1_START;
        if (t < 90) m |= CPS1_DER;
        else if (t >= 150 && t < 170) m |= CPS1_IZQ;
        else if (f % 8 < 3) m |= CPS1_B1;
        if (t < 30 && v < 2) m |= v ? CPS1_ARR : CPS1_ABA;
        if (f % 900 >= 450 && f % 900 < 453) m |= CPS1_B2;
        cps1_pulsar(g, j, 0x7FF, 0);
        cps1_pulsar(g, j, m, 1);
    }
}

/* MAME pone la entrada al terminar un fotograma y se ve desde el vblank siguiente: el cuadro k, que empieza en ese vblank, lleva
 * la del fotograma k - 1 */
static void poner(Regla *regla, Cps1 *g, long k, const RunOpciones *o) { if (k > 0) regla(g, k - 1, o); }

static void poner_ficha(Cps1 *g, long k, const RunOpciones *o) { poner(ficha, g, k, o); }
static void poner_pelear(Cps1 *g, long k, const RunOpciones *o) { poner(pelear, g, k, o); }
static void poner_avanzar(Cps1 *g, long k, const RunOpciones *o) { poner(avanzar, g, k, o); }

static const RunEntrada ENTRADAS[] = {
    { NULL, "la de la ficha (moneda, Start y un botón o una dirección cada 40 fotogramas)", 0, poner_ficha },
    { "--pelear", "pelea de verdad", 1, poner_pelear },
    { "--avanzar", "camina y pega", 1, poner_avanzar },
};

/* --- La placa --- */

static const char *revisar(const RunOpciones *o)
{
    return o->wav && o->imagen ? "--wav necesita el sonido de un set: no va con --imagen" : NULL;
}

static int cargar(Cps1 *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn)
{
    if (o->imagen) {
        if (cps1_cargar_imagen(g, o->imagen, err, errn)) return 1;
        g->placa = &cps1_perfil(&cps1_juego, cps1_juego.roms->id)->es;       /* la E/S y el reloj del set padre */
        g->maquina = cps1_juego.roms->sets[0].maquina;
    } else if (cps1_cargar_set(g, &cps1_juego, o->carpeta, o->set, err, errn)) return 1;
    cps1_encender(g);
    u8 *ee = cps1_qsound_eeprom(g);
    if (nvram && !ee) {
        snprintf(err, errn, "ese set no tiene EEPROM");
        return 1;
    }
    if (nvram) memcpy(ee, nvram, CPS1_QS_NV_TAM);
    return 0;
}

static const char *comparar(const Cps1 *a, const Cps1 *b)
{
    if (memcmp(a->vram, b->vram, sizeof a->vram)) return "RAM de vídeo";
    if (a->ext && memcmp(a->ext, b->ext, CPS1_EXT_TAM + CPS1_EXT2_TAM)) return "RAM extra";
    if (memcmp(a->cps_a, b->cps_a, sizeof a->cps_a) || memcmp(a->cps_b, b->cps_b, sizeof a->cps_b))
        return "registros CPS-A o CPS-B";
    if (memcmp(a->latch, b->latch, sizeof a->latch) || a->ctl_monedas != b->ctl_monedas) return "latches de sonido o monedas";
    if (a->son && b->son) {
        const Cps1Sonido *x = a->son, *y = b->son;
        if (x->zreloj != y->zreloj || x->z80.pc != y->z80.pc || x->z80.sp != y->z80.sp || x->ym_n != y->ym_n ||
            x->oki_n != y->oki_n || x->aud_n != y->aud_n || memcmp(x->zram, y->zram, sizeof x->zram) ||
            memcmp(x->salida, y->salida, sizeof x->salida))
            return "sonido";
    }
    if (a->qs && b->qs) {
        const Cps1QSound *x = a->qs, *y = b->qs;
        if (memcmp(x->ram, y->ram, sizeof x->ram)) return "RAM común con el Z80";
        if (memcmp(x->ee.datos, y->ee.datos, sizeof x->ee.datos) || a->ctl_extra != b->ctl_extra) return "EEPROM o monedas 3 y 4";
        if (x->z.hasta != y->z.hasta || x->z.cpu.pc != y->z.cpu.pc || x->z.cpu.sp != y->z.cpu.sp || x->muestras != y->muestras ||
            x->aud_n != y->aud_n || memcmp(x->salida, y->salida, sizeof x->salida))
            return "sonido";
    }
    return NULL;
}

static int volcar(Cps1 *g, const char *ruta, const char *set, uint64_t maximo)
{
    return cps1_oraculo_abrir(g, ruta, cps1_juego.roms->id, set, maximo);
}

static Cps1Imagen *imagen;

static int video(Cps1 *g, const RunOpciones *o, char *err, size_t errn)
{
    (void)o;
    cps1_imagen_liberar(imagen);        /* --comprobar --todos llega aquí una vez por set */
    imagen = cps1_imagen_crear(g);
    if (!imagen) snprintf(err, errn, "sin memoria para la imagen");
    return !imagen;
}

static const uint8_t *dibujar(Cps1 *g, long k)
{
    (void)k;
    cps1_video_dibujar(g, imagen);
    return imagen->rgb;
}

/* El sonido va un cuadro por detrás: se completa el último antes de cerrar el volcado y el WAV */
static void terminar(Cps1 *g) { cps1_sonido_hasta(g, plan_ciclo(&g->plan, g->cuadros, 0)); }

static void resumen(const Cps1 *g, const char *set)
{
    printf("%s: IRQ de vblank: %u, atendidas: %u\n", set, (unsigned)g->plan.pedidas[2], (unsigned)g->plan.atendidas[2]);
}

const RunPlaca run_placa = {
    .sets = &cps1_roms,
#ifdef CPS1_CON_RECOMP
    .set_recomp = CPS1_SET_RECOMP, .cuadro_nativo = plan_cuadro_nativo,
#endif
    .frames = 600, .ram_base = CPS1_RAM_BASE,
    .entradas = ENTRADAS, .n_entradas = ROM_N(ENTRADAS),
    .cargar = cargar, .comparar = comparar, .oraculo = volcar,
    .estado = cps1_estado, .audio = cps1_sonido_audio, .dibujar = dibujar, .resumen = resumen,
    .revisar = revisar, .video = video, .terminar = terminar, .interruptor = cps1_interruptor,
    .nvram = cps1_qsound_eeprom, .nvram_tam = CPS1_QS_NV_TAM,
};
