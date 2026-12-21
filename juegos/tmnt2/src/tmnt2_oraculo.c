/*
 * Volcado por cuadro del oráculo (formato v1). Ver tmnt2_oraculo.h y docs/ORACULO.md.
 */
#include <stdio.h>
#include <string.h>

#include "tmnt2_io.h"
#include "tmnt2_oraculo.h"

int tmnt2_oraculo_activo;

/* El contexto de la CPU interrumpida depende del punto exacto donde llega la IRQ (en qué instrucción del bucle de espera) y se
 * deja fuera de las regiones *_sin_pila. Comparando la RAM de MAME y la de aquí en 1500 entradas a la IRQ, solo se separan:
 *   - 0x104AFB-0x104AFF: el SR y el PC que apila la IRQ en la pila de supervisor (SSP en 0x104B00, vector 0);
 *   - 0x1048F3-0x1048FF: el fondo de la pila de usuario (USP en 0x104900 al entrar en la IRQ), datos de llamadas anteriores;
 *   - 0x104443 y 0x10447B (en 1 a 4 de cada 600 cuadros, ±1): el byte bajo de D0 y de A6 en el área donde el manejador guarda
 *     los registros de la CPU interrumpida con su primer MOVEM.L d0-d7/a0-a6,($104440): 0x104440-0x10447B.
 * Se deja fuera 0x200 bytes por pila, como en Sunset (0x104700-0x104AFF), y el área de los registros guardados: la RAM sin
 * contexto son tres tramos, por debajo, en medio y por encima. */
#define RAM_BAJA_TAM    0x440u   /* 0x104000-0x10443F */
#define RAM_MEDIA_DESDE 0x47Cu   /* 0x10447C-0x1046FF */
#define RAM_MEDIA_TAM   0x284u
#define RAM_ALTA_DESDE  0xB00u   /* 0x104B00-0x107FFF */
#define LECTURAS_MAX   64u      /* «primeras 64» de R main 1c0100-1c0103 */

static FILE *f;
static Tmnt2 *placa;         /* la única placa que escribe en el volcado */
static uint64_t cuadros;     /* entradas a la IRQ ya tomadas */
static uint64_t maximo;      /* 0 = sin límite */
static int hecho;
static int irq_pendiente;
static unsigned lecturas;
static u8 zram_vblank[sizeof ((Tmnt2 *)0)->zram];   /* RAM del Z80 al empezar el último vblank */

static uint32_t adler32(const u8 *b, size_t n)
{
    uint32_t a = 1, s = 0;
    for (size_t i = 0; i < n; i++) {
        a = (a + b[i]) % 65521u;
        s = (s + a) % 65521u;
    }
    return (s << 16) | a;
}

int tmnt2_oraculo_abrir(Tmnt2 *g, const char *ruta, const char *set, uint64_t max_cuadros)
{
    f = fopen(ruta, "wb");               /* binario: LF también en Windows, como pide el formato */
    if (!f) return -1;
    placa = g;
    cuadros = 0;
    maximo = max_cuadros;
    hecho = 0;
    irq_pendiente = 0;
    lecturas = 0;
    tmnt2_oraculo_activo = 1;
    u32 irq = ((u32)g->rom[0x70] << 24) | ((u32)g->rom[0x71] << 16) | ((u32)g->rom[0x72] << 8) | g->rom[0x73];
    fprintf(f, "# oraculo 1\n# juego tmnt2\n# set %s\n# emisor recomp tmnt2run\n# irq main %06x\n# hash adler32\n", set, (unsigned)irq);
    fprintf(f, "# region ram main 104000 4000\n# region spr main 180000 4000\n# region pal main 140000 1000\n# region zram audio f000 800\n");
    fprintf(f, "# region ram_baja_sin_pila main 104000 %x\n# region ram_media_sin_pila main %x %x\n# region ram_alta_sin_pila main %x %x\n",
            (unsigned)RAM_BAJA_TAM, (unsigned)(0x104000u + RAM_MEDIA_DESDE), (unsigned)RAM_MEDIA_TAM,
            (unsigned)(0x104000u + RAM_ALTA_DESDE), (unsigned)(0x4000u - RAM_ALTA_DESDE));
    fprintf(f, "# nota las pilas (USP 104900 y SSP 104b00, 200 bytes cada una) y los registros que guarda el manejador de la IRQ "
               "(104440-10447b) quedan fuera de las tres regiones *_sin_pila: dependen del punto exacto donde llega la IRQ\n");
    fprintf(f, "# entrada moneda 1 en los fotogramas 100-102 de cada 500, P1 con la regla de la ficha\n");
    fprintf(f, "# observa W main 5c0600 5c0605\n# observa W main 1c0200 1c0201\n# observa W main 1c0300 1c0301\n");
    fprintf(f, "# observa W audio f800 f801\n# observa W audio fa00 fa2f\n# observa W audio fc00 fc00\n");
    fprintf(f, "# observa R main 1c0100 1c0103 primeras %u\n", LECTURAS_MAX);
    return 0;
}

void tmnt2_oraculo_cerrar(void)
{
    if (!f) return;
    fprintf(f, "# fin cuadros %llu fotogramas %llu\n", (unsigned long long)cuadros,
            (unsigned long long)(placa ? placa->cuadros : 0));
    fclose(f);
    f = NULL;
    placa = NULL;
    tmnt2_oraculo_activo = 0;
}

int tmnt2_oraculo_hecho(void) { return hecho; }

static const char *dir_binarios;
void tmnt2_oraculo_binarios(const char *carpeta) { dir_binarios = carpeta; }

static void escribir_binario(const Tmnt2 *g)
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

void tmnt2_oraculo_vblank(Tmnt2 *g)
{
    if (g == placa) memcpy(zram_vblank, g->zram, sizeof zram_vblank);
}

void tmnt2_oraculo_irq(Tmnt2 *g, int nivel)
{
    if (g == placa && nivel == 4) irq_pendiente = 1;
}

void tmnt2_oraculo_despues(Tmnt2 *g)
{
    if (g != placa || !irq_pendiente) return;
    irq_pendiente = 0;
    if (hecho) return;
    if (maximo && cuadros >= maximo) { hecho = 1; return; }
    cuadros++;
    fprintf(f, "H %llu %08x %08x %08x %08x %08x %08x %08x\n", (unsigned long long)cuadros, (unsigned)adler32(g->ram, sizeof g->ram),
            (unsigned)adler32(g->spr, sizeof g->spr), (unsigned)adler32(g->pal, sizeof g->pal),
            (unsigned)adler32(zram_vblank, sizeof zram_vblank), (unsigned)adler32(g->ram, RAM_BAJA_TAM),
            (unsigned)adler32(g->ram + RAM_MEDIA_DESDE, RAM_MEDIA_TAM),
            (unsigned)adler32(g->ram + RAM_ALTA_DESDE, sizeof g->ram - RAM_ALTA_DESDE));
    if (dir_binarios) escribir_binario(g);
}

void tmnt2_oraculo_w68k(Tmnt2 *g, u32 a, u16 dato, u16 lanes)
{
    if (g != placa || hecho) return;
    int observada = (a >= 0x5C0600u && a <= 0x5C0605u) || a == 0x1C0200u || a == 0x1C0300u;
    if (!observada) return;
    if (lanes == T2_LANE_PALABRA)
        fprintf(f, "W %llu main %06x %04x\n", (unsigned long long)cuadros, (unsigned)a, (unsigned)dato);
    else if (lanes == T2_LANE_IMPAR)
        fprintf(f, "W %llu main %06x %02x\n", (unsigned long long)cuadros, (unsigned)(a + 1), (unsigned)(dato & 0xFF));
    else
        fprintf(f, "W %llu main %06x %02x\n", (unsigned long long)cuadros, (unsigned)a, (unsigned)(dato >> 8));
}

void tmnt2_oraculo_wz80(Tmnt2 *g, u16 a, u8 v)
{
    if (g != placa || hecho) return;
    if (a == 0xF800u || a == 0xF801u || (a >= 0xFA00u && a <= 0xFA2Fu) || a == 0xFC00u)
        fprintf(f, "W %llu audio %04x %02x\n", (unsigned long long)cuadros, (unsigned)a, (unsigned)v);
}

void tmnt2_oraculo_r68k(Tmnt2 *g, u32 a, u16 valor, int bytes)
{
    a &= 0xFFFFFFu;
    if (g != placa || hecho || a < 0x1C0100u || a > 0x1C0103u || lecturas >= LECTURAS_MAX) return;
    lecturas++;
    if (bytes == 2) fprintf(f, "R %llu main %06x %04x\n", (unsigned long long)cuadros, (unsigned)a, (unsigned)valor);
    else            fprintf(f, "R %llu main %06x %02x\n", (unsigned long long)cuadros, (unsigned)a, (unsigned)(valor & 0xFF));
}
