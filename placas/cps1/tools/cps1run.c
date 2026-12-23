/*
 * Corre un juego de CPS1 sin ventana, con el intérprete (G2), y escribe el volcado por cuadro del oráculo. Cada juego lo
 * compila con su tabla de sets (sf2run, sf2cerun...). Mismo papel que tmnt2run en TMNT2.
 *
 *   <juego>run CARPETA [--set NOMBRE] [--mode interp] [--frames N] [--seed S] [--sin-entrada]
 *                      [--dump-frames ARCHIVO] [--dump-samples N] [--binarios CARPETA] [--medir-irq ARCHIVO]
 *
 * CARPETA es la del set padre; los clones, en CARPETA/<clon>/. La entrada de prueba es la de la ficha (la misma de
 * mame/volcado_cuadros.lua): moneda 1 en los fotogramas 100-102 de cada 500, Start 1 en los 130-132 y P1 con una dirección o
 * un botón distinto cada 40 fotogramas, pulsado 8. --seed S cambia la secuencia de P1 (la de la ficha, la que se compara con
 * MAME, es la semilla 1, la de por defecto). --frames son fotogramas de vídeo; --dump-samples, entradas a la IRQ.
 *
 * --binarios CARPETA escribe además la RAM y la RAM de vídeo enteras de cada muestra (el MAME_BINARIOS=1 de
 * volcado_cuadros.lua), para ver qué bytes se separan de MAME. --medir-irq ARCHIVO anota el ciclo y el PC con que el 68000
 * empieza a atender cada IRQ (G2.2; mame/medir_irq.lua anota lo mismo).
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cps1_es.h"
#include "cps1_load.h"
#include "cps1_oraculo.h"
#include "cps1_placa.h"

static Cps1 g;          /* 4,5 MB: no cabe en la pila */

static FILE *medida_irq;
static long entradas;
static void gancho_irq(Cps1 *p, int nivel)
{
    if (medida_irq && nivel == 2) fprintf(medida_irq, "%ld %" PRIu64 " %06x\n", ++entradas, p->cyc,
                                          (unsigned)(p->cpu.pc & 0xFFFFFFu));
}

/* La entrada de prueba en el fotograma k (la repite volcado_cuadros.lua) */
static void entrada(Cps1 *p, long k, unsigned seed)
{
    static const u16 TECLAS[10] = { CPS1_DER, CPS1_IZQ, CPS1_ABA, CPS1_ARR, CPS1_B1, CPS1_B2, CPS1_B3, CPS1_B4, CPS1_B5,
                                    CPS1_B6 };
    cps1_pulsar_monedas(p, 1, k % 500 >= 100 && k % 500 < 103);
    cps1_pulsar(p, 0, CPS1_START, k % 500 >= 130 && k % 500 < 133);
    cps1_pulsar(p, 0, 0x3FF, 0);
    if (k % 40 < 8) cps1_pulsar(p, 0, TECLAS[((unsigned)(k / 40) * 7u + seed) % 10u], 1);
}

static int uso(void)
{
    fprintf(stderr, "uso: %srun CARPETA [--set S] [--mode interp] [--frames N] [--seed S] [--sin-entrada]\n"
                    "       [--dump-frames ARCHIVO] [--dump-samples N] [--binarios CARPETA] [--medir-irq ARCHIVO]\n",
            cps1_juego.id);
    return 2;
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *set = cps1_juego.id, *dump = NULL, *binarios = NULL, *medir = NULL;
    long frames = -1, muestras = 0;
    unsigned seed = 1;
    int sin_entrada = 0;
    char err[1200];

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (strcmp(a, "--sin-entrada") == 0) sin_entrada = 1;
        else if (strcmp(a, "--set") == 0 && i + 1 < argc) set = argv[++i];
        else if (strcmp(a, "--mode") == 0 && i + 1 < argc) {
            if (strcmp(argv[++i], "interp") != 0) { fprintf(stderr, "--mode %s llega en G3; por ahora solo interp\n", argv[i]); return 2; }
        }
        else if (strcmp(a, "--frames") == 0 && i + 1 < argc) frames = strtol(argv[++i], NULL, 10);
        else if (strcmp(a, "--seed") == 0 && i + 1 < argc) seed = (unsigned)strtoul(argv[++i], NULL, 10);
        else if (strcmp(a, "--dump-frames") == 0 && i + 1 < argc) dump = argv[++i];
        else if (strcmp(a, "--dump-samples") == 0 && i + 1 < argc) muestras = strtol(argv[++i], NULL, 10);
        else if (strcmp(a, "--binarios") == 0 && i + 1 < argc) binarios = argv[++i];
        else if (strcmp(a, "--medir-irq") == 0 && i + 1 < argc) medir = argv[++i];
        else if (a[0] != '-' && !carpeta) carpeta = a;
        else return uso();
    }
    if (!carpeta) return uso();
    if (binarios && !dump) { fprintf(stderr, "--binarios va con --dump-frames\n"); return 2; }
    if (frames < 0) frames = muestras > 0 ? 4 * muestras + 1000 : 600;      /* al arrancar hay fotogramas sin IRQ */

    if (cps1_cargar_set(&g, &cps1_juego, carpeta, set, err, sizeof err)) { fprintf(stderr, "%s\n", err); return 1; }
    cps1_encender(&g, set);
    if (medir) {
        medida_irq = fopen(medir, "wb");
        if (!medida_irq) { fprintf(stderr, "no se pudo escribir %s\n", medir); return 1; }
        g.al_atender = gancho_irq;
    }
    if (dump) {
        if (cps1_oraculo_abrir(&g, dump, cps1_juego.id, set, (uint64_t)(muestras > 0 ? muestras : 0))) {
            fprintf(stderr, "no se pudo escribir %s\n", dump);
            return 1;
        }
        cps1_oraculo_binarios(binarios);
    }

    long k;
    for (k = 0; k < frames && !(dump && cps1_oraculo_hecho()); k++) {
        /* MAME pone la entrada al terminar un fotograma y se ve desde el vblank siguiente: el cuadro k (que empieza en
         * ese vblank) lleva la del fotograma k - 1 */
        if (!sin_entrada && k > 0) entrada(&g, k - 1, seed);
        cps1_cuadro(&g);
        if (g.cpu.halted) break;
    }
    if (dump) cps1_oraculo_cerrar();
    if (medida_irq) fclose(medida_irq);

    uint32_t excepciones = 0;
    for (int i = 0; i < VEC_COUNT; i++)
        if (i != VEC_AUTO1 + 1 && !(i >= VEC_TRAP0 && i < VEC_TRAP0 + 16)) excepciones += g.exc_count[i];
    printf("cuadros=%" PRIu64 " ciclos=%" PRIu64 " pc=%06x irq=%u atendidas=%u otras_excepciones=%u sin_dispositivo=%u "
           "ultima=%06x detenido=%d\n", g.cuadros, g.cyc, (unsigned)(g.cpu.pc & 0xFFFFFFu), (unsigned)g.est_irq,
           (unsigned)g.est_irq_ack, (unsigned)excepciones, (unsigned)g.unmapped, (unsigned)g.ult_sin_dispositivo, g.cpu.halted);
    cps1_liberar(&g);
    return g.cpu.halted || excepciones ? 1 : 0;
}
