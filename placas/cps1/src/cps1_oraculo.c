/*
 * Volcado por cuadro del oráculo (formato v1). Ver cps1_oraculo.h y docs/ORACULO.md.
 */
#include <stdio.h>
#include <string.h>

#include "cps1_oraculo.h"
#include "cps1_sonido.h"

#define LECTURAS_MAX 256u       /* «primeras 256» lecturas de la E/S: el estado inicial */

/*
 * La RAM de trabajo sin la pila de supervisor: lo que guarda depende de la instrucción exacta en la que llega la IRQ (ver la
 * ficha, «Regiones del oráculo»). La pila nace en el SSP inicial de la ROM (0 = arriba del todo, en sf2, sf2ce y sf2hf;
 * 0xFF8000 en sfzch) y en MAME no bajó más de 0x5A bytes en 3000 fotogramas: se dejan fuera 0x100. volcado_cuadros.lua calcula
 * lo mismo
 */
#define PILA_TAM 0x100u
static Cps1Tramo sin_pila[2];
static const char *nombre_tramo[2];
static int n_tramos;

int cps1_oraculo_activo;

static FILE *f;
static Cps1 *placa;             /* la única placa que escribe en el volcado */
static uint64_t cuadros;        /* entradas a la IRQ ya tomadas */
static uint64_t maximo;         /* 0 = sin límite */
static int hecho;
static int irq_pendiente;
static unsigned lecturas;
static struct { u16 a; u8 dato; } luego[2];     /* escrituras del Z80 del cuadro que va a empezar (una instrucción) */
static int n_luego;
static const char *dir_binarios;

static uint32_t adler32(const u8 *b, size_t n)
{
    uint32_t a = 1, s = 0;
    for (size_t i = 0; i < n; ) {
        size_t fin = n - i > 5552 ? i + 5552 : n;      /* el módulo diferido, como zlib */
        for (; i < fin; i++) {
            a += b[i];
            s += a;
        }
        a %= 65521u;
        s %= 65521u;
    }
    return (s << 16) | a;
}

static u32 rom32(const Cps1 *g, u32 a)
{
    return (u32)g->rom[a] << 24 | (u32)g->rom[a + 1] << 16 | (u32)g->rom[a + 2] << 8 | g->rom[a + 3];
}

static void tramo(const char *nombre, u32 dir, u32 tam)
{
    nombre_tramo[n_tramos] = nombre;
    sin_pila[n_tramos].dir = dir;
    sin_pila[n_tramos].tam = tam;
    n_tramos++;
}

static void tramos_sin_pila(const Cps1 *g)
{
    const u32 fin = CPS1_RAM_BASE + CPS1_RAM_TAM;
    u32 cima = rom32(g, 0) & 0xFFFFFFu;
    if (!cima) cima = fin;
    n_tramos = 0;
    if (cima < CPS1_RAM_BASE + PILA_TAM || cima > fin) {        /* la pila no está en esta RAM */
        tramo("ram_baja_sin_pila", CPS1_RAM_BASE, CPS1_RAM_TAM);
        return;
    }
    tramo("ram_baja_sin_pila", CPS1_RAM_BASE, cima - PILA_TAM - CPS1_RAM_BASE);
    if (cima < fin) tramo("ram_alta_sin_pila", cima, fin - cima);
}

int cps1_oraculo_abrir(Cps1 *g, const char *ruta, const char *juego, const char *set, uint64_t max_cuadros)
{
    f = fopen(ruta, "wb");               /* binario: LF también en Windows, como pide el formato */
    if (!f) return -1;
    placa = g;
    cuadros = 0;
    maximo = max_cuadros;
    hecho = 0;
    irq_pendiente = 0;
    n_luego = 0;
    lecturas = 0;
    cps1_oraculo_activo = 1;
    fprintf(f, "# oraculo 1\n# juego %s\n# set %s\n# emisor recomp %srun\n# irq main %06x\n# hash adler32\n", juego, set,
            juego, (unsigned)rom32(g, 4u * (VEC_AUTO1 + 1)));
    fprintf(f, "# region ram main %06x %x\n# region video main %06x %x\n", CPS1_RAM_BASE, CPS1_RAM_TAM, CPS1_VRAM_BASE,
            CPS1_VRAM_TAM);
    if (g->son) fprintf(f, "# region zram audio d000 %x\n", CPS1_ZRAM_TAM);
    tramos_sin_pila(g);
    for (int i = 0; i < n_tramos; i++)
        fprintf(f, "# region %s main %06x %x\n", nombre_tramo[i], (unsigned)sin_pila[i].dir, (unsigned)sin_pila[i].tam);
    fprintf(f, "# entrada moneda 1 en los fotogramas 100-102 de cada 500, Start 1 en los 130-132 y P1 con la regla de la ficha\n");
    fprintf(f, "# observa W main 800000 8001ff\n# observa R main 800000 8001ff primeras %u\n", LECTURAS_MAX);
    if (g->son) fprintf(f, "# observa W audio f000 f00f\n");
    return 0;
}

void cps1_oraculo_cerrar(void)
{
    if (!f) return;
    fprintf(f, "# fin cuadros %llu fotogramas %llu\n", (unsigned long long)cuadros,
            (unsigned long long)(placa ? placa->cuadros : 0));
    fclose(f);
    f = NULL;
    placa = NULL;
    cps1_oraculo_activo = 0;
}

int cps1_oraculo_hecho(void) { return hecho; }

void cps1_oraculo_binarios(const char *carpeta) { dir_binarios = carpeta; }

static void escribir_binario(const Cps1 *g)
{
    char ruta[600];
    snprintf(ruta, sizeof ruta, "%s/cuadro_%05llu.bin", dir_binarios, (unsigned long long)cuadros);
    FILE *b = fopen(ruta, "wb");
    if (!b) return;
    fwrite(g->ram, 1, sizeof g->ram, b);
    fwrite(g->vram, 1, sizeof g->vram, b);
    if (g->son) fwrite(g->son->zram_foto, 1, sizeof g->son->zram_foto, b);
    fclose(b);
}

void cps1_oraculo_irq(Cps1 *g, int nivel)
{
    if (g == placa && nivel == 2) irq_pendiente = 1;
}

void cps1_oraculo_despues(Cps1 *g)
{
    if (g != placa || !irq_pendiente) return;
    irq_pendiente = 0;
    if (hecho) return;
    if (maximo && cuadros >= maximo) { hecho = 1; return; }
    cuadros++;
    fprintf(f, "H %llu %08x %08x", (unsigned long long)cuadros, (unsigned)adler32(g->ram, sizeof g->ram),
            (unsigned)adler32(g->vram, sizeof g->vram));
    if (g->son) fprintf(f, " %08x", (unsigned)adler32(g->son->zram_foto, sizeof g->son->zram_foto));
    for (int i = 0; i < n_tramos; i++)
        fprintf(f, " %08x", (unsigned)adler32(g->ram + (sin_pila[i].dir - CPS1_RAM_BASE), sin_pila[i].tam));
    fputc('\n', f);
    for (int i = 0; i < n_luego; i++) cps1_oraculo_audio(g, luego[i].a, luego[i].dato, 0);
    n_luego = 0;
    if (dir_binarios) escribir_binario(g);
}

void cps1_oraculo_audio(Cps1 *g, u16 a, u8 dato, int siguiente)
{
    if (g != placa || hecho) return;
    if (siguiente) {
        if (n_luego < 2) { luego[n_luego].a = a; luego[n_luego++].dato = dato; }
        return;
    }
    fprintf(f, "W %llu audio %04x %02x\n", (unsigned long long)cuadros, a, dato);
}

static void suceso(char tipo, u32 a, u16 dato, int bytes)
{
    if (bytes == 2) fprintf(f, "%c %llu main %06x %04x\n", tipo, (unsigned long long)cuadros, (unsigned)a, (unsigned)dato);
    else fprintf(f, "%c %llu main %06x %02x\n", tipo, (unsigned long long)cuadros, (unsigned)a, (unsigned)(dato & 0xFF));
}

void cps1_oraculo_lectura(Cps1 *g, u32 a, u16 valor, int bytes)
{
    if (g != placa || hecho || lecturas >= LECTURAS_MAX) return;
    lecturas++;
    suceso('R', a & 0xFFFFFFu, valor, bytes);
}

void cps1_oraculo_escritura(Cps1 *g, u32 a, u16 dato, u16 mascara)
{
    if (g != placa || hecho) return;
    if (mascara == 0xFFFF) suceso('W', a, dato, 2);
    else if (mascara == 0x00FF) suceso('W', a + 1, dato, 1);
    else suceso('W', a, (u16)(dato >> 8), 1);
}
