/* El YM2151 visto desde la placa de Simpsons (src/sound/ym2151.c), sin ROM: los temporizadores contados en muestras y el estado que
 * lee el Z80. Los periodos en ciclos los prueba nucleos/ym2151/test_opm_temporizadores.c. Lo corre ctest */
#include <stdio.h>

#include "sound/ym2151.h"

static int fallos;
#define OK(c) do { if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static void escribir(uint8_t reg, uint8_t v)
{
    ym2151_write(0, reg);
    ym2151_write(1, v);
}

/* Muestras hasta que el estado tiene alguno de esos bits; 9999 si no llega */
static int muestras_hasta(uint8_t bits)
{
    for (int n = 1; n < 9999; n++) {
        int32_t i, d;
        ym2151_sample(&i, &d);
        if (ym2151_read() & bits) return n;
    }
    return 9999;
}

int main(void)
{
    ym2151_init(3579545.0);
    OK(ym2151_read() == 0 && muestras_hasta(3) == 9999);        /* parados al encender */

    /* A: 1024 - NA muestras, siempre las mismas */
    escribir(0x10, 0xFE);
    escribir(0x11, 0x02);                       /* NA = 1018 */
    escribir(0x14, 0x05);
    OK(g_ym2151.timer_a == 6 && muestras_hasta(1) == 6);
    escribir(0x14, 0x15);                       /* borrar el indicador no lo reinicia */
    OK(ym2151_read() == 0 && muestras_hasta(1) == 6);
    escribir(0x14, 0x10);                       /* sin el bit de carga se para */
    OK(g_ym2151.timer_a == 0 && muestras_hasta(3) == 9999);

    /* B: (256 - NB) x 16. Aquí el primer periodo no es más corto, caiga donde caiga */
    escribir(0x12, 0xFE);
    for (int fase = 0; fase < 16; fase++) {
        int32_t i, d;
        escribir(0x14, 0x20);
        ym2151_sample(&i, &d);                  /* cada vuelta son 65 muestras: pasa por las 16 fases */
        escribir(0x14, 0x0A);
        OK(muestras_hasta(2) == 32);
        escribir(0x14, 0x2A);
        OK(ym2151_read() == 0 && muestras_hasta(2) == 32);
    }

    /* Sin el bit que lo permite, desborda sin poner el indicador; y el chip nunca se ve ocupado */
    escribir(0x14, 0x30);
    escribir(0x14, 0x03);
    OK(muestras_hasta(3) == 9999 && g_ym2151.timer_a > 0 && g_ym2151.timer_b > 0);
    escribir(0x20, 0xC7);
    OK((ym2151_read() & 0x80) == 0);

    if (fallos) return 1;
    printf("ym2151: ok\n");
    return 0;
}
