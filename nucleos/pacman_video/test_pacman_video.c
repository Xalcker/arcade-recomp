/* Pruebas del circuito de vídeo de Pac-Man (pacman_video.h), con gráficos inventados. Las corre test_pacman_video.py */
#include <stdio.h>
#include <string.h>

#include "pacman_video.h"

static int fallos;
#define OK(c) do { if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static uint8_t losetas[0x400], paletas[0x400], formas[16], lugares[16], proms[0x120];
static uint8_t de_losetas[2 * PACV_GFX_BANCO], de_sprites[2 * PACV_GFX_BANCO];
static uint8_t rgb[PACV_ANCHO * PACV_ALTO * 3];
static PacmanCorte corte;
static PacmanVideo v = { losetas, paletas, formas, lugares, 0, de_losetas, de_sprites, proms, 0, 0 };

static void dibujar(uint8_t control, int corridos)
{
    v.control = control;
    v.corridos = corridos;
    pacv_dibujar(&v, &corte, rgb);
}
static uint8_t rojo(int x, int y) { return rgb[3 * (y * PACV_ANCHO + x)]; }

int main(void)
{
    /* La loseta 1 y el sprite 1 son todos del número 3 en el banco 0 y del 1 en el banco 1 */
    memset(de_losetas + 16, 0xFF, 16);
    memset(de_sprites + 64, 0xFF, 64);
    memset(de_losetas + PACV_GFX_BANCO + 16, 0x0F, 16);
    memset(de_sprites + PACV_GFX_BANCO + 64, 0x0F, 64);
    /* El color n tiene de rojo 0x21, 0x47 o 0x97, según el bit; los del segundo banco, además, todo el azul */
    proms[1] = 1; proms[2] = 2; proms[3] = 4;
    proms[16 + 1] = 0xC0 | 1;
    /* La paleta 5: el número 3 da el color 1 y el 1, el 2. La 32 + 5: el número 3 da el 3 */
    proms[0x20 + 4 * 5 + 3] = 0xF1;                     /* la mitad alta no cuenta */
    proms[0x20 + 4 * 5 + 1] = 2;
    proms[0x20 + 4 * (32 + 5) + 3] = 3;

    /* La loseta de la columna 2 y la fila 0, y los bits altos de su paleta, que no cuentan */
    losetas[0x40] = 1;
    paletas[0x40] = 0xE0 | 5;
    dibujar(0, 0);
    OK(rojo(16, 0) == 0x21 && rojo(23, 7) == 0x21 && !rojo(24, 0) && !rojo(15, 0) && !rojo(16, 8) && !rgb[3 * 16 + 2]);
    dibujar(PACV_GRAFICOS, 0);
    OK(rojo(16, 0) == 0x47);
    dibujar(PACV_TABLA, 0);
    OK(rojo(16, 0) == 0x97);
    dibujar(PACV_COLORES, 0);
    OK(rojo(16, 0) == 0x21 && rgb[3 * 16 + 2] == 0xFF);
    dibujar(PACV_VOLTEO, 0);
    OK(rojo(PACV_ANCHO - 1 - 16, PACV_ALTO - 1) == 0x21 && !rojo(16, 0));
    losetas[0x40] = 0;

    /* El sprite 2, en x = 272 - 172 y y = 131 - 31, o uno más si los primeros van corridos */
    formas[4] = 1 << 2;
    formas[5] = 5;
    lugares[4] = 131;
    lugares[5] = 172;
    dibujar(0, 0);
    OK(rojo(100, 100) == 0x21 && rojo(115, 115) == 0x21 && !rojo(100, 99) && !rojo(100, 116) && !rojo(99, 100) && !rojo(116, 100));
    dibujar(0, 3);
    OK(rojo(100, 101) == 0x21 && rojo(100, 116) == 0x21 && !rojo(100, 100));
    dibujar(PACV_GRAFICOS, 0);
    OK(rojo(100, 100) == 0x47);
    dibujar(PACV_TABLA, 0);
    OK(rojo(100, 100) == 0x97);
    /* Girados, en x = 172 y y = 240 - 131, y con la forma de cabeza: solo se ve su primera fila de píxeles, que cae en la última */
    memset(de_sprites + 64, 0, 64);
    for (int i = 0; i < 4; i++) de_sprites[64 + 8 * i] = 0xFF;
    v.girados = 1;
    dibujar(0, 0);
    OK(rojo(172, 109 + 15) == 0x21 && rojo(187, 109 + 15) == 0x21 && !rojo(172, 109) && !rojo(171, 109 + 15) && !rojo(188, 109 + 15) && !rojo(100, 100));
    v.girados = 0;
    memset(de_sprites + 64, 0xFF, 64);
    /* El que sale por una orilla entra por la otra, y en las dos columnas de losetas de cada lado no se ve */
    lugares[5] = 8;                                     /* x = 264: hasta 279, y desde 8 */
    dibujar(0, 0);
    OK(rojo(264, 100) == 0x21 && rojo(271, 100) == 0x21 && !rojo(272, 100) && !rojo(15, 100) && rojo(16, 100) == 0x21 && rojo(23, 100) == 0x21);

    /* Lo que llega ya cortado el cuadro no se ve, y de dos escrituras en el mismo sitio vale lo que había antes de la primera */
    losetas[0x40] = 1;
    pacv_escribir(&corte, PACV_LOSETAS + 0x40, 0, 99, 100);
    OK(corte.tardes == 0);
    pacv_escribir(&corte, PACV_LOSETAS + 0x40, 0, 100, 100);
    pacv_escribir(&corte, PACV_LOSETAS + 0x40, 1, 103, 100);
    pacv_escribir(&corte, PACV_CONTROL, 0, 106, 100);   /* una instrucción no escribe más de dos veces */
    OK(corte.tardes == 2);
    dibujar(0, 0);
    OK(!rojo(16, 0));
    corte.tardes = 0;
    pacv_escribir(&corte, PACV_CONTROL, PACV_GRAFICOS, 100, 100);
    dibujar(0, 0);
    OK(rojo(16, 0) == 0x47);

    printf(fallos ? "pacman_video: %d fallos\n" : "pacman_video: ok\n", fallos);
    return fallos != 0;
}
