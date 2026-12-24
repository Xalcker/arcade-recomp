/*
 * Pruebas del K052109 común: registros, bancos, scroll, lectura de la ROM de tiles y dibujo, con una ROM inventada.
 *
 *   clang -std=c99 -Wall -Wextra -o test_k052109 test_k052109.c k052109.c && ./test_k052109
 */
#include <stdio.h>
#include <string.h>

#include "k052109.h"

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

static K052109 k;
static uint8_t rom[0x10000];              /* 2048 tiles de 32 bytes */

/* La función de un juego de prueba: el color da 3 bits de código, el banco otros 2; el número de color, sus dos bits altos */
static void tile_prueba(int capa, int banco, int color, uint8_t bajo, uint32_t *codigo, int *colsel)
{
    (void)capa;
    *codigo = (uint32_t)(bajo | ((color & 0x03) << 8) | (banco << 10));
    *colsel = color >> 6;
}

/* Pinta el píxel (x, y) del tile con la pluma dada (4 planos: el byte 0 de la fila es el de menos peso) */
static void pintar(int tile, int x, int y, int pluma)
{
    for (int p = 0; p < 4; p++)
        if (pluma & (1 << p))
            rom[tile * 32 + y * 4 + p] |= (uint8_t)(0x80 >> x);
}

static void preparar(void)
{
    memset(&k, 0, sizeof k);
    memset(rom, 0, sizeof rom);
    k.rom = rom;
    k.rom_mask = sizeof rom - 1;
}

static void t_registros(void)
{
    preparar();
    k052109_write(&k, 0x1D80, 0x21);
    k052109_write(&k, 0x1F00, 0x43);
    CHECK(k.bankreg[0] == 1 && k.bankreg[1] == 2 && k.bankreg[2] == 3 && k.bankreg[3] == 4, "bancos");
    uint8_t b[4];
    k052109_leer_bancos(k.ram, b);
    CHECK(memcmp(b, k.bankreg, 4) == 0, "los bancos se leen igual de la RAM");
    k052109_write(&k, 0x1D00, 0x04);
    CHECK(k.irq_enable == 1, "IRQ");
    k052109_write(&k, 0x1E80, 0xFF);
    CHECK(k.ram[0x1E80] == 7, "el volteo guarda 3 bits");
    k052109_write(&k, 0x1E00, 0x55);
    CHECK(k.romsubbank == 0x55, "sub-banco");
    k052109_write(&k, 0x6000, 0x99);
    CHECK(k052109_read(&k, 0x6000, tile_prueba) == 0, "fuera de la RAM");
    k052109_write(&k, 0x5FFF, 0x99);
    CHECK(k052109_read(&k, 0x5FFF, tile_prueba) == 0x99, "la RAM llega a 0x5FFF");
    k052109_reset(&k);
    CHECK(k.ram[0x5FFF] == 0 && k.bankreg[3] == 0 && k.rom == rom && k.rom_mask == sizeof rom - 1, "reset");
}

static void t_lectura_de_rom(void)
{
    preparar();
    rom[0x140 * 32 + 5] = 0xAB;                /* código 0x140: idx 0x40 y color con los bits bajos 1 */
    k.rmrd = 1;
    k052109_write(&k, 0x1E00, 0x01);
    CHECK(k052109_read(&k, 0x40 << 5 | 5, tile_prueba) == 0xAB, "con RMRD se lee la ROM de tiles: %02x",
          k052109_read(&k, 0x40 << 5 | 5, tile_prueba));
    k.rmrd = 0;
    k052109_write(&k, 0x0805, 0x77);
    CHECK(k052109_read(&k, 0x0805, tile_prueba) == 0x77, "sin RMRD, la RAM");
}

static void t_scroll(void)
{
    preparar();
    uint8_t *ram = k.ram;
    ram[0x1C80] = 0x02 | (0x03 << 3);          /* capa A: bandas de 8; capa B: por línea */
    ram[0x1A00 + 16 * 3] = 0x34;               /* capa A, banda 3 */
    ram[0x1A00 + 16 * 3 + 1] = 0x01;
    ram[0x3A00 + 2 * 200] = 0x56;              /* capa B, línea 200 */
    ram[0x180C] = 9;
    ram[0x380C] = 11;
    k052109_latch_scroll(&k);
    CHECK(k.scroll.mode_row[0] == 1 && k.scroll.mode_row[1] == 2 && !k.scroll.mode_col[0], "modos");
    CHECK(k.scroll.rowx[0][24] == 0x134 && k.scroll.rowx[0][31] == 0x134 && k.scroll.rowx[0][32] == 0, "bandas de 8 líneas");
    CHECK(k.scroll.rowx[1][200] == 0x56 && k.scroll.rowx[1][201] == 0, "por línea");
    CHECK(k.scroll.globy[0] == 9 && k.scroll.globy[1] == 11, "Y global");

    ram[0x1C80] = 0x04;                        /* capa A: por columnas */
    ram[0x1800 + 7] = 99;
    ram[0x1A00] = 0x21;
    k052109_latch_scroll(&k);
    CHECK(k.scroll.mode_col[0] == 1 && k.scroll.mode_row[0] == 0 && k.scroll.coly[0][7] == 99 && k.scroll.globx[0] == 0x21 &&
              k.scroll.rowx[0][255] == 0x21, "columnas y X global");
}

#define ANCHO 64
#define ALTO 32
static uint16_t pens[ANCHO * ALTO];
static uint8_t prio[ANCHO * ALTO];

static void dibujar(int capa, int volteo, int xshift, const uint8_t *valido, int vx0, int vx1)
{
    memset(pens, 0, sizeof pens);
    memset(prio, 0, sizeof prio);
    const K052109Vista v = { k.ram, k.bankreg, &k.scroll, k.rom, k.rom_mask, tile_prueba, volteo, NULL };
    k052109_dibujar(&v, capa, pens, prio, ANCHO, 0, ALTO, ANCHO, 16, 2, xshift, valido, vx0, vx1);
}

static void t_dibujo(void)
{
    preparar();
    pintar(0x105, 0, 0, 9);
    pintar(0x105, 7, 7, 3);
    /* La capa FIX empieza en la columna 96 del mapa (dx = -96): el píxel 0 de la pantalla es la columna 12 de tiles */
    k.ram[0x0000 + 12] = 0x41;                 /* atributo: color 1 en el código (bit 0) y 1 en el número de color (bit 6) */
    k.ram[0x2000 + 12] = 0x05;
    k052109_latch_scroll(&k);
    dibujar(0, 0, 0, NULL, 0, 0);
    CHECK(pens[0] == (17 * 16 + 9) && prio[0] == 2, "pluma %04x", pens[0]);
    CHECK(pens[7 * ANCHO + 7] == (17 * 16 + 3), "la otra esquina del tile: %04x", pens[7 * ANCHO + 7]);
    CHECK(pens[1] == 0 && prio[1] == 0, "la pluma 0 es transparente");

    /* Volteo vertical del tile: color con el bit 1 y 0x1E80 con el bit 2 (el 0x1C00 deja el color sin tocar) */
    k.ram[0x1C00] = 0x40;
    k.ram[0x0000 + 12] = 0x43;
    pintar(0x305, 0, 7, 5);
    k.ram[0x1E80] = 0x04;
    dibujar(0, 0, 0, NULL, 0, 0);
    CHECK(pens[0] == (17 * 16 + 5), "tile volteado: %04x", pens[0]);

    /* Pantalla ancha: los tiles no válidos fuera de [vx0, vx1) no se dibujan */
    preparar();
    pintar(1, 0, 0, 1);
    for (int i = 0; i < 64; i++) { k.ram[0x0800 + i] = 0; k.ram[0x2800 + i] = 1; }
    k052109_latch_scroll(&k);
    static uint8_t valido[2048];
    dibujar(1, 0, 8, valido, 16, 32);
    int fuera = 0, dentro = 0;
    for (int x = 0; x < ANCHO; x++)
        if (pens[x]) { if (x >= 16 && x < 32) dentro++; else fuera++; }
    CHECK(dentro > 0 && fuera == 0, "máscara de márgenes: %d dentro, %d fuera", dentro, fuera);
    dibujar(1, 0, 8, NULL, 0, 0);
    fuera = 0;
    for (int x = 32; x < ANCHO; x++)
        if (pens[x]) fuera++;
    CHECK(fuera > 0, "sin máscara se dibujan todos");
}

/* X-Men: el byte alto del código sale de la RAM extra del chip (0x4000) */
static void t_codigo_alto(void)
{
    preparar();
    pintar(0x105, 0, 0, 2);
    pintar(0x305, 0, 0, 7);
    k.ram[0x0000 + 12] = 0x41;
    k.ram[0x2000 + 12] = 0x05;
    k052109_write(&k, 0x4000 + 12, 0x02);
    k052109_latch_scroll(&k);
    const K052109Vista v = { k.ram, k.bankreg, &k.scroll, k.rom, k.rom_mask, tile_prueba, 0, k.ram + 0x4000 };
    memset(pens, 0, sizeof pens);
    memset(prio, 0, sizeof prio);
    k052109_dibujar(&v, 0, pens, prio, ANCHO, 0, ALTO, ANCHO, 16, 2, 0, NULL, 0, 0);
    CHECK(pens[0] == (17 * 16 + 7), "con byte alto: %04x", pens[0]);
    dibujar(0, 0, 0, NULL, 0, 0);
    CHECK(pens[0] == (17 * 16 + 2), "sin byte alto: %04x", pens[0]);
}

int main(void)
{
    t_registros();
    t_lectura_de_rom();
    t_scroll();
    t_dibujo();
    t_codigo_alto();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
