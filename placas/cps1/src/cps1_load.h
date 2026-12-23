/*
 * Carga de los sets de CPS1. La tabla de cada juego (juegos/<id>/src/<id>_sets.c) se genera desde su ficha.md con
 * placas/cps1/tools/sets_desde_ficha.py; el código que la lee es este, común a los cuatro.
 *
 * Cada fila de la tabla es un trozo de un archivo: desde qué byte, cuántos, a qué dirección de qué región y de qué forma.
 * Se aplican en orden, y un trozo posterior tapa lo que hubiera (así carga MAME; hay piratas que reparten un archivo en
 * varios sitios o lo repiten).
 *
 * La carpeta es la del set padre: los archivos de un clon se buscan en carpeta/<clon>/, en carpeta/ y en las carpetas de
 * los demás sets (hay clones que comparten archivos entre sí), con su nombre o con el que tienen en el padre («merge» de
 * MAME). Se toma el primero cuyo tamaño, CRC-32 y SHA-1 coinciden. No se piden las ROM que MAME lista y la placa no lee
 * (las lógicas programables y las regiones sin uso). Donde MAME no tiene un volcado, la región queda en ceros.
 */
#ifndef CPS1_LOAD_H
#define CPS1_LOAD_H

#include <stddef.h>
#include <stdint.h>

#include "cps1.h"

enum { CPS1_REG_PROG, CPS1_REG_GFX, CPS1_REG_Z80, CPS1_REG_OKI, CPS1_REGIONES };

/* Cómo van los bytes de un trozo dentro de su región (entre paréntesis, la macro de MAME) */
enum {
    CPS1_LINEAL,        /* seguidos (ROM_LOAD, ROM_LOAD16_WORD) */
    CPS1_INTERCAMBIO,   /* palabras con los dos bytes al revés (ROM_LOAD16_WORD_SWAP) */
    CPS1_BYTE,          /* un byte de cada 2 (ROM_LOAD16_BYTE) */
    CPS1_PALABRA64,     /* dos bytes de cada 8 (ROM_LOAD64_WORD) */
    CPS1_BYTE64,        /* un byte de cada 8 (ROM_LOAD64_BYTE) */
    CPS1_PARES64        /* de cada 8, los bytes 0 y 2 (lo arma así el driver de sf2m8) */
};

typedef struct {
    const char *nombre;     /* archivo en el set */
    const char *merge;      /* nombre en el padre, o NULL */
    uint32_t tam;           /* del archivo entero */
    uint32_t crc;           /* CRC-32 de MAME */
    const char *sha1;       /* SHA-1 de MAME */
    uint8_t region;         /* CPS1_REG_* */
    uint8_t modo;           /* CPS1_LINEAL... */
    uint8_t bits07;         /* 1: cada byte entra con los bits 0 y 7 cambiados (sf2rk) */
    uint32_t desde, largo;  /* el trozo del archivo */
    uint32_t desp;          /* desplazamiento en la región */
} Cps1Trozo;

typedef struct {
    const char *set;
    const Cps1Trozo *trozos;
    int n;
    uint32_t gfx_tam;       /* tamaño de la región de gráficos */
    int sin_volcado;        /* ROM del programa o de los chips que MAME no tiene volcadas: el set está incompleto */
    int ram_extra;          /* 1: la placa tiene además la RAM de 0xE00000 y 0xFEFF00 */
} Cps1Set;

typedef struct {
    const char *id;         /* el set padre */
    const Cps1Set *sets;    /* el padre es el 0 */
    int n;
    int mhz;                /* reloj del 68000 */
} Cps1Juego;

/* El que define la tabla de cada juego */
extern const Cps1Juego cps1_juego;

const Cps1Set *cps1_buscar_set(const Cps1Juego *j, const char *set);

/* Cuántos archivos distintos lee el set */
int cps1_archivos(const Cps1Set *s);

/* Hasta dónde llega el programa del set: el byte siguiente al último que carga en la región del 68000 (par) */
uint32_t cps1_tam_programa(const Cps1Set *s);

/* Copia un trozo a su región. `datos` es el archivo entero (t->tam bytes) y `region` mide `tam_region`; 1 si el trozo no
 * sale del archivo o no cabe en la región (no escribe nada). */
int cps1_colocar(uint8_t *region, uint32_t tam_region, const Cps1Trozo *t, const uint8_t *datos);

/* Carga un set en la placa (programa, Z80, muestras y gráficos). La memoria de gráficos y la RAM extra del set se
 * reservan aquí y las suelta cps1_liberar. Deja puestos el perfil de E/S del set y el reloj. 0 si va bien; si no, 1 y un
 * mensaje en err. */
int cps1_cargar_set(Cps1 *g, const Cps1Juego *j, const char *carpeta, const char *set, char *err, size_t errn);

/* Carga una imagen cruda del programa del 68000 (en el orden del bus) en g->rom, sin comprobar nada más. Es para las
 * pruebas sin las ROM de ningún juego. 0 si va bien. */
int cps1_cargar_imagen(Cps1 *g, const char *ruta, char *err, size_t errn);

void cps1_liberar(Cps1 *g);

#endif
