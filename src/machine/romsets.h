/*
 * Versiones (sets de MAME) de The Simpsons y búsqueda de sus archivos de ROM.
 * Módulo portable en C99 puro; lo usan el juego, el launcher y el recompilador.
 * La lista de versiones está en romsets.def.
 */
#ifndef ROMSETS_H
#define ROMSETS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RomFile {
    const char *name; /* nombre del archivo en MAME */
    uint32_t crc;     /* CRC32 esperado */
} RomFile;

typedef struct RomSet {
    const char *id;     /* nombre del set en MAME (y de su carpeta): "simpsons", "simpsons2pj"... */
    const char *parent; /* set del que es clon ("" en el principal) */
    int players;        /* jugadores del gabinete: 4 o 2 */
    const char *title;  /* nombre para mostrar (UTF-8) */
    RomFile prog[4];    /* programa de la CPU principal: regiones 0x00000, 0x20000, 0x40000, 0x60000 */
    RomFile audio;      /* programa del Z80 */
    RomFile nv;         /* EEPROM de fábrica */
} RomSet;

/* Archivo común a todas las versiones (gráficos y sonido). */
typedef struct RomCommon {
    const char *name;
    size_t size;
    uint32_t crc;
} RomCommon;

#define ROMSET_PROG_SIZE 0x20000u /* cada ROM de programa y la del Z80 */
#define ROMSET_NV_SIZE 128u
#define ROMSET_PARENT 0           /* el set principal es siempre el índice 0 */

int romset_count(void);
const RomSet *romset_get(int i);
int romset_find(const char *id); /* índice, o -1 si no existe */
const RomCommon *romset_common(int *count);

/* Busca el archivo f de la versión 'set' (de tamaño 'size') bajo 'root': primero en
 * root/<id del set>, luego en root y por último en la carpeta de cada una de las demás
 * versiones; en cada carpeta prueba su nombre y después los nombres alternativos con el
 * mismo CRC en otras versiones. Solo acepta archivos del tamaño esperado. Devuelve 0 y
 * escribe la ruta (con «/») o -1 si no está. */
int romset_locate(const char *root, int set, const RomFile *f, size_t size, char *path, size_t pathlen);

/* ¿Están todos los archivos de la versión (con el tamaño correcto)? 0 = sí; si no, -1 y 'why'
 * dice qué falta. No comprueba CRC (eso lo avisa la carga). */
int romset_check(const char *root, int set, char *why, size_t whylen);
/* Lo mismo, pero solo el programa de las dos CPU (lo que necesita el recompilador). */
int romset_check_program(const char *root, int set, char *why, size_t whylen);

uint32_t romset_crc32(const uint8_t *p, size_t n);

/* Archivo de cobertura de una versión a partir del del set principal: ese mismo para el principal
 * y <carpeta>/<id>_cov.txt para los demás. */
void romset_coverage_path(const char *parent_cov, int set, char *out, size_t outlen);

#ifdef __cplusplus
}
#endif

#endif
