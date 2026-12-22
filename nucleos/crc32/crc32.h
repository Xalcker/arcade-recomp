/* CRC-32 estándar (polinomio 0xEDB88320), el de MAME y el de zip */
#ifndef CRC32_H
#define CRC32_H

#include <stddef.h>
#include <stdint.h>

uint32_t crc32_calcular(const void *datos, size_t n);

#endif
