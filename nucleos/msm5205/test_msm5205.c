/* Pruebas del MSM5205 (nucleos/msm5205): la señal, los topes, el DAC y el silencio. Lo esperado sale de la fórmula del ADPCM, no del código */
#include <math.h>
#include <stdio.h>

#include "msm5205.h"

static int fallos;
#define OK(x) do { if (!(x)) { printf("FALLO línea %d: %s\n", __LINE__, #x); fallos++; } } while (0)

static void toma(Msm5205 *m, unsigned nibble)
{
    msm5205_dato(m, nibble);
    msm5205_tomar(m);
}

/* Lo que mueve cada nibble desde cada paso: paso x (b2 + b1/2 + b0/4 + 1/8), con cada parte truncada, y el signo en b3 */
static void cada_nibble(void)
{
    static const int cambio[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
    for (int paso = 0; paso <= 48; paso++)
        for (unsigned n = 0; n < 16; n++) {
            Msm5205 m = { .senal = 100, .paso = (uint8_t)paso };
            const int p = (int)floor(16.0 * pow(1.1, paso));
            const int dif = (n & 4 ? p : 0) + (n & 2 ? p / 2 : 0) + (n & 1 ? p / 4 : 0) + p / 8;
            int s = 100 + (n & 8 ? -dif : dif), sig = paso + cambio[n & 7];
            s = s > 2047 ? 2047 : s < -2048 ? -2048 : s;
            sig = sig > 48 ? 48 : sig < 0 ? 0 : sig;
            toma(&m, n);
            OK(m.senal == s && m.paso == sig);
        }
}

static void topes_y_silencio(void)
{
    Msm5205 m;
    msm5205_iniciar(&m);
    OK(msm5205_salida(&m) == 0);
    for (int i = 0; i < 20; i++) toma(&m, 7);
    OK(m.senal == 2047 && m.paso == 48 && msm5205_salida(&m) == 2044);
    for (int i = 0; i < 20; i++) toma(&m, 15);
    OK(m.senal == -2048 && msm5205_salida(&m) == -2048);

    /* El RESET no calla hasta que el chip toma el dato, y mientras dure no se mueve */
    msm5205_callar(&m, 1);
    OK(m.senal == -2048);
    toma(&m, 7);
    toma(&m, 7);
    OK(m.senal == 0 && m.paso == 0 && msm5205_salida(&m) == 0);
    msm5205_callar(&m, 0);
    toma(&m, 7);
    OK(m.senal == 16 + 8 + 4 + 2 && m.paso == 8 && msm5205_salida(&m) == 28);
    toma(&m, 0x18);                             /* solo cuentan las cuatro patas */
    OK(m.senal == 30 - 34 / 8 && m.paso == 7);
}

int main(void)
{
    cada_nibble();
    topes_y_silencio();
    if (fallos) return 1;
    printf("msm5205: ok\n");
    return 0;
}
