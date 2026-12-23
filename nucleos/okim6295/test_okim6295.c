/* Pruebas del OKI MSM6295 (okim6295.h) con una ROM de muestras inventada. Las corre test_okim6295.py */
#include <stdio.h>
#include <string.h>

#include "okim6295.h"

static int fallos;
#define OK(c) do { if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static uint8_t rom[OKIM_ROM_TAM];
static Okim6295 o;

static void frase(int n, uint32_t inicio, uint32_t fin)
{
    uint8_t *t = rom + n * 8;
    t[0] = (uint8_t)(inicio >> 16); t[1] = (uint8_t)(inicio >> 8); t[2] = (uint8_t)inicio;
    t[3] = (uint8_t)(fin >> 16); t[4] = (uint8_t)(fin >> 8); t[5] = (uint8_t)fin;
}

/* Arranca la frase `n` en las voces de `mascara` (bit 0: voz 0) con la atenuación `at` */
static void tocar(int n, int mascara, int at)
{
    okim_escribir(&o, rom, (uint8_t)(0x80 | n));
    okim_escribir(&o, rom, (uint8_t)(mascara << 4 | at));
}

static int32_t sacar(void) { return okim_muestra(&o, rom); }

int main(void)
{
    frase(1, 0x400, 0x401);                     /* cuatro muestras: los nibbles 7, 7, F y 0 */
    rom[0x400] = 0x77; rom[0x401] = 0xF0;
    frase(2, 0x500, 0x500);                     /* el inicio no está antes del fin: no suena */
    frase(3, 0x600, 0x7FF);                     /* sube hasta el tope */
    memset(rom + 0x600, 0x77, 0x200);
    frase(4, 0x800, 0x9FF);                     /* baja hasta el tope */
    memset(rom + 0x800, 0xFF, 0x200);

    okim_iniciar(&o);
    OK(okim_leer(&o) == 0xF0 && sacar() == 0);

    /* El ADPCM desde señal 0 y paso 0, sin atenuación: los valores salen de las tablas del chip, a mano */
    tocar(1, 1, 0);
    OK(okim_leer(&o) == 0xF1);
    OK(sacar() == 30 && sacar() == 93 && sacar() == -43 && sacar() == -24);
    OK(okim_leer(&o) == 0xF0 && sacar() == 0);

    /* Con atenuación (22/32) se trunca hacia cero, también en negativo */
    tocar(1, 1, 1);
    OK(sacar() == 20 && sacar() == 63 && sacar() == -29 && sacar() == -16);

    /* A partir de 9 no se oye, aunque la voz sigue su curso */
    tocar(1, 1, 9);
    OK(okim_leer(&o) == 0xF1 && sacar() == 0 && sacar() == 0);
    okim_escribir(&o, rom, 0x08);               /* calla la voz 0 */
    OK(okim_leer(&o) == 0xF0);

    /* Las voces se suman, y una que ya suena no vuelve a empezar */
    tocar(1, 5, 0);
    OK(okim_leer(&o) == 0xF5 && sacar() == 60);
    tocar(1, 3, 0);                             /* la 0 sigue donde iba y la 1 empieza */
    OK(okim_leer(&o) == 0xF7 && sacar() == 93 + 93 + 30);
    okim_escribir(&o, rom, 0x10);               /* calla solo la voz 1 (bit 4) */
    OK(okim_leer(&o) == 0xF5);
    okim_escribir(&o, rom, 0x78);
    OK(okim_leer(&o) == 0xF0);

    tocar(2, 1, 0);
    OK(okim_leer(&o) == 0xF0);

    /* La señal se queda en 12 bits */
    tocar(3, 1, 0);
    tocar(4, 2, 0);
    int32_t ultima = 0;
    for (int i = 0; i < 100; i++) ultima = sacar();
    OK(ultima == 2047 - 2048);
    okim_escribir(&o, rom, 0x10);
    OK(sacar() == 2047);

    if (fallos) return 1;
    printf("okim6295: ok\n");
    return 0;
}
