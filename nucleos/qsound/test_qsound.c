/*
 * Pruebas del QSound (nucleos/qsound), con unas ROM inventadas: las muestras son las que da MAME con las mismas escrituras (el hash sale de
 * cmp_qsound.cpp), cuánto tarda en estar listo, y que copiar la estructura guarda todo su estado.
 *
 *   clang -std=c99 -Wall -Wextra -o test_qsound test_qsound.c qsound.c && ./test_qsound
 */
#include <stdio.h>

#include "qsound.h"
#include "test_estimulo.h"

static int fallos;
#define CHECK(cond, ...) do { \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

static const QsoundRom rom = { est_rom, EST_MUESTRAS - 1u, est_dsp };

static void escribir(Qsound *q, uint8_t r, uint16_t d)
{
    qsound_escribir(q, 0, (uint8_t)(d >> 8));
    qsound_escribir(q, 1, (uint8_t)d);
    qsound_escribir(q, 2, r);
}

static uint32_t correr(Qsound *q, long desde, long hasta, uint32_t hash, long *con_sonido)
{
    for (long n = desde; n < hasta; n++) {
        uint8_t r;
        uint16_t d;
        int16_t m[2];
        for (int k = 0; est_escritura(n, k, &r, &d); k++) escribir(q, r, d);
        qsound_muestra(q, &rom, m);
        *con_sonido += m[0] || m[1];
        for (int i = 0; i < 2; i++) {
            hash = (hash ^ (uint8_t)m[i]) * 16777619u;
            hash = (hash ^ (uint8_t)((uint16_t)m[i] >> 8)) * 16777619u;
        }
    }
    return hash;
}

int main(void)
{
    static Qsound q, copia;
    int16_t m[2];

    /* Cuatro muestras preparándose; en la quinta ya está listo, y cada escritura lo ocupa hasta la siguiente */
    est_empezar(1);
    qsound_iniciar(&q);
    for (int i = 0; i < 4; i++) {
        CHECK(!qsound_leer(&q), "todavía no está listo (muestra %d)", i);
        qsound_muestra(&q, &rom, m);
    }
    CHECK(!qsound_leer(&q), "la cuarta muestra es la del filtro");
    qsound_muestra(&q, &rom, m);
    CHECK(qsound_leer(&q) == 0x80, "listo tras la quinta");
    qsound_escribir(&q, 0, 0x12);
    qsound_escribir(&q, 1, 0x34);
    CHECK(qsound_leer(&q) == 0x80, "el dato no lo ocupa");
    qsound_escribir(&q, 2, 0x06);
    CHECK(!qsound_leer(&q) && q.voz[0].volumen == 0x1234, "el registro, sí, y guarda el dato");
    qsound_muestra(&q, &rom, m);
    CHECK(qsound_leer(&q) == 0x80, "y otra vez listo");
    escribir(&q, 0x78, 0x8005);
    CHECK(q.voz[0].banco == 0x8005, "el banco que se le escribe a la voz 15 es el de la 0");

    /* Las muestras de MAME */
    long con_sonido = 0;
    est_empezar(1);
    qsound_iniciar(&q);
    const uint32_t hash = correr(&q, 0, 300000, 2166136261u, &con_sonido);
    printf("300000 muestras, %ld con sonido, hash %08x\n", con_sonido, (unsigned)hash);

    /* La estructura es todo su estado */
    long a = 0, b = 0;
    copia = q;
    const uint32_t semilla = est_semilla;
    const uint32_t uno = correr(&q, 0, 5000, 0, &a);
    est_semilla = semilla;
    CHECK(correr(&copia, 0, 5000, 0, &b) == uno && a == b, "una copia sigue igual");

    printf(fallos ? "qsound: %d fallos\n" : "qsound: ok\n", fallos);
    return fallos ? 1 : 0;
}
