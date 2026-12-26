/* Lo que una placa le dice al recompilador de su CPU, si es de la familia del 6809 (nucleos/m6809_gen, nucleos/konami_gen) */
#ifndef FAMILIA6809_PLACA_H
#define FAMILIA6809_PLACA_H

#include <stddef.h>
#include <stdint.h>

/* Dónde ve la CPU la ROM: una ventana con un banco y una parte fija hasta FFFF */
typedef struct {
    uint16_t banco_dir, banco_tam;
    uint8_t  banco_mascara;     /* los números de banco que hay; el banco n está en n * banco_tam de la ROM */
    uint16_t fija_dir;          /* desde ahí hasta FFFF, el final de la ROM */
    uint16_t banco_puerto;      /* si el banco se elige escribiendo en una dirección, cuál es */
    uint8_t  banco_bit;         /* y desde qué bit de lo escrito está el número */
} F6809GenMapa;

typedef struct {
    const char *programa;       /* nombre del ejecutable, para los mensajes ("simpsonsrecomp") */
    const char *prefijo;        /* el código escribe <prefijo>_gen.h e incluye <prefijo>_recomp.h */
    const char *set_padre;      /* el set por omisión */
    F6809GenMapa mapa;
    /* Carga el programa de un set, o una imagen cruda si `imagen` no es NULL. 0 si va bien, y deja la ROM y su tamaño. El puntero vale
     * hasta que el programa termina */
    int (*cargar)(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err, size_t errn);
} F6809GenPlaca;

#endif
