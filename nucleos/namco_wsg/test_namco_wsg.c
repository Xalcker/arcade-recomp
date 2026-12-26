/* Pruebas del generador de sonido de Namco (namco_wsg.h), con formas de onda inventadas. Las corre test_namco_wsg.py */
#include <stdio.h>
#include <string.h>

#include "namco_wsg.h"

static int fallos;
#define OK(c) do { if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static uint8_t ondas[WSG_ONDAS];
static NamcoWsg w;

static void escribir(unsigned reg, uint8_t dato) { wsg_escribir(&w, reg, dato); }
/* En 384avos del fondo de escala: 128 por voz */
static int muestra(void)
{
    const float m = wsg_muestra(&w, ondas) * 384;
    return (int)(m < 0 ? m - 0.5f : m + 0.5f);
}

static void empezar(void)
{
    wsg_iniciar(&w);
    wsg_encender(&w, 1);
}

int main(void)
{
    /* La onda n es una rampa que empieza en n. La mitad alta de cada byte no cuenta */
    for (unsigned i = 0; i < WSG_ONDAS; i++) ondas[i] = (uint8_t)(0xA0 | ((i % 32u + i / 32u) & 15u));

    /* Al encender, silencio */
    wsg_iniciar(&w);
    escribir(0x15, 15);
    OK(muestra() == 0);
    wsg_encender(&w, 1);
    OK(muestra() == (0 - 8) * 15);

    /* 0x8000 avanza un paso de la onda cada dos muestras (una del chip). Da la vuelta a los 32 */
    for (int voz = 0; voz < WSG_VOCES; voz++) {
        empezar();
        escribir(0x13u + 5u * (unsigned)voz, 8);
        escribir(0x15u + 5u * (unsigned)voz, 2);
        escribir(0x05u + 5u * (unsigned)voz, 0x0B);         /* la onda 3: el bit 3 no cuenta */
        int mal = 0;
        for (int i = 0; i < 200; i++) mal += muestra() != (((i / 2 % 32 + 3) & 15) - 8) * 2;
        OK(!mal);
    }

    /* La cifra baja de la frecuencia, solo en la voz 0: las otras tienen ahí el volumen de la anterior */
    empezar();
    escribir(0x10, 1);
    escribir(0x15, 1);
    escribir(0x1A, 1);
    for (int i = 0; i < 0x10000; i++) muestra();
    OK(w.cuenta[0] == 0x10000 && w.cuenta[1] == 0);
    escribir(0x14, 15);
    muestra();
    OK(w.cuenta[0] == 0x10000 + 0xF0001);

    /* Las tres suman, y el fondo de escala no se alcanza nunca */
    empezar();
    for (unsigned voz = 0; voz < WSG_VOCES; voz++) escribir(0x15 + 5 * voz, 15);
    memset(ondas, 0, sizeof ondas);
    OK(muestra() == -360);
    memset(ondas, 15, sizeof ondas);
    OK(muestra() == 315);

    /* El contador se para con el volumen en 0 y con el chip apagado, y sigue por donde iba */
    escribir(0x13, 8);
    muestra();
    OK(w.cuenta[0] == 0x8000);
    escribir(0x15, 0);
    OK(muestra() == 210 && w.cuenta[0] == 0x8000);
    escribir(0x15, 1);
    wsg_encender(&w, 0);
    OK(muestra() == 0 && w.cuenta[0] == 0x8000);
    wsg_encender(&w, 2);
    OK(muestra() == 217 && w.cuenta[0] == 0x10000);

    /* Los registros son de 4 bits, y los de los contadores no hacen nada */
    OK(!wsg_cambia(&w, 0x15, 0xF1) && wsg_cambia(&w, 0x15, 0x02) && !wsg_cambia(&w, 0x35, 1));
    const NamcoWsg antes = w;
    for (unsigned r = 0; r < 0x10; r++)
        if (r % 5u || !r) escribir(r, 9);
    OK(!memcmp(antes.cuenta, w.cuenta, sizeof w.cuenta) && muestra() == 217);

    if (fallos) return 1;
    printf("namco_wsg: ok\n");
    return 0;
}
