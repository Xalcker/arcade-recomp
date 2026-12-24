/* Pruebas del K054321 común: los latches, el volumen y los canales */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "k321.h"

static int total, fallos;

static void igual(const char *que, long obtenido, long esperado)
{
    total++;
    if (obtenido != esperado) {
        fallos++;
        printf("FALLA %s: %ld, se esperaba %ld\n", que, obtenido, esperado);
    }
}

static long ganancia_mil(const K321 *k, int derecho)
{
    float i, d;
    k321_ganancia(k, &i, &d);
    return lroundf((derecho ? d : i) * 1000.0f);
}

int main(void)
{
    K321 k;
    memset(&k, 0, sizeof k);

    k321_principal_escribir(&k, 6, 0x12);
    k321_principal_escribir(&k, 7, 0x34);
    igual("latch 0", k321_sonido_leer(&k, 2), 0x12);
    igual("latch 1", k321_sonido_leer(&k, 3), 0x34);
    k321_sonido_escribir(&k, 0, 0x56);
    igual("respuesta", k321_principal_leer(&k, 10), 0x56);
    igual("ocupado", k321_principal_leer(&k, 8), 0);

    igual("sin canales", ganancia_mil(&k, 0), 0);
    k321_principal_escribir(&k, 0, 3);
    for (int i = 0; i < 40; i++) k321_principal_escribir(&k, 3, 1);
    igual("40 es la unidad", ganancia_mil(&k, 0), 1000);
    k321_principal_escribir(&k, 3, 0);          /* un 0 no sube */
    igual("el cero no sube", k.volumen, 40);
    for (int i = 0; i < 100; i++) k321_principal_escribir(&k, 3, 1);
    igual("tope 64", k.volumen, 64);
    k321_principal_escribir(&k, 0, 2);
    igual("solo izquierdo", ganancia_mil(&k, 1), 0);
    k321_principal_escribir(&k, 2, 0);
    igual("volumen a cero", ganancia_mil(&k, 0), 63);

    k321_reiniciar(&k);
    igual("reinicio calla", ganancia_mil(&k, 0), 0);
    igual("reinicio conserva el latch", k321_sonido_leer(&k, 2), 0x12);

    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
