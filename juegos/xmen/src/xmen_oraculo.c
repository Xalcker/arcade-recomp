/*
 * Volcado por cuadro del oráculo (formato v1). Ver xmen_oraculo.h y docs/ORACULO.md.
 */
#include <stdio.h>
#include <string.h>

#include "xmen_oraculo.h"

#define LECTURAS_MAX 64u        /* «primeras 64» lecturas de los puertos: el estado inicial */

int xmen_oraculo_activo;

static FILE *f;
static Xmen *placa;             /* la única placa que escribe en el volcado */
static u64 cuadros;             /* entradas a la IRQ de nivel 3 ya tomadas */
static u64 maximo;              /* 0 = sin límite */
static int hecho;
static int irq_pendiente;
static unsigned lecturas;
static const char *dir_binarios;
static u8 zram_vblank[XM_ZRAM_TAM];    /* RAM del Z80 al empezar el último vblank */
static u64 entrada_t;                  /* ciclo T del Z80 de la última entrada anotada */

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

int xmen_oraculo_abrir(Xmen *g, const char *ruta, const char *set, u64 max_cuadros)
{
    f = fopen(ruta, "wb");               /* binario: LF también en Windows, como pide el formato */
    if (!f) return -1;
    placa = g;
    cuadros = 0;
    maximo = max_cuadros;
    hecho = 0;
    irq_pendiente = 0;
    lecturas = 0;
    entrada_t = 0;
    memcpy(zram_vblank, g->son.ram, sizeof zram_vblank);
    xmen_oraculo_activo = 1;
    u32 vector = (u32)g->rom[0x6C] << 24 | (u32)g->rom[0x6D] << 16 | (u32)g->rom[0x6E] << 8 | g->rom[0x6F];
    fprintf(f, "# oraculo 1\n# juego xmen\n# set %s\n# emisor recomp xmenrun\n# irq main %06x\n# hash adler32\n", set,
            (unsigned)vector);
    fprintf(f, "# region ram main %06x %x\n# region ram2 main %06x %x\n# region pal main %06x %x\n", XM_RAM_BASE, XM_RAM_TAM,
            XM_RAM2_BASE, XM_RAM2_TAM, XM_PAL_BASE, XM_PAL_TAM);
    fprintf(f, "# region zram audio c000 %x\n", XM_ZRAM_TAM);
    fprintf(f, "# region ram_sin_pila main %06x %x\n", XM_RAM_BASE, XM_PILA_DESDE - XM_RAM_BASE);
    fprintf(f, "# entrada moneda 1 en los fotogramas 300-302 de cada 500, start 1 en los 330-332 y P1 con la regla de la ficha\n");
    fprintf(f, "# observa W main 108000 108001\n# observa W main 108020 108027\n# observa W main 108040 10804f\n");
    fprintf(f, "# observa W main 108060 10807f\n# observa W main 18fa00 18fa01\n");
    fprintf(f, "# observa R main 108050 108055\n# observa R main 10a000 10a005 primeras %u\n# observa R main 10a00c 10a00d\n",
            LECTURAS_MAX);
    fprintf(f, "# observa W audio e000 e22f\n# observa W audio e800 ec01\n# observa W audio f000 f000\n# observa W audio f800 f800\n");
    return 0;
}

void xmen_oraculo_cerrar(void)
{
    if (!f) return;
    fprintf(f, "# fin cuadros %llu fotogramas %llu\n", (unsigned long long)cuadros,
            (unsigned long long)(placa ? placa->cuadros : 0));
    fclose(f);
    f = NULL;
    placa = NULL;
    xmen_oraculo_activo = 0;
}

int xmen_oraculo_hecho(void) { return hecho; }

void xmen_oraculo_binarios(const char *carpeta) { dir_binarios = carpeta; }

void xmen_oraculo_irq(Xmen *g, int nivel)
{
    if (g == placa && nivel == 3) irq_pendiente = 1;
}

void xmen_oraculo_despues(Xmen *g)
{
    if (g != placa || !irq_pendiente) return;
    irq_pendiente = 0;
    if (hecho) return;
    xmen_sonido_hasta(g, g->cyc);       /* lo que el Z80 escribió antes de esta entrada es del cuadro anterior */
    entrada_t = g->cyc / 2u;
    if (maximo && cuadros >= maximo) {      /* la entrada que ya no se anota: con ella quedan las escrituras del último cuadro */
        hecho = 1;
        return;
    }
    cuadros++;
    fprintf(f, "H %llu %08x %08x %08x %08x %08x\n", (unsigned long long)cuadros, (unsigned)adler32(g->ram, sizeof g->ram),
            (unsigned)adler32(g->ram2, sizeof g->ram2), (unsigned)adler32(g->pal, sizeof g->pal),
            (unsigned)adler32(zram_vblank, sizeof zram_vblank), (unsigned)adler32(g->ram, XM_PILA_DESDE - XM_RAM_BASE));
    if (dir_binarios) {
        char ruta[600];
        snprintf(ruta, sizeof ruta, "%s/cuadro_%05llu.bin", dir_binarios, (unsigned long long)cuadros);
        FILE *b = fopen(ruta, "wb");
        if (!b) return;
        fwrite(g->ram, 1, sizeof g->ram, b);
        fwrite(g->ram2, 1, sizeof g->ram2, b);
        fwrite(g->pal, 1, sizeof g->pal, b);
        fwrite(zram_vblank, 1, sizeof zram_vblank, b);
        fclose(b);
    }
}

static void suceso(char tipo, u32 a, u16 dato, int bytes)
{
    if (bytes == 2) fprintf(f, "%c %llu main %06x %04x\n", tipo, (unsigned long long)cuadros, (unsigned)a, (unsigned)dato);
    else fprintf(f, "%c %llu main %06x %02x\n", tipo, (unsigned long long)cuadros, (unsigned)a, (unsigned)(dato & 0xFF));
}

void xmen_oraculo_lectura(Xmen *g, u32 a, u16 valor, int bytes)
{
    if (g != placa || hecho) return;
    if (a - 0x10A000u < 6u) {
        if (lecturas >= LECTURAS_MAX) return;
        lecturas++;
    } else if (!(a - 0x108050u < 6u || a - 0x10A00Cu < 2u)) {
        return;
    }
    suceso('R', a, valor, bytes);
}

void xmen_oraculo_escritura(Xmen *g, u32 dir, u16 dato, u16 mascara)
{
    if (g != placa || hecho) return;
    if (!(dir == 0x108000u || dir - 0x108020u < 8u || dir - 0x108040u < 0x10u || dir - 0x108060u < 0x20u || dir == 0x18FA00u))
        return;
    if (mascara == 0xFFFF) suceso('W', dir, dato, 2);
    else if (mascara == 0x00FF) suceso('W', dir + 1, dato, 1);
    else suceso('W', dir, (u16)(dato >> 8), 1);
}

void xmen_oraculo_audio(Xmen *g, u16 dir, u8 dato, u64 t)
{
    if (g != placa || hecho) return;
    fprintf(f, "W %llu audio %04x %02x\n", (unsigned long long)(cuadros && t < entrada_t ? cuadros - 1u : cuadros),
            (unsigned)dir, (unsigned)dato);
}

void xmen_oraculo_vblank(Xmen *g)
{
    if (g == placa) memcpy(zram_vblank, g->son.ram, sizeof zram_vblank);
}
