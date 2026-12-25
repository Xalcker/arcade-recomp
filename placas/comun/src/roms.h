/*
 * Carga de los sets de una placa, por regiones, como MAME: cada juego trae una tabla (generada desde su ficha.md con
 * placas/comun/tools/sets_desde_ficha.py) y la placa dice dónde quiere cada región. No sabe nada de ninguna placa.
 *
 * Cada fila de la tabla es un trozo de un archivo: desde qué byte, cuántos, a qué dirección de qué región y de qué forma. Se
 * aplican en orden, primero los comunes a todos los sets y luego los del set, y un trozo posterior tapa lo que hubiera (así
 * carga MAME; hay piratas que reparten un archivo en varios sitios o lo repiten).
 *
 * La carpeta es la del set padre: los archivos de un clon se buscan en carpeta/<clon>/, en carpeta/ y en las carpetas de los
 * demás sets (hay clones que comparten archivos entre sí), con su nombre o con el que tienen en el padre («merge» de MAME). Se
 * toma el primero cuyo tamaño, CRC-32 y SHA-1 coinciden. No se piden las ROM que MAME lista y la placa no lee (las lógicas
 * programables y las regiones sin uso). Donde MAME no tiene un volcado, la región queda en ceros.
 */
#ifndef ROMS_H
#define ROMS_H

#include <stddef.h>
#include <stdint.h>

/* Cómo van los bytes de un trozo dentro de su región (entre paréntesis, la macro de MAME) */
enum {
    ROM_LINEAL,         /* seguidos (ROM_LOAD, ROM_LOAD16_WORD) */
    ROM_INTERCAMBIO,    /* palabras con los dos bytes al revés (ROM_LOAD16_WORD_SWAP) */
    ROM_BYTE,           /* un byte de cada 2 (ROM_LOAD16_BYTE) */
    ROM_PALABRA32,      /* dos bytes de cada 4 (ROM_LOAD32_WORD) */
    ROM_PALABRA64,      /* dos bytes de cada 8 (ROM_LOAD64_WORD) */
    ROM_BYTE64,         /* un byte de cada 8 (ROM_LOAD64_BYTE) */
    ROM_PARES64,        /* de cada 8, los bytes 0 y 2 (lo arma así el driver de sf2m8) */
    ROM_MODOS
};

typedef struct {
    const char *nombre;     /* archivo en el set */
    const char *merge;      /* nombre en el padre, o NULL */
    uint32_t tam;           /* del archivo entero */
    uint32_t crc;           /* CRC-32 de MAME */
    const char *sha1;       /* SHA-1 de MAME */
    uint8_t region;         /* de la placa; la 0 es siempre el programa de la CPU principal */
    uint8_t modo;           /* ROM_LINEAL... */
    uint8_t bits07;         /* 1: cada byte entra con los bits 0 y 7 cambiados (sf2rk) */
    uint32_t desde, largo;  /* el trozo del archivo */
    uint32_t desp;          /* desplazamiento en la región */
} RomTrozo;

typedef struct {
    const char *set;
    const RomTrozo *trozos;
    int n;
    int sin_volcado;        /* ROM del programa o de los chips que MAME no tiene volcadas: el set está incompleto */
    unsigned opciones;      /* lo que el set tiene distinto en la placa: los bits son de cada placa */
} RomSet;

typedef struct {
    const char *id;         /* el set padre */
    const RomSet *sets;     /* el padre es el 0 */
    int n;
    const RomTrozo *comunes;    /* los trozos que llevan todos los sets, o NULL */
    int n_comunes;
} RomJuego;

/* Cuántos elementos tiene una tabla */
#define ROM_N(t) ((int)(sizeof (t) / sizeof (t)[0]))

/* Dónde va una región y cuánto mide. Con tam 0, sus archivos no se piden; con datos NULL y su tamaño, se comprueban pero no se
 * guardan */
typedef struct {
    uint8_t *datos;
    uint32_t tam;
} RomRegion;

/* El set de ese nombre, o NULL con un mensaje en err (que puede ser NULL si errn es 0) */
const RomSet *roms_set(const RomJuego *j, const char *set, char *err, size_t errn);

/* El nombre del set i-ésimo (el padre es el 0), o NULL fuera de rango */
const char *roms_nombre(const RomJuego *j, int i);

/* Cuántos archivos distintos lee el set */
int roms_archivos(const RomJuego *j, const RomSet *s);

/* Hasta dónde llegan los archivos del set en una región: el byte siguiente al último que se carga (par) */
uint32_t roms_fin(const RomJuego *j, const RomSet *s, int region);

/* Copia un trozo a su región. `datos` es el archivo entero (t->tam bytes) y `region` mide `tam_region`; 1 si el trozo no sale
 * del archivo o no cabe en la región (no escribe nada). */
int roms_colocar(uint8_t *region, uint32_t tam_region, const RomTrozo *t, const uint8_t *datos);

/* Carga un set en las regiones de la placa (indexadas por RomTrozo.region). Primero lee y comprueba todos los archivos que
 * hacen falta: si uno falla no toca ninguna región. Luego las pone en cero y las llena. 0 si va bien; si no, 1 y un mensaje en
 * err. */
int roms_cargar(const RomJuego *j, const char *carpeta, const char *set, const RomRegion *regiones, int n_regiones, char *err,
                size_t errn);

/* Una imagen cruda del programa de la CPU principal (en el orden del bus, de 8 a `maximo` bytes) en la región 0, sin comprobar
 * nada más; las demás regiones quedan en cero. Es para las pruebas sin las ROM de ningún juego. 0 si va bien. */
int roms_imagen(const char *ruta, uint32_t maximo, const RomRegion *regiones, int n_regiones, char *err, size_t errn);

#endif
