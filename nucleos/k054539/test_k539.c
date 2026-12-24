/* Pruebas del K054539 común: registros, teclas, los tres formatos, bucle, reversa, el puerto 0x22D y la reverberación */
#include <stdio.h>
#include <string.h>

#include "k539.h"

static int total, fallos;

static void igual(const char *que, long obtenido, long esperado)
{
    total++;
    if (obtenido != esperado) {
        fallos++;
        printf("FALLA %s: %ld, se esperaba %ld\n", que, obtenido, esperado);
    }
}

#define ROM_TAM 0x10000u
static uint8_t rom[ROM_TAM];
static K539 k;

/* Voz 0 con volumen 0, sin reverberación audible (0x40 + 0xFF tope), pan central, desde `inicio` y a `tono` */
static void preparar(uint32_t inicio, uint32_t tono, uint8_t modo, uint8_t bucle)
{
    k539_iniciar(&k);
    k539_escribir(&k, 0x22F, 1);
    k539_escribir(&k, 0x00, (uint8_t)tono);
    k539_escribir(&k, 0x01, (uint8_t)(tono >> 8));
    k539_escribir(&k, 0x02, (uint8_t)(tono >> 16));
    k539_escribir(&k, 0x03, 0);
    k539_escribir(&k, 0x04, 0xFF);          /* la reverberación, lo más baja que se puede */
    k539_escribir(&k, 0x05, 0x18);
    k539_escribir(&k, 0x08, 0x00);
    k539_escribir(&k, 0x09, 0x10);          /* el bucle vuelve a 0x1000 */
    k539_escribir(&k, 0x0C, (uint8_t)inicio);
    k539_escribir(&k, 0x0D, (uint8_t)(inicio >> 8));
    k539_escribir(&k, 0x0E, (uint8_t)(inicio >> 16));
    k539_escribir(&k, 0x200, modo);
    k539_escribir(&k, 0x201, bucle);
}

/* Lo que sale por un canal con pan central y volumen 0: val * 1/4 * sqrt(7/14), truncado */
static long mezclado(int val) { return (long)(int32_t)(val * (0.25 * 0.70710678118654757)); }

static int posicion(void) { return k.regs[0x0C] | (k.regs[0x0D] << 8) | (k.regs[0x0E] << 16); }

int main(void)
{
    int32_t s[2];

    memset(rom, 0, sizeof rom);
    for (int i = 0; i < 16; i++) rom[0x100 + i] = (uint8_t)(0x10 + i);
    rom[0x108] = 0x80;                      /* fin de la muestra de 8 bits */
    for (int i = 0; i < 4; i++) rom[0x1000 + i] = 0x40;
    rom[0x1004] = 0x80;

    /* La posición se retiene hasta la tecla */
    preparar(0x101, 0x10000, 0x0, 0);
    igual("posicion antes de la tecla", posicion(), 0);
    k539_escribir(&k, 0x214, 1);
    igual("posicion con la tecla", posicion(), 0x101);
    igual("voz activa", k539_leer(&k, 0x22C, rom, ROM_TAM), 1);

    /* PCM de 8 bits: un byte por muestra, empezando por el siguiente a la posición */
    preparar(0x100, 0x10000, 0x0, 0);
    k539_escribir(&k, 0x214, 1);
    k539_muestra(&k, rom, ROM_TAM, s);
    igual("pcm8 primera izquierda", s[0], mezclado(0x1100));
    igual("pcm8 primera derecha", s[1], mezclado(0x1100));
    igual("pcm8 posicion", posicion(), 0x101);
    for (int i = 0; i < 6; i++) k539_muestra(&k, rom, ROM_TAM, s);
    igual("pcm8 septima", s[0], mezclado(0x1700));
    k539_muestra(&k, rom, ROM_TAM, s);
    igual("pcm8 fin", s[0], 0);
    igual("pcm8 fin suelta la voz", k539_leer(&k, 0x22C, rom, ROM_TAM), 0);

    /* Con bucle, el fin salta a la dirección del bucle y la voz sigue */
    preparar(0x106, 0x10000, 0x0, 1);
    k539_escribir(&k, 0x214, 1);
    k539_muestra(&k, rom, ROM_TAM, s);
    k539_muestra(&k, rom, ROM_TAM, s);
    igual("bucle", s[0], mezclado(0x4000));
    igual("bucle posicion", posicion(), 0x1000);
    igual("bucle voz viva", k539_leer(&k, 0x22C, rom, ROM_TAM), 1);

    /* A media velocidad, una muestra de cada dos repite */
    preparar(0x100, 0x8000, 0x0, 0);
    k539_escribir(&k, 0x214, 1);
    k539_muestra(&k, rom, ROM_TAM, s);
    igual("media: aun no avanza", s[0], 0);
    k539_muestra(&k, rom, ROM_TAM, s);
    igual("media: avanza", s[0], mezclado(0x1100));

    /* Al revés */
    preparar(0x105, 0x10000, 0x20, 0);
    k539_escribir(&k, 0x214, 1);
    k539_muestra(&k, rom, ROM_TAM, s);
    igual("reversa", s[0], mezclado(0x1400));
    igual("reversa posicion", posicion(), 0x104);

    /* PCM de 16 bits: dos bytes por muestra, el bajo primero */
    preparar(0x100, 0x10000, 0x4, 0);
    k539_escribir(&k, 0x214, 1);
    k539_muestra(&k, rom, ROM_TAM, s);
    igual("pcm16", s[0], mezclado(0x1312));
    igual("pcm16 posicion", posicion(), 0x102);

    /* DPCM: la posición cuenta medios bytes; el bajo primero */
    rom[0x200] = 0x00;
    rom[0x201] = 0x73;                      /* +4·256 y luego +64·256 */
    preparar(0x200, 0x10000, 0x8, 0);
    k539_escribir(&k, 0x214, 1);
    k539_muestra(&k, rom, ROM_TAM, s);     /* medio byte alto de 0x200: 0 */
    igual("dpcm cero", s[0], 0);
    k539_muestra(&k, rom, ROM_TAM, s);
    igual("dpcm nibble bajo", s[0], mezclado(4 * 0x100));
    k539_muestra(&k, rom, ROM_TAM, s);
    igual("dpcm nibble alto", s[0], mezclado(4 * 0x100 + 64 * 0x100));

    /* Apagado, no suena ni avanza */
    preparar(0x100, 0x10000, 0x0, 0);
    k539_escribir(&k, 0x214, 1);
    k539_escribir(&k, 0x22F, 0);
    k539_muestra(&k, rom, ROM_TAM, s);
    igual("apagado", s[0], 0);
    igual("apagado no avanza", posicion(), 0x100);

    /* Soltar la tecla */
    preparar(0x100, 0x10000, 0x0, 0);
    k539_escribir(&k, 0x214, 1);
    k539_escribir(&k, 0x215, 1);
    igual("tecla suelta", k539_leer(&k, 0x22C, rom, ROM_TAM), 0);

    /* Con el bit 7 de 0x22F la tecla no cambia el estado */
    preparar(0x100, 0x10000, 0x0, 0);
    k539_escribir(&k, 0x22F, 0x81);
    k539_escribir(&k, 0x214, 1);
    igual("sin actualizar", k539_leer(&k, 0x22C, rom, ROM_TAM), 0);

    /* El puerto 0x22D: ROM por bancos y la RAM */
    preparar(0, 0x10000, 0x0, 0);
    k539_escribir(&k, 0x22E, 0);
    igual("0x22d sin permiso", k539_leer(&k, 0x22D, rom, ROM_TAM), 0);
    k539_escribir(&k, 0x22F, 0x11);
    for (int i = 0; i < 0x100; i++) (void)k539_leer(&k, 0x22D, rom, ROM_TAM);
    igual("0x22d lee la rom y avanza", k539_leer(&k, 0x22D, rom, ROM_TAM), 0x10);
    k539_escribir(&k, 0x22E, 0x80);
    k539_escribir(&k, 0x22D, 0x5A);
    k539_escribir(&k, 0x22E, 0x80);
    igual("0x22d ram", k539_leer(&k, 0x22D, rom, ROM_TAM), 0x5A);

    /* La reverberación: lo que entra en la RAM sale por los dos canales cuando el puntero llega */
    preparar(0x100, 0x10000, 0x0, 0);
    k539_escribir(&k, 0x04, 0);             /* a la reverberación: val / 8 */
    k539_escribir(&k, 0x06, 0x10);          /* retardo 0x10 >> 3 = 2 */
    k539_escribir(&k, 0x214, 1);
    k539_muestra(&k, rom, ROM_TAM, s);
    k539_escribir(&k, 0x215, 1);
    k539_muestra(&k, rom, ROM_TAM, s);
    igual("reverberacion todavia no", s[0], 0);
    k539_muestra(&k, rom, ROM_TAM, s);
    igual("reverberacion", s[0], 0x1100 / 8);
    igual("reverberacion derecha", s[1], 0x1100 / 8);

    /* El reinicio apaga las voces y borra la RAM */
    k539_reiniciar(&k);
    igual("reinicio 22c", k.regs[0x22C], 0);
    igual("reinicio 22f", k.regs[0x22F], 0);
    igual("reinicio ram", k.ram[0x2000], 0);

    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos ? 1 : 0;
}
