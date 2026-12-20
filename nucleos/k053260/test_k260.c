/*
 * Pruebas de la copia común del K053260 (k260.c). No necesitan ROM de ningún juego ni otro repo: usan una ROM de
 * muestras inventada y valores que salen de k053260.cpp de MAME 0.289 (la tabla de pan, la posición inicial del ADPCM,
 * qué se pone a cero al apagar una tecla...).
 *
 *     cc -o test_k260 test_k260.c k260.c && ./test_k260
 *
 * Termina con código 0 si todo pasa y 1 si algo falla.
 */
#include <stdio.h>
#include <string.h>

#include "k260.h"

static int fallos, comprobaciones;

#define VERIFICAR(cond, ...)                                            \
    do {                                                                \
        comprobaciones++;                                               \
        if (!(cond)) {                                                  \
            fallos++;                                                   \
            printf("FALLO %s:%d: ", __FILE__, __LINE__);                \
            printf(__VA_ARGS__);                                        \
            printf("\n");                                               \
        }                                                               \
    } while (0)

/* Registros de la voz v: 0 y 1 tono, 2 y 3 largo, 4 a 6 inicio, 7 volumen (en 0x08 + 8 * v) */
static void voz_cfg(K260 *k, int v, unsigned tono, unsigned largo, unsigned long inicio, unsigned volumen)
{
    uint8_t base = (uint8_t)(0x08 + 8 * v);
    k260_escribir(k, (uint8_t)(base + 0), (uint8_t)(tono & 0xFF));
    k260_escribir(k, (uint8_t)(base + 1), (uint8_t)(tono >> 8));
    k260_escribir(k, (uint8_t)(base + 2), (uint8_t)(largo & 0xFF));
    k260_escribir(k, (uint8_t)(base + 3), (uint8_t)(largo >> 8));
    k260_escribir(k, (uint8_t)(base + 4), (uint8_t)(inicio & 0xFF));
    k260_escribir(k, (uint8_t)(base + 5), (uint8_t)((inicio >> 8) & 0xFF));
    k260_escribir(k, (uint8_t)(base + 6), (uint8_t)((inicio >> 16) & 0xFF));
    k260_escribir(k, (uint8_t)(base + 7), (uint8_t)volumen);
}

/* Con este tono la voz avanza una muestra por cada muestra de salida (cada una suma 64 al contador de 0x1000) */
#define TONO_CADA_MUESTRA 0x0FC0u

/* Lo que debe dar una muestra s en la voz con volumen vol y multiplicador de pan mul (formato 1.16, desplazamiento de 15) */
static int32_t esperado(int s, int vol, int mul) { return (int32_t)((s * (vol * mul)) >> 15); }

static void prueba_reinicio(void)
{
    K260 k;
    memset(&k, 0xAA, sizeof k);
    k.llaves = 0x55;
    k.modo = 3;
    k260_reiniciar(&k);
    for (int i = 0; i < 4; i++) {
        VERIFICAR(k.voz[i].posicion == 0 && k.voz[i].sonando == 0 && k.voz[i].salida == 0 && k.voz[i].volumen == 0, "la voz %d no quedó en cero", i);
        VERIFICAR(k.voz[i].vol_pan[0] == 0 && k.voz[i].vol_pan[1] == 0, "vol_pan de la voz %d", i);
    }
    VERIFICAR(k.llaves == 0x55 && k.modo == 3, "el reinicio debe conservar las teclas y el modo, como device_reset de MAME (llaves %02X, modo %02X)", k.llaves, k.modo);
}

static void prueba_posicion_inicial(void)
{
    K260 k;
    memset(&k, 0, sizeof k);
    k260_reiniciar(&k);
    k260_escribir(&k, 0x2A, 0x10);     /* voz 0 en ADPCM */
    k260_escribir(&k, 0x28, 0x01);
    VERIFICAR(k.voz[0].posicion == 1 && k.voz[0].sonando == 1, "ADPCM debe empezar en la posición 1 (posición %u)", (unsigned)k.voz[0].posicion);
    k260_escribir(&k, 0x28, 0x00);
    k260_escribir(&k, 0x2A, 0x00);     /* PCM */
    k260_escribir(&k, 0x28, 0x01);
    VERIFICAR(k.voz[0].posicion == 0 && k.voz[0].sonando == 1, "PCM debe empezar en la posición 0 (posición %u)", (unsigned)k.voz[0].posicion);
}

static void prueba_apagar_tecla(void)
{
    static uint8_t rom[16];
    K260 k;
    int32_t s[2];
    memset(&k, 0, sizeof k);
    memset(rom, 0x40, sizeof rom);
    k260_reiniciar(&k);
    voz_cfg(&k, 0, TONO_CADA_MUESTRA, 8, 0, 0x7F);
    k260_escribir(&k, 0x2C, 4);
    k260_escribir(&k, 0x2F, 2);
    k260_escribir(&k, 0x28, 0x01);
    k260_muestra(&k, rom, sizeof rom, s);
    k260_muestra(&k, rom, sizeof rom, s);
    VERIFICAR(k.voz[0].posicion == 2 && k.voz[0].salida == 0x40 && (k260_estado(&k) & 1), "la voz debería sonar (posición %u, salida %d)", (unsigned)k.voz[0].posicion, k.voz[0].salida);
    k260_escribir(&k, 0x28, 0x00);
    VERIFICAR(k.voz[0].posicion == 0 && k.voz[0].salida == 0 && k.voz[0].sonando == 0 && k260_estado(&k) == 0,
              "apagar la tecla debe poner a cero posición y salida y parar la voz");
}

static void prueba_pan(void)
{
    static const int mul[8][2] = { { 0, 0 }, { 65536, 0 }, { 59870, 26656 }, { 53684, 37950 },
                                   { 46341, 46341 }, { 37950, 53684 }, { 26656, 59870 }, { 0, 65536 } };
    static uint8_t rom[16];
    memset(rom, 0x40, sizeof rom);
    for (int pan = 0; pan < 8; pan++) {
        K260 k;
        int32_t s[2];
        memset(&k, 0, sizeof k);
        k260_reiniciar(&k);
        voz_cfg(&k, 0, TONO_CADA_MUESTRA, 8, 0, 0x7F);
        k260_escribir(&k, 0x2C, (uint8_t)pan);
        k260_escribir(&k, 0x2F, 2);
        k260_escribir(&k, 0x28, 0x01);
        k260_muestra(&k, rom, sizeof rom, s);
        VERIFICAR(s[0] == esperado(0x40, 0x7F, mul[pan][0]) && s[1] == esperado(0x40, 0x7F, mul[pan][1]),
                  "pan %d: salida %d y %d, esperado %d y %d", pan, (int)s[0], (int)s[1],
                  (int)esperado(0x40, 0x7F, mul[pan][0]), (int)esperado(0x40, 0x7F, mul[pan][1]));
    }
    {   /* el pan de la voz 1 va en los bits 3 a 5 del registro 0x2C */
        K260 k;
        int32_t s[2];
        memset(&k, 0, sizeof k);
        k260_reiniciar(&k);
        voz_cfg(&k, 1, TONO_CADA_MUESTRA, 8, 0, 0x40);
        k260_escribir(&k, 0x2C, (uint8_t)(1 << 3));
        k260_escribir(&k, 0x2F, 2);
        k260_escribir(&k, 0x28, 0x02);
        k260_muestra(&k, rom, sizeof rom, s);
        VERIFICAR(s[0] == esperado(0x40, 0x40, 65536) && s[1] == 0, "pan de la voz 1: %d y %d", (int)s[0], (int)s[1]);
    }
}

static void prueba_adpcm(void)
{
    static const int8_t delta[16] = { 0, 1, 2, 4, 8, 16, 32, 64, -128, -64, -32, -16, -8, -4, -2, -1 };
    static uint8_t rom[16];
    K260 k;
    int32_t s[2];
    int acum = 0;
    memset(&k, 0, sizeof k);
    memset(rom, 0, sizeof rom);
    rom[0] = 0xFF;   /* el byte 0 no suena en ADPCM: la voz parte de la posición 1 y el primer paso lee el byte 1 */
    rom[1] = 0x21;   /* nibble bajo 1, nibble alto 2 */
    rom[2] = 0x3F;   /* nibble bajo F, nibble alto 3 */
    k260_reiniciar(&k);
    voz_cfg(&k, 0, TONO_CADA_MUESTRA, 8, 0, 0x7F);
    k260_escribir(&k, 0x2A, 0x10);
    k260_escribir(&k, 0x2C, 4);
    k260_escribir(&k, 0x2F, 2);
    k260_escribir(&k, 0x28, 0x01);
    {   /* nibbles esperados: bajo y alto del byte 1, bajo y alto del byte 2 */
        static const int nibbles[4] = { 0x1, 0x2, 0xF, 0x3 };
        for (int i = 0; i < 4; i++) {
            k260_muestra(&k, rom, sizeof rom, s);
            acum = (int8_t)(acum + delta[nibbles[i]]);
            VERIFICAR(s[0] == esperado(acum, 0x7F, 46341) && s[1] == esperado(acum, 0x7F, 46341),
                      "muestra %d del ADPCM: %d y %d, esperado %d", i, (int)s[0], (int)s[1], (int)esperado(acum, 0x7F, 46341));
        }
    }
}

static void prueba_bucle_y_fin(void)
{
    static uint8_t rom[16] = { 9, 10, 20, 30, 40 };
    K260 k;
    int32_t s[2];
    /* sin bucle: largo 2 suena los bytes 1 y 2 y la voz se para al llegar a 3 */
    memset(&k, 0, sizeof k);
    k260_reiniciar(&k);
    voz_cfg(&k, 0, TONO_CADA_MUESTRA, 2, 0, 0x7F);
    k260_escribir(&k, 0x2C, 1);
    k260_escribir(&k, 0x2F, 2);
    k260_escribir(&k, 0x28, 0x01);
    k260_muestra(&k, rom, sizeof rom, s);
    VERIFICAR(s[0] == esperado(10, 0x7F, 65536), "primer byte: %d", (int)s[0]);
    k260_muestra(&k, rom, sizeof rom, s);
    VERIFICAR(s[0] == esperado(20, 0x7F, 65536), "segundo byte: %d", (int)s[0]);
    k260_muestra(&k, rom, sizeof rom, s);
    VERIFICAR(k.voz[0].sonando == 0 && s[0] == 0 && s[1] == 0, "al pasar del largo la voz debe pararse y no sumar nada");
    /* con bucle: vuelve a la posición 0 y a salida 0, y el siguiente paso lee otra vez el byte 1 */
    memset(&k, 0, sizeof k);
    k260_reiniciar(&k);
    voz_cfg(&k, 0, TONO_CADA_MUESTRA, 2, 0, 0x7F);
    k260_escribir(&k, 0x2A, 0x01);
    k260_escribir(&k, 0x2C, 1);
    k260_escribir(&k, 0x2F, 2);
    k260_escribir(&k, 0x28, 0x01);
    k260_muestra(&k, rom, sizeof rom, s);
    k260_muestra(&k, rom, sizeof rom, s);
    k260_muestra(&k, rom, sizeof rom, s);   /* bytepos 3 > largo: con bucle, posición 0 y bytepos 0: lee el byte 0 */
    VERIFICAR(k.voz[0].sonando == 1 && s[0] == esperado(9, 0x7F, 65536), "con bucle debe seguir sonando y leer el byte 0 (salida %d)", (int)s[0]);
}

static void prueba_inversion(void)
{
    static uint8_t rom[32];
    K260 k;
    int32_t s[2];
    memset(&k, 0, sizeof k);
    for (int i = 0; i < 32; i++) rom[i] = (uint8_t)i;
    k260_reiniciar(&k);
    voz_cfg(&k, 0, TONO_CADA_MUESTRA, 4, 10, 0x7F);
    k260_escribir(&k, 0x2C, 1);
    k260_escribir(&k, 0x2F, 2);
    k260_escribir(&k, 0x28, 0x11);   /* tecla de la voz 0 y su bit de inversión (bit 4) */
    k260_muestra(&k, rom, sizeof rom, s);
    VERIFICAR(s[0] == esperado(9, 0x7F, 65536), "invertida: el primer paso lee inicio - 1 (salida %d)", (int)s[0]);
    k260_muestra(&k, rom, sizeof rom, s);
    VERIFICAR(s[0] == esperado(8, 0x7F, 65536), "invertida: el segundo paso lee inicio - 2 (salida %d)", (int)s[0]);
}

static void prueba_modo_y_recorte(void)
{
    static uint8_t rom_pos[16], rom_neg[16];
    K260 k;
    int32_t s[2];
    memset(rom_pos, 127, sizeof rom_pos);
    memset(rom_neg, 0x80, sizeof rom_neg);
    memset(&k, 0, sizeof k);
    k260_reiniciar(&k);
    for (int v = 0; v < 4; v++) voz_cfg(&k, v, TONO_CADA_MUESTRA, 8, 0, 0x7F);
    k260_escribir(&k, 0x2C, 1 | (1 << 3));
    k260_escribir(&k, 0x2D, 1 | (1 << 3));
    k260_escribir(&k, 0x28, 0x0F);
    k260_escribir(&k, 0x2F, 0);   /* bit 1 apagado: sin salida de sonido */
    k260_muestra(&k, rom_pos, sizeof rom_pos, s);
    VERIFICAR(s[0] == 0 && s[1] == 0, "con el modo en 0 no debe salir sonido (%d y %d)", (int)s[0], (int)s[1]);
    VERIFICAR(k260_estado(&k) == 0x0F, "las cuatro voces deberían estar sonando (estado %02X)", k260_estado(&k));
    memset(&k, 0, sizeof k);
    k260_reiniciar(&k);
    for (int v = 0; v < 4; v++) voz_cfg(&k, v, TONO_CADA_MUESTRA, 8, 0, 0x7F);
    k260_escribir(&k, 0x2C, 1 | (1 << 3));
    k260_escribir(&k, 0x2D, 1 | (1 << 3));
    k260_escribir(&k, 0x28, 0x0F);
    k260_escribir(&k, 0x2F, 2);
    k260_muestra(&k, rom_pos, sizeof rom_pos, s);
    VERIFICAR(s[0] == 32767 && s[1] == 0, "cuatro voces a la izquierda deben recortarse a 32767 (%d y %d)", (int)s[0], (int)s[1]);
    memset(&k, 0, sizeof k);
    k260_reiniciar(&k);
    for (int v = 0; v < 4; v++) voz_cfg(&k, v, TONO_CADA_MUESTRA, 8, 0, 0x7F);
    k260_escribir(&k, 0x2C, 1 | (1 << 3));
    k260_escribir(&k, 0x2D, 1 | (1 << 3));
    k260_escribir(&k, 0x28, 0x0F);
    k260_escribir(&k, 0x2F, 2);
    k260_muestra(&k, rom_neg, sizeof rom_neg, s);
    VERIFICAR(s[0] == -32768, "y a -32768 por el otro lado (%d)", (int)s[0]);
}

/* Tamaños de ROM: repetir si es potencia de 2, 0 fuera de la ROM si no lo es, dirección de 21 bits */
static void prueba_direcciones_de_rom(void)
{
    static uint8_t rom_1m[0x100000], rom_1_25m[0x140000];
    K260 k;
    for (unsigned i = 0; i < sizeof rom_1m; i++) rom_1m[i] = (uint8_t)(i * 7u + 3u);
    for (unsigned i = 0; i < sizeof rom_1_25m; i++) rom_1_25m[i] = (uint8_t)(i * 5u + 1u);
    memset(&k, 0, sizeof k);
    k260_reiniciar(&k);
    /* 1 MB: la dirección 0x100005 repite la 5 */
    voz_cfg(&k, 0, 0, 0, 0x100005, 0);
    VERIFICAR(k260_leer_rom(&k, rom_1m, sizeof rom_1m) == rom_1m[5], "1 MB debe repetir: 0x100005 es 5");
    VERIFICAR(k.voz[0].posicion == 1, "leer la ROM avanza la posición");
    /* la dirección es de 21 bits: 0x1FFFFF + 1 da 0x200000, que vuelve a 0 */
    voz_cfg(&k, 0, 0, 0, 0x1FFFFF, 0);
    k.voz[0].posicion = 0;
    VERIFICAR(k260_leer_rom(&k, rom_1m, sizeof rom_1m) == rom_1m[0x0FFFFF], "0x1FFFFF repite 0xFFFFF en 1 MB");
    VERIFICAR(k260_leer_rom(&k, rom_1m, sizeof rom_1m) == rom_1m[0], "0x200000 vuelve a 0 con 21 bits");
    /* 0x140000 (no es potencia de 2): lo que cae fuera de la ROM vale 0 */
    voz_cfg(&k, 0, 0, 0, 0x13FFFF, 0);
    k.voz[0].posicion = 0;
    VERIFICAR(k260_leer_rom(&k, rom_1_25m, sizeof rom_1_25m) == rom_1_25m[0x13FFFF], "el último byte de 0x140000");
    VERIFICAR(k260_leer_rom(&k, rom_1_25m, sizeof rom_1_25m) == 0, "0x140000 está fuera de la ROM y vale 0");
    voz_cfg(&k, 0, 0, 0, 0x1FFFFF, 0);
    k.voz[0].posicion = 1;
    VERIFICAR(k260_leer_rom(&k, rom_1_25m, sizeof rom_1_25m) == rom_1_25m[0], "0x200000 vuelve a 0 también con 0x140000");
    /* sin ROM */
    voz_cfg(&k, 0, 0, 0, 5, 0);
    k.voz[0].posicion = 0;
    VERIFICAR(k260_leer_rom(&k, NULL, 0) == 0, "con rom_tam 0 siempre se lee 0");
    /* la posición de lectura se envuelve a 16 bits */
    k.voz[0].posicion = 0xFFFF;
    k260_leer_rom(&k, rom_1m, sizeof rom_1m);
    VERIFICAR(k.voz[0].posicion == 0, "la posición de lectura se envuelve a 16 bits (%u)", (unsigned)k.voz[0].posicion);
}

int main(void)
{
    prueba_reinicio();
    prueba_posicion_inicial();
    prueba_apagar_tecla();
    prueba_pan();
    prueba_adpcm();
    prueba_bucle_y_fin();
    prueba_inversion();
    prueba_modo_y_recorte();
    prueba_direcciones_de_rom();
    printf("%d comprobaciones, %d fallos\n", comprobaciones, fallos);
    return fallos ? 1 : 0;
}
