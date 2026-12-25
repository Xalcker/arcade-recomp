/*
 * El estado guardado de una placa, en memoria o en un archivo. La placa solo dice qué memoria lo forma, qué campos de ella no
 * son del estado y qué anillos de audio se pueden recortar (<placa>_estado); lo demás se hace aquí igual para todas.
 *
 * Todo lo que cambia tiene que vivir en esa memoria: sin variables de archivo en la placa ni en los núcleos (solo tablas que se
 * calculan una vez). El archivo trae el CRC-32 del programa y se rechaza si es de otro set, y el tamaño del bloque: no sirve
 * entre versiones del emulador. Se guarda y se carga entre dos cuadros, no a mitad de uno.
 */
#ifndef ESTADO_PLACA_H
#define ESTADO_PLACA_H

#include <stddef.h>
#include <stdint.h>

/* El formato del archivo. El normal es el de nucleos/estado; Sunset Riders conserva el que ya tenía */
typedef struct {
    size_t (*cota)(size_t n);           /* lo máximo que ocupa un bloque de n bytes */
    /* Los bytes escritos en dst, o 0 si no caben */
    size_t (*escribir)(uint8_t *dst, size_t cabe, uint32_t programa, const uint8_t *datos, size_t n);
    /* Deja los n bytes del bloque en `datos`, que puede quedar a medias. 0 si va bien; si no, 1 y un mensaje en err */
    int (*leer)(uint8_t *datos, size_t n, const uint8_t *src, size_t tam, uint32_t programa, char *err, size_t errn);
} EstadoFormato;

#define ESTADO_TRAMOS  8
#define ESTADO_APARTES 12
#define ESTADO_ANILLOS 6

typedef struct {
    uint32_t magia, version;            /* del envoltorio de nucleos/estado */
    const EstadoFormato *formato;       /* NULL = nucleos/estado, con esa magia y esa versión */
    const uint8_t *rom;                 /* el programa, para su CRC-32. NULL = ya está calculado en `programa` */
    size_t rom_tam;
    uint32_t programa;
    /* La memoria de la placa, en el orden en que va en el archivo */
    struct { void *dir; size_t tam; } tramos[ESTADO_TRAMOS];
    int n_tramos;
    /* Lo que está en un tramo y no es del estado: al cargar se conserva lo que había */
    struct { void *dir; size_t tam; int se_escribe; } apartes[ESTADO_APARTES];
    int n_apartes;
    /* Anillos de audio: solo va lo que todavía se va a leer */
    struct { void *dir; size_t elem; uint32_t n; uint64_t desde, hasta; } anillos[ESTADO_ANILLOS];
    int n_anillos;
    int sobran;                         /* lo que no cupo en las tablas: con algo fuera, ni se guarda ni se carga */
} EstadoPlaca;

/* --- Lo que llama la placa para describirse; `e` empieza en ceros. Si algo no cabe hay que subir los límites de arriba --- */

void estado_tramo(EstadoPlaca *e, void *dir, size_t tam);
/* Punteros y ROM: en el archivo van a cero */
void estado_aparte(EstadoPlaca *e, void *dir, size_t tam);
#define ESTADO_APARTE(e, campo) estado_aparte((e), &(campo), sizeof (campo))
/* Los interruptores del gabinete: van en el archivo como están, pero cargar un estado no los mueve */
void estado_del_gabinete(EstadoPlaca *e, void *dir, size_t tam);
/* Un anillo de n elementos de `elem` bytes en el que el elemento i está en i % n: quedan los de [desde, hasta) y lo demás va a
 * cero, que casi no ocupa */
void estado_anillo(EstadoPlaca *e, void *dir, size_t elem, uint32_t n, uint64_t desde, uint64_t hasta);
/* Desde qué muestra de un chip hacen falta las suyas, si ya se mezclaron `mezcladas` muestras de salida remuestreando de fs a
 * ft: el remuestreador todavía mira un poco hacia atrás */
uint64_t estado_flujo_desde(uint64_t mezcladas, uint64_t fs, uint64_t ft);

/* --- El estado --- */

/* Lo máximo que ocupa */
size_t estado_placa_tam(const EstadoPlaca *e);
/* Los bytes escritos en dst, o 0 si cabe < estado_placa_tam(e) o falta memoria */
size_t estado_placa_escribir(const EstadoPlaca *e, uint8_t *dst, size_t cabe);
/* Carga el estado en la memoria de la placa, que ya tiene las ROM de su set. 0 si va bien; si no, 1, un mensaje en err y la
 * placa queda como estaba */
int estado_placa_leer(const EstadoPlaca *e, const uint8_t *src, size_t tam, char *err, size_t errn);
/* Lo mismo con un archivo */
int estado_placa_guardar(const EstadoPlaca *e, const char *ruta, char *err, size_t errn);
int estado_placa_cargar(const EstadoPlaca *e, const char *ruta, char *err, size_t errn);

#endif
