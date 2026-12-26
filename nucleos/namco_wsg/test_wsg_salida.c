/* Pruebas de la salida del generador de Namco (wsg_salida.h), con una onda inventada. Las corre test_namco_wsg.py */
#include <stdio.h>
#include <string.h>

#include "wsg_salida.h"

static int fallos;
#define OK(c) do { if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

#define RELOJ 3072000u
#define MEZCLA (RELOJ / 50u)
static uint8_t ondas[WSG_ONDAS];
static WsgSalida s;
static int16_t m[2 * 4000];

int main(void)
{
    memset(ondas, 0x0F, sizeof ondas);                  /* la onda más sencilla: siempre arriba */
    wsg_salida_escribir(&s, ondas, 0x15, 15, 1000);     /* en una placa sin encender no pasa nada malo */
    OK(s.hechas == 0);
    wsg_salida_iniciar(&s, RELOJ);
    wsg_salida_encender(&s, ondas, 1, 0);
    OK(s.rs.fs == 192000 && s.rs.ft == 48000);

    /* Nada sale antes de la primera mezcla, a los 20 ms, y las muestras llegan hasta ese instante inclusive */
    wsg_salida_hasta(&s, ondas, MEZCLA - 1u);
    OK(s.hechas == 0 && wsg_salida_leer(&s, m, 4000) == 0);
    wsg_salida_hasta(&s, ondas, MEZCLA);
    OK(s.hechas == 961 && s.n == 3841 && s.mezclas == 1);
    OK(wsg_salida_leer(&s, m, 4000) == 961 && m[2 * 960] == 0);

    /* El volumen, en el ciclo 16 de la segunda: vale desde la muestra 3841 del chip, que es la que empieza ahí */
    wsg_salida_escribir(&s, ondas, 0x15, 15, MEZCLA + 16u);
    OK(s.n == 3841 && s.wsg.reg[0x15] == 15);
    /* Escribir lo mismo no pone el chip al día */
    wsg_salida_escribir(&s, ondas, 0x15, 15, MEZCLA + 160u);
    OK(s.n == 3841);
    wsg_salida_hasta(&s, ondas, 3u * MEZCLA);           /* dos mezclas de una vez */
    OK(s.mezclas == 3 && s.hechas == 961 + 2 * 960);
    OK(wsg_salida_leer(&s, m, 100) == 100 && wsg_salida_leer(&s, m + 200, 3900) == 1820);
    OK(m[2 * 1919] == (int16_t)(7 * 15 / 384.0f * 32768.0f) && m[2 * 1919] == m[2 * 1919 + 1]);

    /* Lo que nadie lee se pierde, empezando por lo más viejo */
    wsg_salida_hasta(&s, ondas, 30u * MEZCLA);
    OK(wsg_salida_leer(&s, m, 1) == 1 && s.leidas == s.hechas - WSG_SALIDA_ANILLO + 1u);

    printf(fallos ? "wsg_salida: %d fallos\n" : "wsg_salida: ok\n", fallos);
    return fallos != 0;
}
