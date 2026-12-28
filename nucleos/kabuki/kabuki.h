/*
 * Kabuki: el módulo de Capcom que lleva un Z80 y un programa cifrado. Cada byte se descifra según su dirección, y de dos maneras: una si el Z80 lo lee
 * como código de instrucción y otra si lo lee como dato (también los operandos de una instrucción). La clave es de cada juego. Port a C de kabuki.cpp
 * de MAME 0.289 (ver PROCEDENCIA.md).
 */
#ifndef KABUKI_H
#define KABUKI_H

#include <stdint.h>

/* La clave de un juego. En cambio_1 y cambio_2, cada cifra hexadecimal es qué bit decide si se cambian dos bits vecinos */
typedef struct {
    uint32_t cambio_1, cambio_2;
    uint16_t suma;              /* se le suma a la dirección */
    uint8_t  xor_;
} KabukiClave;

/* Descifra `n` bytes que el Z80 ve desde la dirección `dir`: `codigo`, lo que lee como instrucción, y `datos`, lo que lee como dato. `cifrado` puede ser
 * el mismo arreglo que `datos` */
void kabuki_descifrar(const KabukiClave *k, const uint8_t *cifrado, uint8_t *codigo, uint8_t *datos, uint32_t dir, uint32_t n);

#endif
