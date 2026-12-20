/*
 * tmnt2run: corre TMNT2 con el intérprete (G2) y escribe el volcado por cuadro del oráculo. Mismo papel que ssrun en Sunset Riders.
 *
 *   tmnt2run CARPETA [--set NOMBRE] [--frames N] [--dump-frames ARCHIVO] [--dump-samples N] [--nvram ARCHIVO] [--sin-entrada]
 *                    [--binarios CARPETA] [--medir-watchdog ARCHIVO] [--medir-irq ARCHIVO]
 *
 * CARPETA es la del set padre (tmnt2); los clones, en CARPETA/<clon>/. La EEPROM de fábrica es el .nv del set (o la que se pase
 * con --nvram). La entrada de prueba es la de la ficha (la misma de mame/volcado_cuadros.lua): una moneda en los fotogramas
 * 100-102 de cada 500, y P1 con un botón o dirección distinto cada 40 fotogramas (el Start de los fotogramas 800-809).
 * --dump-frames escribe el volcado (formato v1, docs/ORACULO.md) y --dump-samples N lo corta tras N entradas a la IRQ.
 * --binarios CARPETA escribe además la RAM entera de cada muestra (el MAME_BINARIOS=1 de volcado_cuadros.lua), para ver qué
 * bytes se separan de MAME. --medir-watchdog ARCHIVO anota el ciclo y el PC de cada toque al watchdog, para medir los ciclos
 * contra MAME (G2.2); --medir-irq ARCHIVO, el ciclo en que el 68000 empieza a atender cada IRQ de nivel 4.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tmnt2_io.h"
#include "tmnt2_load.h"
#include "tmnt2_oraculo.h"
#include "tmnt2_placa.h"

static Tmnt2 g;     /* 3 MB: no cabe en la pila */

/* --medir-watchdog: una línea «n ciclo pc» por cada toque al watchdog (la medida de G2.2; mame/medir_watchdog.lua escribe lo mismo) */
static FILE *medida;
static long toques;
static void gancho_watchdog(Tmnt2 *p)
{
    if (medida) fprintf(medida, "%ld %llu %06X\n", ++toques, (unsigned long long)p->cyc, (unsigned)(p->cpu.pc & 0xFFFFFFu));
}

/* --medir-irq: una línea «n ciclo pc» por cada entrada a la IRQ (ciclo al empezar la entrada y PC de la instrucción que no corrió) */
static FILE *medida_irq;
static long entradas;
static void gancho_irq(Tmnt2 *p, int level)
{
    if (medida_irq && level == 4) fprintf(medida_irq, "%ld %llu %06X\n", ++entradas, (unsigned long long)p->cyc, (unsigned)(p->cpu.pc & 0xFFFFFFu));
}

static int uso(void)
{
    fprintf(stderr, "uso: tmnt2run CARPETA [--set NOMBRE] [--frames N] [--dump-frames ARCHIVO] [--dump-samples N] [--nvram ARCHIVO] [--sin-entrada]\n");
    return 2;
}

/* La entrada que ve el fotograma k (la regla de mame/volcado_cuadros.lua: solo los seis bits que tiene el puerto P1 de MAME, y
 * todo suelto al empezar cada fotograma) */
static void entrada(Tmnt2 *p, long k)
{
    tmnt2_pulsar_monedas(p, 0x01, k % 500 >= 100 && k % 500 < 103);
    unsigned mascara = (1u << (((k / 40) * 7 + 1) % 8)) & 0x3Fu;
    int pulsado = (k % 40 < 8);
    if (k >= 800 && k < 810) { mascara = 0x10; pulsado = 1; }
    tmnt2_pulsar(p, 0, 0xFF, 0);
    tmnt2_pulsar(p, 0, (u8)mascara, pulsado);
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *set = NULL, *dump = NULL, *nvram = NULL, *binarios = NULL, *medir = NULL, *medir_irq = NULL;
    long frames = 1800, dump_cuadros = 0;
    int sin_entrada = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--sin-entrada")) sin_entrada = 1;
        else if (!strcmp(argv[i], "--set") && i + 1 < argc) set = argv[++i];
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = strtol(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--dump-frames") && i + 1 < argc) dump = argv[++i];
        else if (!strcmp(argv[i], "--dump-samples") && i + 1 < argc) dump_cuadros = strtol(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--nvram") && i + 1 < argc) nvram = argv[++i];
        else if (!strcmp(argv[i], "--binarios") && i + 1 < argc) binarios = argv[++i];
        else if (!strcmp(argv[i], "--medir-watchdog") && i + 1 < argc) medir = argv[++i];
        else if (!strcmp(argv[i], "--medir-irq") && i + 1 < argc) medir_irq = argv[++i];
        else if (argv[i][0] != '-' && !carpeta) carpeta = argv[i];
        else return uso();
    }
    if (!carpeta) return uso();
    if (!set) set = tmnt2_nombre_de_set(0);

    char err[512] = "";
    u8 eeprom[128];
    if (tmnt2_cargar_set(&g, carpeta, set, eeprom, err, sizeof err)) {
        fprintf(stderr, "FALLA: %s\n", err);
        return 1;
    }
    if (nvram) {
        FILE *f = fopen(nvram, "rb");
        if (!f || fread(eeprom, 1, sizeof eeprom, f) != sizeof eeprom) {
            fprintf(stderr, "FALLA: no se pudieron leer 128 bytes de %s\n", nvram);
            if (f) fclose(f);
            return 1;
        }
        fclose(f);
    }
    tmnt2_encender(&g, eeprom);
    if (dump && tmnt2_oraculo_abrir(&g, dump, set, (uint64_t)dump_cuadros)) {
        fprintf(stderr, "FALLA: no se pudo crear %s\n", dump);
        return 1;
    }
    if (binarios) tmnt2_oraculo_binarios(binarios);
    if (medir) {
        medida = fopen(medir, "wb");
        if (!medida) { fprintf(stderr, "FALLA: no se pudo crear %s\n", medir); return 1; }
        tmnt2_gancho_watchdog = gancho_watchdog;
    }
    if (medir_irq) {
        medida_irq = fopen(medir_irq, "wb");
        if (!medida_irq) { fprintf(stderr, "FALLA: no se pudo crear %s\n", medir_irq); return 1; }
        tmnt2_gancho_irq = gancho_irq;
    }

    long k = 0;
    for (; k < frames; k++) {
        if (!sin_entrada) entrada(&g, k);
        tmnt2_cuadro(&g);
        if (tmnt2_oraculo_activo && tmnt2_oraculo_hecho()) { k++; break; }
    }
    tmnt2_oraculo_cerrar();
    if (medida) fclose(medida);
    if (medida_irq) fclose(medida_irq);
    printf("%s: %ld fotogramas, %llu ciclos del 68000, PC=%06X, IRQ de nivel 4: %lu (reconocidas %lu), toques al watchdog: %lu, "
           "reinicios por watchdog: %lu\n", set, k, (unsigned long long)g.cyc, (unsigned)(g.cpu.pc & 0xFFFFFFu), (unsigned long)g.est_irq,
           (unsigned long)g.est_irq_ack, (unsigned long)g.est_wd_toques, (unsigned long)g.est_wd_reset);
    printf("%s: accesos sin dispositivo: %lu (último %06X), detenido=%d, escrituras a la protección: %lu\n", set,
           (unsigned long)g.unmapped, (unsigned)g.ult_sin_dispositivo, g.cpu.halted, (unsigned long)g.est_prot_escrituras);
    for (int v = 0; v < VEC_COUNT; v++)
        if (g.exc_count[v]) printf("%s: excepciones vector %d: %lu\n", set, v, (unsigned long)g.exc_count[v]);
    return 0;
}
