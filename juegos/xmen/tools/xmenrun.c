/*
 * xmenrun: corre X-Men con el intérprete (G2) y escribe el volcado por cuadro del oráculo. Mismo papel que tmnt2run y
 * snowbrosrun.
 *
 *   xmenrun CARPETA [--set NOMBRE] [--frames N] [--seed S] [--sin-entrada] [--nvram ARCHIVO] [--trace ARCHIVO]
 *                   [--dump-frames ARCHIVO] [--dump-samples N] [--binarios CARPETA] [--medir-watchdog ARCHIVO]
 *                   [--medir-irq ARCHIVO] [--pila] [--ram-final ARCHIVO]
 *   xmenrun --imagen ARCHIVO ...   (una imagen cruda del programa en vez de CARPETA, sin ROM de ningún juego)
 *
 * CARPETA es la del set padre (xmen); los clones, en CARPETA/<clon>/. La entrada de prueba es la de la ficha (la misma de
 * mame/volcado_cuadros.lua), por fotograma k contado desde 0: moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los
 * 330-332, y P1 con un mando distinto cada 40 fotogramas, pulsado los 8 primeros (bits 0-6: arriba, abajo, izquierda,
 * derecha, B1, B2 y B3; el valor 7 no pulsa nada). --seed S cambia la secuencia de mandos (la de la ficha es la semilla 1).
 *
 * La EEPROM sale de fábrica (la imagen del set) o de --nvram. --dump-frames escribe el volcado (formato v1,
 * docs/ORACULO.md) y --dump-samples N lo corta tras N entradas a la IRQ de nivel 3. --binarios CARPETA escribe además las
 * RAM y la paleta de cada muestra. --medir-watchdog anota cada toque al perro guardián (número, ciclo, PC) y --medir-irq
 * cada IRQ atendida (número, nivel, ciclo, PC apilada), para comparar los ciclos con los de MAME (G2.2). --pila dice hasta
 * dónde bajaron las pilas del 68000 en la corrida. --trace escribe la traza de código para el recompilador (G3).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xmen_load.h"
#include "xmen_oraculo.h"
#include "xmen_placa.h"

static Xmen g;         /* 9 MB: no cabe en la pila */

static FILE *medida_wd, *medida_irq;
static long toques, vectores;

static void al_tocar_wd(Xmen *p)
{
    fprintf(medida_wd, "%ld %llu %06X\n", ++toques, (unsigned long long)p->cyc, (unsigned)(p->cpu.pc & 0xFFFFFFu));
}

static u16 ram16(const Xmen *p, u32 a)
{
    a = (a - XM_RAM_BASE) & (XM_RAM_TAM - 1u);
    return (u16)(p->ram[a] << 8 | p->ram[(a + 1) & (XM_RAM_TAM - 1u)]);
}

/* Al atender la IRQ, el 68000 ya apiló SR en SP y el PC en SP + 2 */
static void al_leer_vector(Xmen *p, int nivel)
{
    u32 sp = p->cpu.a[7];
    u32 pc = (u32)ram16(p, sp + 2) << 16 | ram16(p, sp + 4);
    fprintf(medida_irq, "%ld %d %llu %06X\n", ++vectores, nivel, (unsigned long long)p->cyc, (unsigned)(pc & 0xFFFFFFu));
}

/* La entrada de la ficha, por fotograma k. Los puertos son activos bajos */
static void entrada(long k, unsigned seed)
{
    int moneda = k % 500 >= 300 && k % 500 < 303;
    int start = k % 500 >= 330 && k % 500 < 333;
    unsigned b = (unsigned)((k / 40) * 7 + seed) % 8u;
    u16 p1 = (u16)((k % 40 < 8 && b < 7) ? 1u << b : 0);
    xmen_puertos_en_reposo(&g);
    g.p1p3 = (u16)(0xFFFFu & ~(p1 | (moneda ? 0x80u : 0)));
    if (start) g.eeprom_puerto = (u16)(0xFFFFu & ~0x100u);
}

/* Por dónde anduvieron las pilas dentro de la RAM: la de supervisor (A7 en modo supervisor) y la de usuario */
static u32 min_ssp = 0xFFFFFFFFu, min_usp = 0xFFFFFFFFu, max_ssp, max_usp;
static int despues_con_pila(Xmen *p)
{
    u32 a7 = p->cpu.a[7] & 0xFFFFFFu;
    if (a7 - XM_RAM_BASE <= XM_RAM_TAM) {
        u32 *m = p->cpu.s ? &min_ssp : &min_usp, *x = p->cpu.s ? &max_ssp : &max_usp;
        if (a7 < *m) *m = a7;
        if (a7 > *x) *x = a7;
    }
    return xmen_despues(p);
}

/* Como xmen_cuadro, mirando las pilas tras cada instrucción */
static void cuadro_con_pila(void)
{
    xmen_cuadro_inicio(&g);
    m68k_run(&g, despues_con_pila);
    g.cuadros++;
}

/* La traza de código para el recompilador: una línea BB:DDDDDD por instrucción de ROM ejecutada */
static int escribir_traza(const char *ruta, const u32 *t)
{
    FILE *f = fopen(ruta, "wb");
    if (!f) { fprintf(stderr, "no se pudo crear %s\n", ruta); return 1; }
    size_t n = 0;
    for (u32 i = 0; i < XM_ROM_TAM / 2; i++)
        if (t[i]) {
            u32 pc = t[i] & 0x7FFFFFFFu;
            fprintf(f, "%02X:%06X\n", (unsigned)(pc >> 19), (unsigned)pc);
            n++;
        }
    fclose(f);
    printf("traza: %zu instrucciones de la ROM en %s\n", n, ruta);
    return 0;
}

static int leer_nvram(const char *ruta, u8 *nv)
{
    FILE *f = fopen(ruta, "rb");
    if (!f) { fprintf(stderr, "no se pudo abrir %s\n", ruta); return 1; }
    size_t n = fread(nv, 1, XM_NV_TAM + 1, f);
    fclose(f);
    if (n != XM_NV_TAM) { fprintf(stderr, "%s: la EEPROM son %u bytes\n", ruta, XM_NV_TAM); return 1; }
    return 0;
}

static int uso(void)
{
    fprintf(stderr, "uso: xmenrun CARPETA [--set NOMBRE] [--frames N] [--seed S] [--sin-entrada] [--nvram ARCHIVO]\n"
                    "       [--trace ARCHIVO] [--dump-frames ARCHIVO] [--dump-samples N] [--binarios CARPETA]\n"
                    "       [--medir-watchdog ARCHIVO] [--medir-irq ARCHIVO] [--pila] [--ram-final ARCHIVO]\n"
                    "     xmenrun --imagen ARCHIVO ...   (una imagen cruda del programa en vez de CARPETA)\n");
    return 2;
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *set = "xmen", *imagen = NULL, *volcado = NULL, *binarios = NULL, *traza = NULL,
               *ram_final = NULL, *nvram = NULL, *ruta_wd = NULL, *ruta_irq = NULL;
    long frames = 1500, muestras = 0;
    unsigned seed = 1;
    int sin_entrada = 0, pila = 0;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        const char *v = i + 1 < argc ? argv[i + 1] : NULL;
        if (strcmp(a, "--sin-entrada") == 0) sin_entrada = 1;
        else if (strcmp(a, "--pila") == 0) pila = 1;
        else if (a[0] == '-' && a[1] == '-') {
            if (!v) return uso();
            if (strcmp(a, "--set") == 0) set = v;
            else if (strcmp(a, "--frames") == 0) frames = strtol(v, NULL, 10);
            else if (strcmp(a, "--seed") == 0) seed = (unsigned)strtoul(v, NULL, 10);
            else if (strcmp(a, "--nvram") == 0) nvram = v;
            else if (strcmp(a, "--imagen") == 0) imagen = v;
            else if (strcmp(a, "--trace") == 0) traza = v;
            else if (strcmp(a, "--dump-frames") == 0) volcado = v;
            else if (strcmp(a, "--dump-samples") == 0) muestras = strtol(v, NULL, 10);
            else if (strcmp(a, "--binarios") == 0) binarios = v;
            else if (strcmp(a, "--medir-watchdog") == 0) ruta_wd = v;
            else if (strcmp(a, "--medir-irq") == 0) ruta_irq = v;
            else if (strcmp(a, "--ram-final") == 0) ram_final = v;
            else return uso();
            i++;
        } else if (!carpeta) carpeta = a;
        else return uso();
    }
    if (!carpeta == !imagen || frames <= 0) return uso();

    char err[512];
    if (imagen ? xmen_cargar_imagen(&g, imagen, err, sizeof err) : xmen_cargar_set(&g, carpeta, set, err, sizeof err)) {
        fprintf(stderr, "%s\n", err);
        return 1;
    }
    u8 nv[XM_NV_TAM + 1];
    if (nvram && leer_nvram(nvram, nv)) return 1;
    static u32 trazado[XM_ROM_TAM / 2];
    if (traza) g.trace = trazado;
    xmen_encender(&g, nvram ? nv : NULL);
    if (ruta_wd) {
        medida_wd = fopen(ruta_wd, "wb");
        if (!medida_wd) { fprintf(stderr, "no se pudo crear %s\n", ruta_wd); return 1; }
        g.al_tocar_wd = al_tocar_wd;
    }
    if (ruta_irq) {
        medida_irq = fopen(ruta_irq, "wb");
        if (!medida_irq) { fprintf(stderr, "no se pudo crear %s\n", ruta_irq); return 1; }
        g.al_leer_vector = al_leer_vector;
    }
    if (binarios) xmen_oraculo_binarios(binarios);
    if (volcado && xmen_oraculo_abrir(&g, volcado, imagen ? "imagen" : set, (u64)muestras)) {
        fprintf(stderr, "no se pudo crear %s\n", volcado);
        return 1;
    }

    long k;
    for (k = 0; k < frames && !g.cpu.halted && !xmen_oraculo_hecho(); k++) {
        if (!sin_entrada) entrada(k, seed);
        if (pila) cuadro_con_pila();
        else xmen_cuadro(&g);
    }
    xmen_oraculo_cerrar();
    if (medida_wd) fclose(medida_wd);
    if (medida_irq) fclose(medida_irq);

    printf("%s: %ld fotogramas, %llu ciclos, PC=%06X SR=%04X%s\n", imagen ? "imagen" : set, k, (unsigned long long)g.cyc,
           g.cpu.pc & 0xFFFFFFu, m68k_get_sr(&g.cpu), g.cpu.halted ? " (detenido)" : "");
    printf("IRQ: nivel 3 %lu, nivel 5 %lu; reinicios del perro guardián: %lu; sin dispositivo: %lu (último %06X)\n",
           (unsigned long)g.irq_por_nivel[3], (unsigned long)g.irq_por_nivel[5], (unsigned long)g.wd_reinicios,
           (unsigned long)g.unmapped, (unsigned)g.ult_sin_dispositivo);
    for (int v = 0; v < VEC_COUNT; v++)
        if (g.exc_count[v] && v != VEC_AUTO1 + 2 && v != VEC_AUTO1 + 4)
            printf("excepciones del vector %d: %lu\n", v, (unsigned long)g.exc_count[v]);
    if (pila)
        printf("pilas: supervisor %06X-%06X, usuario %06X-%06X\n", (unsigned)min_ssp, (unsigned)max_ssp, (unsigned)min_usp,
               (unsigned)max_usp);
    if (ram_final) {
        FILE *f = fopen(ram_final, "wb");
        if (!f) { fprintf(stderr, "no se pudo crear %s\n", ram_final); return 1; }
        fwrite(g.ram, 1, sizeof g.ram, f);
        fclose(f);
    }
    if (traza && escribir_traza(traza, trazado)) return 1;
    return g.cpu.halted ? 1 : 0;
}
