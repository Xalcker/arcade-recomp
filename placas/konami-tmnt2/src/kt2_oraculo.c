/*
 * Volcado por cuadro del oráculo (formato v1). Ver kt2_oraculo.h y docs/ORACULO.md.
 */
#include <stdio.h>
#include <string.h>

#include "kt2_io.h"
#include "kt2_oraculo.h"

int kt2_oraculo_activo;

/* Los tramos de la RAM principal sin el contexto de la CPU interrumpida (ver el kt2_juego.h de cada juego) */
static const struct { u32 desde, tam; } regiones[] = KT2_ORACULO_REGIONES;

static FILE *f;
static Kt2 *placa;           /* la única placa que escribe en el volcado */
static uint64_t cuadros;     /* entradas a la IRQ ya tomadas */
static uint64_t maximo;      /* 0 = sin límite */
static int hecho;
static int irq_pendiente;
#ifdef KT2_ORACULO_LECTURAS
static unsigned lecturas;
#endif
static u8 zram_vblank[sizeof ((Kt2 *)0)->zram];   /* RAM del Z80 al empezar el último vblank */

static uint32_t adler32(const u8 *b, size_t n)
{
    uint32_t a = 1, s = 0;
    for (size_t i = 0; i < n; i++) {
        a = (a + b[i]) % 65521u;
        s = (s + a) % 65521u;
    }
    return (s << 16) | a;
}

int kt2_oraculo_abrir(Kt2 *g, const char *ruta, const char *set, uint64_t max_cuadros)
{
    f = fopen(ruta, "wb");               /* binario: LF también en Windows, como pide el formato */
    if (!f) return -1;
    placa = g;
    cuadros = 0;
    maximo = max_cuadros;
    hecho = 0;
    irq_pendiente = 0;
#ifdef KT2_ORACULO_LECTURAS
    lecturas = 0;
#endif
    kt2_oraculo_activo = 1;
    kt2_oraculo_cabecera(f, g, set);
    return 0;
}

void kt2_oraculo_cerrar(void)
{
    if (!f) return;
    fprintf(f, "# fin cuadros %llu fotogramas %llu\n", (unsigned long long)cuadros,
            (unsigned long long)(placa ? placa->cuadros : 0));
    fclose(f);
    f = NULL;
    placa = NULL;
    kt2_oraculo_activo = 0;
}

int kt2_oraculo_hecho(void) { return hecho; }

static const char *dir_binarios;
void kt2_oraculo_binarios(const char *carpeta) { dir_binarios = carpeta; }

static void escribir_binario(const Kt2 *g)
{
    char ruta[600];
    snprintf(ruta, sizeof ruta, "%s/cuadro_%05llu.bin", dir_binarios, (unsigned long long)cuadros);
    FILE *b = fopen(ruta, "wb");
    if (!b) return;
    fwrite(g->ram, 1, sizeof g->ram, b);
    fwrite(g->spr, 1, sizeof g->spr, b);
    fwrite(g->pal, 1, sizeof g->pal, b);
    fwrite(zram_vblank, 1, sizeof zram_vblank, b);
    fclose(b);
}

void kt2_oraculo_vblank(Kt2 *g)
{
    if (g == placa) memcpy(zram_vblank, g->zram, sizeof zram_vblank);
}

void kt2_oraculo_irq(Kt2 *g, int nivel)
{
    if (g == placa && nivel == 4) irq_pendiente = 1;
}

void kt2_oraculo_despues(Kt2 *g)
{
    if (g != placa || !irq_pendiente) return;
    irq_pendiente = 0;
    if (hecho) return;
    if (maximo && cuadros >= maximo) { hecho = 1; return; }
    cuadros++;
    fprintf(f, "H %llu %08x %08x %08x %08x", (unsigned long long)cuadros, (unsigned)adler32(g->ram, sizeof g->ram),
            (unsigned)adler32(g->spr, sizeof g->spr), (unsigned)adler32(g->pal, sizeof g->pal),
            (unsigned)adler32(zram_vblank, sizeof zram_vblank));
    for (size_t i = 0; i < sizeof regiones / sizeof regiones[0]; i++)
        fprintf(f, " %08x", (unsigned)adler32(g->ram + regiones[i].desde, regiones[i].tam));
    fputc('\n', f);
    if (dir_binarios) escribir_binario(g);
}

void kt2_oraculo_w68k(Kt2 *g, u32 a, u16 dato, u16 lanes)
{
    if (g != placa || hecho || !KT2_ORACULO_OBSERVA(a)) return;
    if (lanes == KT2_LANE_PALABRA)
        fprintf(f, "W %llu main %06x %04x\n", (unsigned long long)cuadros, (unsigned)a, (unsigned)dato);
    else if (lanes == KT2_LANE_IMPAR)
        fprintf(f, "W %llu main %06x %02x\n", (unsigned long long)cuadros, (unsigned)(a + 1), (unsigned)(dato & 0xFF));
    else
        fprintf(f, "W %llu main %06x %02x\n", (unsigned long long)cuadros, (unsigned)a, (unsigned)(dato >> 8));
}

void kt2_oraculo_wz80(Kt2 *g, u16 a, u8 v)
{
    if (g != placa || hecho) return;
    if (a == 0xF800u || a == 0xF801u || (a >= 0xFA00u && a <= 0xFA2Fu) || a == 0xFC00u)
        fprintf(f, "W %llu audio %04x %02x\n", (unsigned long long)cuadros, (unsigned)a, (unsigned)v);
}

#ifdef KT2_ORACULO_LECTURAS
void kt2_oraculo_r68k(Kt2 *g, u32 a, u16 valor, int bytes)
{
    a &= 0xFFFFFFu;
    if (g != placa || hecho || a < 0x1C0100u || a > 0x1C0103u || lecturas >= KT2_ORACULO_LECTURAS) return;
    lecturas++;
    if (bytes == 2) fprintf(f, "R %llu main %06x %04x\n", (unsigned long long)cuadros, (unsigned)a, (unsigned)valor);
    else            fprintf(f, "R %llu main %06x %02x\n", (unsigned long long)cuadros, (unsigned)a, (unsigned)(valor & 0xFF));
}
#endif
