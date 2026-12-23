/*
 * Volcado por cuadro del oráculo (formato v1). Ver snowbros_oraculo.h y docs/ORACULO.md.
 */
#include <stdio.h>

#include "snowbros_oraculo.h"
#include "snowbros_placa.h"
#include "snowbros_sonido.h"

#define LECTURAS_MAX 64u        /* «primeras 64» lecturas de los puertos: el estado inicial */

int snowbros_oraculo_activo;

#define SIN_CORTE (~(u64)0)
static u64 corte = SIN_CORTE;           /* durante la foto, su ciclo del Z80 */
static struct { u16 puerto; u8 dato; } despues[4];
static int n_despues;

static FILE *f;
static Snowbros *placa;         /* la única placa que escribe en el volcado */
static u64 cuadros;             /* entradas a la IRQ de nivel 4 ya tomadas */
static u64 maximo;              /* 0 = sin límite */
static int hecho;
static int irq_pendiente;
static unsigned lecturas;
static const char *dir_binarios;

static uint32_t adler32_mas(uint32_t h, const u8 *b, size_t n)
{
    uint32_t a = h & 0xFFFFu, s = h >> 16;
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

static uint32_t adler32(const u8 *b, size_t n) { return adler32_mas(1, b, n); }

/* La RAM de sprites como la ve el 68000: cada byte duplicado */
static void ventana_sprites(const Snowbros *g, u8 *v)
{
    for (size_t i = 0; i < SB_SPR_TAM; i++) v[2 * i] = v[2 * i + 1] = g->spr[i];
}

int snowbros_oraculo_abrir(Snowbros *g, const char *ruta, const char *set, u64 max_cuadros)
{
    f = fopen(ruta, "wb");               /* binario: LF también en Windows, como pide el formato */
    if (!f) return -1;
    placa = g;
    cuadros = 0;
    maximo = max_cuadros;
    hecho = 0;
    irq_pendiente = 0;
    lecturas = 0;
    snowbros_oraculo_activo = 1;
    u32 vector = (u32)g->rom[0x70] << 24 | (u32)g->rom[0x71] << 16 | (u32)g->rom[0x72] << 8 | g->rom[0x73];
    fprintf(f, "# oraculo 1\n# juego snowbros\n# set %s\n# emisor recomp snowbrosrun\n# irq main %06x\n# hash adler32\n",
            set, (unsigned)vector);
    fprintf(f, "# region ram main %06x %x\n# region pal main %06x %x\n# region spr main %06x %x\n", SB_RAM_BASE, SB_RAM_TAM,
            SB_PAL_BASE, SB_PAL_TAM, SB_SPR_BASE, SB_SPR_VENTANA);
    fprintf(f, "# region zram audio %04x %x\n", SB_ZRAM_BASE, SB_ZRAM_TAM);
    fprintf(f, "# region ram_sin_pila main %06x %x\n", SB_RAM_BASE, SB_PILA_DESDE - SB_RAM_BASE);
    fprintf(f, "# entrada moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha\n");
    fprintf(f, "# observa W main 300000 300001\n# observa W main 400000 400001\n# observa W main 800000 a00001\n");
    fprintf(f, "# observa W audio 0002 0004\n");
    fprintf(f, "# observa R main 300000 300001\n# observa R main 500000 500005 primeras %u\n", LECTURAS_MAX);
    return 0;
}

static void audio(u16 puerto, u8 v)
{
    fprintf(f, "W %llu audio %04x %02x\n", (unsigned long long)cuadros, (unsigned)puerto, (unsigned)v);
}

void snowbros_oraculo_cerrar(void)
{
    if (!f) return;
    fprintf(f, "# fin cuadros %llu fotogramas %llu\n", (unsigned long long)cuadros,
            (unsigned long long)(placa ? placa->cuadros : 0));
    fclose(f);
    f = NULL;
    placa = NULL;
    snowbros_oraculo_activo = 0;
}

int snowbros_oraculo_hecho(void) { return hecho; }

void snowbros_oraculo_binarios(const char *carpeta) { dir_binarios = carpeta; }

void snowbros_oraculo_irq(Snowbros *g, int nivel)
{
    if (g == placa && nivel == 4) irq_pendiente = 1;
}

void snowbros_oraculo_despues(Snowbros *g)
{
    if (g != placa || !irq_pendiente) return;
    irq_pendiente = 0;
    if (hecho) return;
    /* Antes de contar el cuadro (lo que el Z80 escribió hasta aquí es del anterior) se le lleva al instante en que está el de
     * MAME cuando el 68000 lee el vector: el de la línea en que se pidió la IRQ, con su fracción (MAME para ahí las dos CPU,
     * aunque el Z80 quede a media instrucción). Si la IRQ llevaba rato pendiente (al arrancar), la última línea antes de la
     * lectura */
    u8 zram[SB_ZRAM_TAM];
    u64 linea = (g->irq_ciclo[4] * SB_LINEAS_POR_SEG + SB_RELOJ - 1u) / SB_RELOJ;
    u64 ultima = (g->cyc - 60u) * SB_LINEAS_POR_SEG / SB_RELOJ;
    if (ultima > linea) linea = ultima;
    corte = (linea * SB_Z80_HZ + SB_LINEAS_POR_SEG - 1u) / SB_LINEAS_POR_SEG;
    snowbros_sonido_foto(g, corte, zram);
    corte = SIN_CORTE;
    if (maximo && cuadros >= maximo) {      /* la entrada que ya no se anota: con ella quedan las escrituras del último cuadro */
        hecho = 1;
        n_despues = 0;
        return;
    }
    cuadros++;
    u8 spr[SB_SPR_VENTANA];
    ventana_sprites(g, spr);
    fprintf(f, "H %llu %08x %08x %08x %08x %08x\n", (unsigned long long)cuadros, (unsigned)adler32(g->ram, sizeof g->ram),
            (unsigned)adler32(g->pal, sizeof g->pal), (unsigned)adler32(spr, sizeof spr),
            (unsigned)adler32(zram, sizeof zram), (unsigned)adler32(g->ram, SB_PILA_DESDE - SB_RAM_BASE));
    if (dir_binarios) {
        char ruta[600];
        snprintf(ruta, sizeof ruta, "%s/cuadro_%05llu.bin", dir_binarios, (unsigned long long)cuadros);
        FILE *b = fopen(ruta, "wb");
        if (!b) return;
        fwrite(g->ram, 1, sizeof g->ram, b);
        fwrite(g->pal, 1, sizeof g->pal, b);
        fwrite(spr, 1, sizeof spr, b);
        fwrite(zram, 1, sizeof zram, b);
        fclose(b);
    }
    for (int i = 0; i < n_despues; i++) audio(despues[i].puerto, despues[i].dato);
    n_despues = 0;
}

static void suceso(char tipo, u32 a, u16 dato, int bytes)
{
    if (bytes == 2) fprintf(f, "%c %llu main %06x %04x\n", tipo, (unsigned long long)cuadros, (unsigned)a, (unsigned)dato);
    else fprintf(f, "%c %llu main %06x %02x\n", tipo, (unsigned long long)cuadros, (unsigned)a, (unsigned)(dato & 0xFF));
}

void snowbros_oraculo_z80(Snowbros *g, u16 puerto, u8 v, u64 t)
{
    if (g != placa || hecho) return;
    /* Lo que el Z80 escribe después del instante de la muestra (la instrucción que lo cruza) es ya del cuadro siguiente. `t`
     * es el del acceso, y MAME lo ve un ciclo T después (medido: 1215716 escrituras en 6000 cuadros) */
    if (corte != SIN_CORTE && t + 1u >= corte && n_despues < 4) {
        despues[n_despues].puerto = puerto;
        despues[n_despues++].dato = v;
        return;
    }
    audio(puerto, v);
}

void snowbros_oraculo_lectura(Snowbros *g, u32 a, u16 valor, int bytes)
{
    if (g != placa || hecho) return;
    if (a - 0x500000u < 6u) {
        if (lecturas >= LECTURAS_MAX) return;
        lecturas++;
    }
    suceso('R', a, valor, bytes);
}

void snowbros_oraculo_escritura(Snowbros *g, u32 a, u16 dato, u16 mascara)
{
    if (g != placa || hecho) return;
    if (mascara == 0xFFFF) suceso('W', a, dato, 2);
    else if (mascara == 0x00FF) suceso('W', a + 1, dato, 1);
    else suceso('W', a, (u16)(dato >> 8), 1);
}
