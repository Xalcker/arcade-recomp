/*
 * Escribe capturas PNG (RGB de 8 bits) sin zlib: los datos van en bloques «stored» (sin comprimir). Basta para comparar con
 * las de MAME (tools/oraculo/oraculo.py imagenes).
 */
#ifndef ARCADE_PNG_H
#define ARCADE_PNG_H

#include <stdint.h>

/* rgb: ancho * alto * 3 bytes, fila a fila. 0 si va bien */
int png_escribir_rgb(const char *ruta, const uint8_t *rgb, int ancho, int alto);

#endif
