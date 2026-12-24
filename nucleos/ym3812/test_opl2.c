/*
 * Prueba de opl2.c: 600000 muestras con la secuencia de opl2_secuencia.h. El hash y la cuenta de muestras con sonido son
 * los que da ymfm con la misma entrada (cmp_opl2.cpp), así la prueba fija la salida sin necesitar las fuentes de ymfm.
 */
#include <stdio.h>

#include "opl2.h"
#include "opl2_secuencia.h"

#define MUESTRAS 600000
#define HASH_YMFM 0xac5f7420u
#define SONORAS_YMFM 579842L

static Opl2 o;

static void escribir(uint8_t reg, uint8_t dato) { opl2_escribir(&o, reg, dato); }
static void vencer(void) { opl2_csm(&o); }
static void reiniciar(void) { opl2_reiniciar(&o); }

int main(void)
{
    opl2_semilla(1);
    opl2_iniciar(&o);
    reiniciar();
    uint32_t hash = 2166136261u;
    long con_sonido = 0;
    for (long s = 0; s < MUESTRAS; s++) {
        opl2_secuencia(s, escribir, vencer, reiniciar);
        int32_t m = opl2_muestra(&o);
        if (m) con_sonido++;
        hash ^= (uint32_t)m;
        hash *= 16777619u;
    }
    printf("%d muestras, %ld con sonido, hash %08x\n", MUESTRAS, con_sonido, (unsigned)hash);
    if (hash != HASH_YMFM || con_sonido != SONORAS_YMFM) {
        printf("FALLA: ymfm da %ld con sonido y hash %08x\n", SONORAS_YMFM, HASH_YMFM);
        return 1;
    }
    printf("opl2: ok\n");
    return 0;
}
