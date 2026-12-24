/*
 * Pruebas del K053246/K053247 común: DMA, lectura de la ROM, dibujo con prioridad, sombra, volteo y zoom, con una ROM
 * inventada.
 *
 *   clang -std=c99 -Wall -Wextra -o test_k053247 test_k053247.c k053247.c && ./test_k053247
 */
#include <stdio.h>
#include <string.h>

#include "k053247.h"

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

static K053247 k;
static uint8_t rom[0x10000];              /* 512 tiles de 16x16, 128 bytes cada uno */
static uint8_t spr[0x1000];

#define ANCHO 128
#define ALTO 128
static uint16_t pens[ANCHO * ALTO];
static uint8_t prio[ANCHO * ALTO];

/* La función de un juego de prueba: el color es el atributo y la máscara la da el contexto */
static void sprite_prueba(const void *ctx, int attr, uint32_t *pmask, int *color)
{
    *pmask = *(const uint32_t *)ctx;
    *color = attr & 0x1F;
}

/* Llena el tile con una pluma */
static void llenar(int tile, int pluma)
{
    memset(rom + tile * 128, pluma << 4 | pluma, 128);
}

/* Cada columna del tile con su pluma: la columna x, la pluma (x % 15) + 1 */
static void columnas(int tile)
{
    static const int nibble[16] = { 2, 3, 0, 1, 6, 7, 4, 5, 10, 11, 8, 9, 14, 15, 12, 13 };
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            int n = nibble[x], pluma = x % 15 + 1;
            rom[tile * 128 + y * 8 + n / 2] |= (uint8_t)((n & 1) ? pluma : pluma << 4);
        }
}

static void palabra(int sprite, int w, int v)
{
    spr[sprite * 16 + w * 2] = (uint8_t)(v >> 8);
    spr[sprite * 16 + w * 2 + 1] = (uint8_t)v;
}

/* Un sprite de 16x16 activo, con prioridad pri, en (x, y) de pantalla (los desplazamientos de k son 0) */
static void sprite(int i, int pri, int x, int y, int codigo, int attr)
{
    palabra(i, 0, 0x8000 | pri);
    palabra(i, 1, codigo);
    palabra(i, 2, (1024 - (y + 8)) & 0x3FF);
    palabra(i, 3, (x + 8) & 0x3FF);
    palabra(i, 4, 0x40);                   /* zoom 1:1 */
    palabra(i, 5, 0x40);
    palabra(i, 6, attr);
}

static void preparar(void)
{
    memset(&k, 0, sizeof k);
    memset(spr, 0, sizeof spr);
    memset(rom, 0, sizeof rom);
    k.rom = rom;
    k.rom_mask = sizeof rom - 1;
}

static void dibujar(uint32_t pmask, int prio_inicial)
{
    memset(pens, 0, sizeof pens);
    memset(prio, prio_inicial, sizeof prio);
    k053247_dma(&k, spr);
    k053247_draw(&k, pens, prio, ANCHO, 0, ANCHO, 0, ALTO, sprite_prueba, &pmask, 0);
}

static void t_dma(void)
{
    preparar();
    palabra(0, 0, 0x8000);                 /* activo pero con prioridad 0: no pasa */
    palabra(1, 0, 0x0005);                 /* inactivo */
    sprite(2, 5, 0, 0, 7, 0);
    sprite(9, 3, 0, 0, 8, 0);
    k053247_dma(&k, spr);
    CHECK(k.objram[0] == 0x8005 && k.objram[1] == 7 && k.objram[8] == 0x8003 && k.objram[9] == 8, "los activos, seguidos");
    CHECK(k.objram[16] == 0 && k.objram[255 * 8] == 0, "y el resto apagados");
}

static void t_registros_y_rom(void)
{
    preparar();
    k053246_write(&k, 5, 0x10);
    CHECK(k053246_irq_enabled(&k), "IRQ");
    rom[0x46] = 0x5A;
    rom[0x47] = 0x6B;
    k053246_write(&k, 4, 0x23);
    CHECK(k053246_read(&k, 0) == 0, "sin OBJCHA no se lee la ROM");
    k.objcha = 1;
    CHECK(k053246_read(&k, 0) == 0x6B && k053246_read(&k, 1) == 0x5A, "lee la ROM: %02x %02x", k053246_read(&k, 0),
          k053246_read(&k, 1));
    k.dx = 3;
    k.dy = 4;
    k053247_reset(&k);
    CHECK(k.regs[4] == 0 && k.objcha == 0 && k.dx == 3 && k.dy == 4 && k.rom == rom, "reset");
}

static void t_dibujo(void)
{
    preparar();
    llenar(0, 2);
    sprite(0, 1, 40, 30, 0, 0x0003);
    dibujar(0, 0);
    CHECK(pens[30 * ANCHO + 40] == 3 * 16 + 2 && pens[45 * ANCHO + 55] == 3 * 16 + 2, "16x16 en (40, 30): %04x",
          pens[30 * ANCHO + 40]);
    CHECK(pens[30 * ANCHO + 39] == 0 && pens[46 * ANCHO + 40] == 0 && pens[30 * ANCHO + 56] == 0, "y no más");
    CHECK(prio[30 * ANCHO + 40] == 31, "marca el búfer de prioridad");

    dibujar(1u << 2, 2);                    /* la máscara tapa lo que está sobre prioridad 2 */
    CHECK(pens[30 * ANCHO + 40] == 0, "tapado por la prioridad");
    dibujar(1u << 2, 1);
    CHECK(pens[30 * ANCHO + 40] == 3 * 16 + 2, "no tapado");

    /* De dos sprites encimados gana el de menor valor de prioridad de hardware (se dibuja primero y marca 31) */
    preparar();
    llenar(0, 2);
    llenar(1, 4);
    sprite(0, 1, 40, 30, 0, 1);
    sprite(1, 9, 40, 30, 1, 2);
    dibujar(0, 0);
    CHECK(pens[30 * ANCHO + 40] == 1 * 16 + 2, "gana el de prioridad de hardware 1: %04x", pens[30 * ANCHO + 40]);

    /* Sombra: la pluma 15 de un sprite con el atributo de sombra no pinta, marca */
    preparar();
    llenar(0, 15);
    sprite(0, 1, 40, 30, 0, 0x0400);
    dibujar(0, 0);
    CHECK(pens[30 * ANCHO + 40] == PEN_SHADOW && (prio[30 * ANCHO + 40] & 0x80), "sombra: %04x", pens[30 * ANCHO + 40]);

    /* Zoom a la mitad: 8x8 en lugar de 16x16, centrado en el mismo punto */
    preparar();
    llenar(0, 2);
    sprite(0, 1, 40, 30, 0, 0);
    palabra(0, 4, 0x80);
    palabra(0, 5, 0x80);
    dibujar(0, 0);
    int n = 0;
    for (int i = 0; i < ANCHO * ALTO; i++)
        if (pens[i]) n++;
    CHECK(n == 64 && pens[34 * ANCHO + 44] == 2, "zoom 1:2: %d píxeles", n);
}

/* Los dos muestreos de un sprite con zoom: 16 columnas del tile en 12 puntos */
static void t_muestreo(void)
{
    for (int mame = 0; mame < 2; mame++) {
        preparar();
        k.muestreo_mame = (uint8_t)mame;
        columnas(0);
        sprite(0, 1, 40, 30, 0, 0);
        palabra(0, 4, 85);                  /* 12 puntos de alto y de ancho, con la esquina en (42, 32) */
        palabra(0, 5, 85);
        dibujar(0, 0);
        const uint16_t *fila = pens + 32 * ANCHO + 42;
        CHECK(fila[0] == 1 && fila[3] == (mame ? 4 : 5), "muestreo %d: %d %d", mame, fila[0], fila[3]);
        palabra(0, 0, 0x8000 | 0x1000 | 1); /* volteado en horizontal */
        dibujar(0, 0);
        CHECK(fila[0] == (mame ? 15 : 1), "muestreo %d volteado: %d", mame, fila[0]);
        k053247_reset(&k);
        CHECK(k.muestreo_mame == mame, "el muestreo sobrevive al reset");
    }
}

int main(void)
{
    t_dma();
    t_registros_y_rom();
    t_dibujo();
    t_muestreo();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
