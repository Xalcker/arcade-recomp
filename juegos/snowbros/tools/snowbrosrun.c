/*
 * snowbrosrun: corre Snow Bros con el intérprete (G2) y escribe el volcado por cuadro del oráculo. Mismo papel que tmnt2run.
 *
 *   snowbrosrun CARPETA [--set NOMBRE] [--frames N] [--seed S] [--sin-entrada] [--dump-frames ARCHIVO] [--dump-samples N]
 *                       [--binarios CARPETA] [--medir-watchdog ARCHIVO] [--medir-irq ARCHIVO] [--pila] [--ram-final ARCHIVO]
 *
 * CARPETA es la del set padre (snowbros); los clones, en CARPETA/<clon>/. La entrada de prueba es la de la ficha (la misma de
 * mame/volcado_cuadros.lua), por fotograma k contado desde 0: moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los
 * 330-332, y P1 con un mando distinto cada 40 fotogramas, pulsado los 8 primeros (bits 0-6: arriba, abajo, izquierda,
 * derecha, B1, B2 y B3; el valor 7 no pulsa nada). --seed S cambia la secuencia de mandos (la de la ficha es la semilla 1).
 *
 * --dump-frames escribe el volcado (formato v1, docs/ORACULO.md) y --dump-samples N lo corta tras N entradas a la IRQ de
 * nivel 4. --binarios CARPETA escribe además la RAM, la paleta y los sprites de cada muestra. --medir-watchdog anota cada toque
 * al perro guardián (número, ciclo, PC) y --medir-irq cada lectura de vector (número, nivel, ciclo, PC apilado), para comparar
 * los ciclos con los de MAME (G2.2). --pila dice hasta dónde bajaron las pilas del 68000 en la corrida.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "snowbros_load.h"
#include "snowbros_oraculo.h"
#include "snowbros_placa.h"

static Snowbros g;         /* 600 KB: no cabe en la pila */

static FILE *medida_wd, *medida_irq;
static long toques, vectores;

static void al_tocar_wd(Snowbros *p)
{
    fprintf(medida_wd, "%ld %llu %06X\n", ++toques, (unsigned long long)p->cyc, (unsigned)(p->cpu.pc & 0xFFFFFFu));
}

static u16 ram16(const Snowbros *p, u32 a)
{
    a = (a - SB_RAM_BASE) & (SB_RAM_TAM - 1u);
    return (u16)(p->ram[a] << 8 | p->ram[(a + 1) & (SB_RAM_TAM - 1u)]);
}

/* Al leer el vector, el 68000 ya apiló SR en SP y el PC en SP + 2 */
static void al_leer_vector(Snowbros *p, int nivel)
{
    u32 sp = p->cpu.a[7];
    u32 pc = (u32)ram16(p, sp + 2) << 16 | ram16(p, sp + 4);
    fprintf(medida_irq, "%ld %d %llu %06X\n", ++vectores, nivel, (unsigned long long)p->cyc, (unsigned)(pc & 0xFFFFFFu));
}

static void entrada(long k, unsigned seed)
{
    u8 monedas = (u8)((k % 500 >= 300 && k % 500 < 303) ? 1 : 0);
    u8 start = (u8)((k % 500 >= 330 && k % 500 < 333) ? 1 : 0);
    unsigned b = (unsigned)((k / 40) * 7 + seed) % 8u;
    u8 p1 = (u8)((k % 40 < 8 && b < 7) ? 1u << b : 0);
    snowbros_entradas(&g, p1, 0, monedas, start);
}

/* La pila más baja que se vio: la de supervisor (A7 en modo supervisor) y la de usuario, dentro de la RAM */
static u32 min_ssp = 0xFFFFFFFFu, min_usp = 0xFFFFFFFFu;
static int despues_con_pila(Snowbros *p)
{
    u32 a7 = p->cpu.a[7] & 0xFFFFFFu;
    if (a7 - SB_RAM_BASE <= SB_RAM_TAM) {
        u32 *m = p->cpu.s ? &min_ssp : &min_usp;
        if (a7 < *m) *m = a7;
    }
    return snowbros_despues(p);
}

/* Como snowbros_cuadro, mirando las pilas tras cada instrucción */
static void cuadro_con_pila(void)
{
    u64 antes = g.cuadros;
    g.fin_cuadro = snowbros_ciclo_de(g.cuadros + 1, 0);
    snowbros_cuadro_inicio(&g);
    m68k_run(&g, despues_con_pila);
    g.cuadros = antes + 1;
}

static int uso(void)
{
    fprintf(stderr, "uso: snowbrosrun CARPETA [--set NOMBRE] [--frames N] [--seed S] [--sin-entrada] [--dump-frames ARCHIVO] "
                    "[--dump-samples N] [--binarios CARPETA] [--medir-watchdog ARCHIVO] [--medir-irq ARCHIVO] [--pila] "
                    "[--ram-final ARCHIVO]\n");
    return 2;
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *set = NULL, *volcado = NULL, *binarios = NULL, *wd = NULL, *irq = NULL, *ram_final = NULL;
    long frames = 600, muestras = 0;
    unsigned seed = 1;
    int sin_entrada = 0, pila = 0;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        int hay = i + 1 < argc;
        if (!strcmp(a, "--set") && hay) set = argv[++i];
        else if (!strcmp(a, "--frames") && hay) frames = strtol(argv[++i], NULL, 10);
        else if (!strcmp(a, "--seed") && hay) seed = (unsigned)strtoul(argv[++i], NULL, 10);
        else if (!strcmp(a, "--dump-frames") && hay) volcado = argv[++i];
        else if (!strcmp(a, "--dump-samples") && hay) muestras = strtol(argv[++i], NULL, 10);
        else if (!strcmp(a, "--binarios") && hay) binarios = argv[++i];
        else if (!strcmp(a, "--medir-watchdog") && hay) wd = argv[++i];
        else if (!strcmp(a, "--medir-irq") && hay) irq = argv[++i];
        else if (!strcmp(a, "--ram-final") && hay) ram_final = argv[++i];
        else if (!strcmp(a, "--sin-entrada")) sin_entrada = 1;
        else if (!strcmp(a, "--pila")) pila = 1;
        else if (a[0] != '-' && !carpeta) carpeta = a;
        else return uso();
    }
    if (!carpeta || frames <= 0 || muestras < 0) return uso();
    if (!set) set = snowbros_nombre_de_set(0);

    char err[512] = "";
    if (snowbros_cargar_set(&g, carpeta, set, err, sizeof err)) { printf("%s: FALLA: %s\n", set, err); return 1; }
    if (wd) {
        medida_wd = fopen(wd, "wb");
        if (!medida_wd) { fprintf(stderr, "no se pudo crear %s\n", wd); return 1; }
        g.al_tocar_wd = al_tocar_wd;
    }
    if (irq) {
        medida_irq = fopen(irq, "wb");
        if (!medida_irq) { fprintf(stderr, "no se pudo crear %s\n", irq); return 1; }
        g.al_leer_vector = al_leer_vector;
    }
    snowbros_encender(&g);
    if (volcado && snowbros_oraculo_abrir(&g, volcado, set, (u64)muestras)) {
        fprintf(stderr, "no se pudo crear %s\n", volcado);
        return 1;
    }
    if (binarios) snowbros_oraculo_binarios(binarios);

    long k;
    for (k = 0; k < frames && !g.cpu.halted; k++) {
        if (!sin_entrada) entrada(k, seed);
        if (pila) cuadro_con_pila();
        else snowbros_cuadro(&g);
        if (volcado && snowbros_oraculo_hecho()) { k++; break; }
    }
    if (volcado) snowbros_oraculo_cerrar();
    if (medida_wd) fclose(medida_wd);
    if (medida_irq) fclose(medida_irq);

    printf("%s: %ld fotogramas, %llu ciclos, PC=%06X detenido=%d sin_dispositivo=%lu ultima_sin_dispositivo=%06X "
           "reinicios_watchdog=%lu\n", set, k, (unsigned long long)g.cyc, (unsigned)(g.cpu.pc & 0xFFFFFFu), g.cpu.halted,
           (unsigned long)g.unmapped, (unsigned)g.ult_sin_dispositivo, (unsigned long)g.wd_reinicios);
    printf("%s: irq nivel 4 %lu, nivel 3 %lu, nivel 2 %lu\n", set, (unsigned long)g.irq_por_nivel[4],
           (unsigned long)g.irq_por_nivel[3], (unsigned long)g.irq_por_nivel[2]);
    for (int v = 0; v < VEC_COUNT; v++)
        if (g.exc_count[v] && !(v >= VEC_AUTO1 && v < VEC_AUTO1 + 7))
            printf("%s: excepciones vector %d: %lu\n", set, v, (unsigned long)g.exc_count[v]);
    if (pila) printf("%s: pila de supervisor hasta %06X, de usuario hasta %06X\n", set, (unsigned)min_ssp, (unsigned)min_usp);
    if (ram_final) {
        FILE *f = fopen(ram_final, "wb");
        if (!f) { fprintf(stderr, "no se pudo crear %s\n", ram_final); return 1; }
        fwrite(g.ram, 1, sizeof g.ram, f);
        fclose(f);
    }
    return g.cpu.halted ? 1 : 0;
}
