/*
 * Las pruebas del HD6301.
 *
 *   test_hd6301 PROGRAMA.bin SALIDA      corre el programa inventado (programa_hd6301.py) y anota sus accesos, como programa_hd6301.lua en MAME
 *   test_hd6301 --ciclos                 lo que tarda cada código que existe
 *   test_hd6301                          las interrupciones y las esperas, que en ese programa no caben
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "banco.h"

#define BANCO 0x2000u

static Banco g;

static int es_ram(uint16_t a) { return (a >= 0x40 && a < 0x140) || (a >= 0x8000 && a < 0x8200); }
static void anotar(char que, uint16_t a, uint8_t v)
{
    if (g.anota && g.marca && !g.fin && es_ram(a)) fprintf(g.anota, "%c %04x %02x %llu\n", que, a, v, (unsigned long long)(g.cyc - g.inicio));
}

uint8_t hd6301_leer(Banco *b, uint16_t a)
{
    anotar('R', a, b->mem[a]);
    return b->mem[a];
}

void hd6301_escribir(Banco *b, uint16_t a, uint8_t v)
{
    if (!es_ram(a)) return;
    if (a == 0x81FE && !b->marca) {
        b->marca = 1;
        b->inicio = b->cyc;
        if (b->anota) fprintf(b->anota, "inicio %llu\n", (unsigned long long)b->cyc);
    }
    if (a == 0x81F0 && v < b->cuantos) memcpy(b->mem + 0xC000, b->bancos + v * BANCO, BANCO);
    anotar('W', a, v);
    b->mem[a] = v;
    if (a == 0x81FA) b->fin = 1;
}

static int correr(const char *programa, const char *salida)
{
    static uint8_t imagen[64 * 0x2000];
    FILE *f = fopen(programa, "rb");
    const size_t n = f ? fread(imagen, 1, sizeof imagen, f) : 0;
    if (f) fclose(f);
    if (n < 2 * BANCO || n % BANCO || !(g.anota = fopen(salida, "wb"))) return 1;
    g.bancos = imagen;
    g.cuantos = (int)(n / BANCO) - 1;
    memcpy(g.mem + 0xE000, imagen + n - BANCO, BANCO);
    hd6301_reiniciar(&g);
    while (!g.fin && g.cyc < 100000000u) hd6301_paso(&g);
    fclose(g.anota);
    printf("%llu ciclos\n", (unsigned long long)g.cyc);
    return !g.fin;
}

/* --- Las interrupciones --- */

static int hechas, fallos;
#define OK(c) do { hechas++; if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static void preparar(const uint8_t *codigo, size_t n)
{
    static const uint8_t VECTORES[] = { 0xC1, 0x00, 0xC2, 0x00, 0xC3, 0x00, 0xC0, 0x00 };      /* IRQ1, SWI, NMI y reset */
    memset(&g, 0, sizeof g);
    memset(g.mem + 0xC000, 0x01, 0x4000);
    memcpy(g.mem + 0xC000, codigo, n);
    memcpy(g.mem + 0xFFF8, VECTORES, sizeof VECTORES);
    hd6301_reiniciar(&g);
    g.cpu.s = 0x0100;
    g.cpu.a = 0x12, g.cpu.b = 0x34, g.cpu.x = 0x5678;
}
#define PREPARAR(...) do { static const uint8_t c[] = { __VA_ARGS__ }; preparar(c, sizeof c); } while (0)

static void las_interrupciones(void)
{
    PREPARAR(0x01);
    OK(g.cpu.pc == 0xC000 && g.cpu.cc == 0xD0 && !hd6301_atender(&g));
    g.cpu.irq = 1;
    OK(!hd6301_atender(&g));                    /* cerrada */
    hd6301_linea_nmi(&g.cpu, 1);
    OK(hd6301_atender(&g) && g.cpu.pc == 0xC300 && g.cyc == 12 && g.cpu.s == 0x00F9 && (g.cpu.cc & HD_I));
    static const uint8_t APILADO[] = { 0xD0, 0x34, 0x12, 0x56, 0x78, 0xC0, 0x00 };
    OK(!memcmp(g.mem + 0x00FA, APILADO, sizeof APILADO));
    hd6301_linea_nmi(&g.cpu, 1);
    OK(!hd6301_atender(&g));                    /* va por flanco */
    hd6301_linea_nmi(&g.cpu, 0);
    hd6301_linea_nmi(&g.cpu, 1);
    OK(hd6301_atender(&g));
}

/* CLI y TAP: la que sigue va antes de la interrupción que abren */
static void al_abrir(void)
{
    PREPARAR(0x0E, 0x08, 0x08);                 /* CLI / INX / INX */
    g.cpu.irq = 1;
    hd6301_paso(&g);
    OK(g.cpu.x == 0x5679 && g.cpu.pc == 0xC100 && g.cyc == 1 + 1 + 12 && g.mem[0x0100] == 0x02);
    PREPARAR(0x0E, 0x08);
    g.cpu.irq = 1;
    g.cpu.cc = 0xC0;                            /* ya estaban abiertas: nadie las había mirado */
    hd6301_paso(&g);
    OK(g.cpu.x == 0x5678 && g.cpu.pc == 0xC100);
    PREPARAR(0x06, 0x08);                       /* TAP con I cerrada / INX */
    g.cpu.irq = 1;
    g.cpu.a = 0x10;
    hd6301_paso(&g);
    OK(g.cpu.x == 0x5679 && g.cpu.pc == 0xC002 && g.cyc == 2);
}

static void las_esperas(void)
{
    PREPARAR(0x3E, 0x08);                       /* WAI apila antes de parar */
    g.cpu.cc = 0xC0;
    hd6301_paso(&g);
    OK(g.cpu.espera == HD_EN_WAI && g.cyc == 9 && g.cpu.s == 0x00F9);
    hd6301_paso(&g);
    OK(g.cyc == 10 && !hd6301_atender(&g));
    g.cpu.irq = 1;
    OK(hd6301_atender(&g) && !g.cpu.espera && g.cpu.pc == 0xC100 && g.cyc == 14 && g.cpu.s == 0x00F9);

    PREPARAR(0x1A, 0x08);                       /* SLP despierta con las interrupciones cerradas, y sigue */
    hd6301_paso(&g);
    OK(g.cpu.espera == HD_EN_SLP && g.cyc == 4 && g.cpu.s == 0x0100);
    g.cpu.irq = 1;
    OK(!hd6301_atender(&g) && !g.cpu.espera && g.cpu.pc == 0xC001);
}

static void lo_que_no_existe(void)
{
    PREPARAR(0x01, 0x00);
    g.mem[0xFFEE] = 0xC4;
    hd6301_paso(&g);
    OK(!g.cpu.ilegal);
    hd6301_paso(&g);
    OK(g.cpu.ilegal && g.cpu.ilegal_pc == 0xC001 && g.cpu.pc >> 8 == 0xC4 && g.mem[0x0100] == 0x01 && g.mem[0x00FF] == 0xC0);
}

int main(int argc, char **argv)
{
    if (argc == 3) return correr(argv[1], argv[2]);
    if (argc == 2 && !strcmp(argv[1], "--ciclos")) {
        for (int i = 0; i < 256; i++) if (hd6301_ciclos[i]) printf("%02X %d\n", (unsigned)i, hd6301_ciclos[i]);
        return 0;
    }
    las_interrupciones();
    al_abrir();
    las_esperas();
    lo_que_no_existe();
    printf("%d comprobaciones, %d fallos\n", hechas, fallos);
    return fallos != 0;
}
