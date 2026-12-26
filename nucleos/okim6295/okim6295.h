/*
 * OKI MSM6295: cuatro voces ADPCM de 4 bits sobre 256 KiB de muestras. Port a C de okim6295.cpp de MAME 0.289 (ver
 * PROCEDENCIA.md), con la aritmética en enteros. El ADPCM es el de nucleos/oki_adpcm.
 *
 * Los primeros bytes de la ROM son la tabla de frases: 8 por frase, con el inicio y el fin (18 bits cada uno). Un comando
 * 1xxxxxxx elige la frase y el byte siguiente dice en qué voces (bits 4 a 7) y con qué atenuación (bits 0 a 3); una voz que ya
 * suena no se vuelve a arrancar. Un byte 0xxxxxxx sin frase pendiente calla las voces de los bits 3 a 6. Al leer: 0xF0 y un bit
 * por voz que suena.
 *
 * El chip saca una muestra cada 132 ciclos de su reloj con el pin 7 alto y cada 165 con el pin 7 bajo: la frecuencia y el
 * momento de cada muestra los pone la placa.
 */
#ifndef OKIM6295_H
#define OKIM6295_H

#include <stdint.h>

#define OKIM_ROM_TAM 0x40000u

typedef struct {
    uint32_t base;              /* byte de la ROM en que empieza la frase */
    uint32_t muestra, total;    /* muestras (nibbles) ya sacadas y las de la frase */
    int16_t  senal;             /* ADPCM: señal de 12 bits y paso (0 a 48) */
    uint8_t  paso;
    uint8_t  volumen;           /* en treintaidosavos */
    uint8_t  sonando;
} OkimVoz;

typedef struct {
    OkimVoz voz[4];
    int16_t frase;              /* la elegida por el primer byte de un comando; -1: ninguna */
} Okim6295;

void okim_iniciar(Okim6295 *o);
void okim_escribir(Okim6295 *o, const uint8_t *rom, uint8_t dato);      /* rom: OKIM_ROM_TAM bytes */
uint8_t okim_leer(const Okim6295 *o);
/* Una muestra: la suma de las voces, en 2048avos del fondo de escala (cada voz, de -2048 a 2047) */
int32_t okim_muestra(Okim6295 *o, const uint8_t *rom);

#endif
