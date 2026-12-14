/*
 * Volcado por cuadro del oráculo (formato v1). Ver ss_oraculo.h y docs/ORACULO.md de arcade-recomp.
 */
#include <stdio.h>
#include <string.h>

#include "ss.h"
#include "ss_io.h"
#include "ss_oraculo.h"

int ss_oraculo_activo;

/* Las dos pilas del 68000 están en medio de la RAM (0x104000): la de usuario acaba en 0x104C00 y la de supervisor en
 * 0x104E00 (vector 0), con 0x200 bytes cada una. La RAM sin pilas son dos tramos, por debajo y por encima. */
#define RAM_BAJA_TAM   0xA00u   /* 0x104000-0x1049FF */
#define RAM_ALTA_DESDE 0xE00u   /* 0x104E00-0x107FFF */

static FILE *f;
static Ss *placa;            /* la única placa que escribe en el volcado */
static uint64_t cuadros;     /* entradas a la IRQ ya tomadas */
static uint64_t maximo;      /* 0 = sin límite */
static int hecho;
static int irq_pendiente;
static u8 zram_vblank[sizeof ((Ss *)0)->zram];   /* RAM del Z80 al empezar el último vblank */

static uint32_t adler32(const u8 *b, size_t n)
{
    uint32_t a = 1, s = 0;
    for (size_t i = 0; i < n; i++) {
        a = (a + b[i]) % 65521u;
        s = (s + a) % 65521u;
    }
    return (s << 16) | a;
}

int ss_oraculo_abrir(Ss *g, const char *ruta, const char *set, uint64_t max_cuadros)
{
    f = fopen(ruta, "wb");               /* binario: LF también en Windows, como pide el formato */
    if (!f) return -1;
    placa = g;
    cuadros = 0;
    maximo = max_cuadros;
    hecho = 0;
    irq_pendiente = 0;
    ss_oraculo_activo = 1;
    fprintf(f,
            "# oraculo 1\n# juego ssriders\n# set %s\n# emisor recomp ssrun\n# hash adler32\n"
            "# region ram main 104000 4000\n# region spr main 180000 4000\n# region pal main 140000 1000\n"
            "# region zram audio f000 800\n"
            "# region ram_baja_sin_pila main 104000 a00\n# region ram_alta_sin_pila main 104e00 3200\n"
            "# nota las pilas (USP 104c00 y SSP 104e00, 200 bytes cada una) quedan fuera de las dos regiones *_sin_pila: "
            "dependen del punto exacto donde llega la IRQ\n"
            "# observa W main 5c0600 5c0605\n# observa W audio f800 f801\n# observa W audio fa00 fa2f\n"
            "# observa W audio fc00 fc00\n",
            set);
    return 0;
}

void ss_oraculo_cerrar(void)
{
    if (!f) return;
    fprintf(f, "# fin cuadros %llu fotogramas %llu\n", (unsigned long long)cuadros,
            (unsigned long long)(placa ? placa->cuadros : 0));
    fclose(f);
    f = NULL;
    placa = NULL;
    ss_oraculo_activo = 0;
}

int ss_oraculo_hecho(void) { return hecho; }

void ss_oraculo_vblank(Ss *g)
{
    if (g == placa) memcpy(zram_vblank, g->zram, sizeof zram_vblank);
}

void ss_oraculo_irq(Ss *g, int nivel)
{
    if (g == placa && nivel == 4) irq_pendiente = 1;
}

void ss_oraculo_despues(Ss *g)
{
    if (g != placa || !irq_pendiente) return;
    irq_pendiente = 0;
    if (hecho) return;
    if (maximo && cuadros >= maximo) { hecho = 1; return; }
    cuadros++;
    fprintf(f, "H %llu %08x %08x %08x %08x %08x %08x\n", (unsigned long long)cuadros,
            (unsigned)adler32(g->ram, sizeof g->ram), (unsigned)adler32(g->spr, sizeof g->spr),
            (unsigned)adler32(g->pal, sizeof g->pal), (unsigned)adler32(zram_vblank, sizeof zram_vblank),
            (unsigned)adler32(g->ram, RAM_BAJA_TAM), (unsigned)adler32(g->ram + RAM_ALTA_DESDE, sizeof g->ram - RAM_ALTA_DESDE));
}

void ss_oraculo_w68k(Ss *g, u32 a, u16 dato, u16 lanes)
{
    if (g != placa || hecho || a < 0x5C0600u || a > 0x5C0605u) return;
    if (lanes == SS_LANE_PALABRA)
        fprintf(f, "W %llu main %06x %04x\n", (unsigned long long)cuadros, (unsigned)a, (unsigned)dato);
    else if (lanes == SS_LANE_IMPAR)
        fprintf(f, "W %llu main %06x %02x\n", (unsigned long long)cuadros, (unsigned)(a + 1), (unsigned)(dato & 0xFF));
    else
        fprintf(f, "W %llu main %06x %02x\n", (unsigned long long)cuadros, (unsigned)a, (unsigned)(dato >> 8));
}

void ss_oraculo_wz80(Ss *g, u16 a, u8 v)
{
    if (g != placa || hecho) return;
    if (a == 0xF800u || a == 0xF801u || (a >= 0xFA00u && a <= 0xFA2Fu) || a == 0xFC00u)
        fprintf(f, "W %llu audio %04x %02x\n", (unsigned long long)cuadros, (unsigned)a, (unsigned)v);
}
