/*
 * Lector de .zip para las ROM: el índice del final del archivo y, de uno en uno, los archivos que se piden, guardados tal cual o con
 * deflate. No usa zlib. Lo comparten el cargador de los juegos (placas/comun/src/roms.c) y `arcade`.
 *
 * Los archivos se buscan por su tamaño y su CRC-32, que vienen en el índice, y no por su nombre. Así da igual cómo esté hecho el set:
 *
 *   merged       <padre>.zip trae también los clones, cada uno en su carpeta y a veces con otro nombre que el de MAME
 *   split        cada <set>.zip trae solo lo suyo, y lo demás está en el del padre
 *   non-merged   cada <set>.zip lo trae todo
 */
#ifndef ZIP_H
#define ZIP_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t tam, crc;          /* ya descomprimido */
    uint32_t comprimido;        /* cuánto ocupa en el zip */
    uint32_t desde;             /* dónde está su cabecera */
    uint16_t metodo, banderas;
} ZipArchivo;

typedef struct {
    FILE *f;
    uint32_t tam;
    ZipArchivo *archivo;
    int n;
} Zip;

/* Lee el índice. 1 si se abrió; si no, 0, con el motivo en `mal`, o NULL si no existe */
int zip_abrir(Zip *z, const char *ruta, const char **mal);
/* El primero con ese tamaño y ese CRC-32, o -1 */
int zip_buscar(const Zip *z, uint32_t tam, uint32_t crc);
/* Descomprime uno en `datos` (sus `tam` bytes) y comprueba su CRC-32. NULL si va bien; si no, el motivo */
const char *zip_leer(Zip *z, int i, uint8_t *datos);
void zip_cerrar(Zip *z);

/* Los .zip de una carpeta donde puede estar un set. Se abren en orden y solo cuando lo que se busca no está en los anteriores */
typedef struct {
    const char *carpeta;
    char **nombre;              /* sin «.zip» */
    Zip *zip;
    int n, vistos;
    int abiertos;               /* cuántos de los vistos existen y se pueden leer */
    char motivo[1300];          /* del primero que existe y falló, con su ruta; vacío si ninguno */
} Zips;

/* `carpeta` tiene que durar lo que `z` */
void zips_empezar(Zips *z, const char *carpeta);
/* Uno más, al final; si ya estaba, no hace nada. 0 si va bien */
int zips_agregar(Zips *z, const char *nombre);
/* La ROM de un dispositivo de MAME no va en los sets de los juegos, sino en el .zip del dispositivo. Aquí se llama «dispositivo/archivo»
 * (qsound/dl-1425.bin): agrega ese .zip, el que esté con los demás y el que esté junto a la carpeta. Con otro nombre no hace nada */
int zips_agregar_dispositivo(Zips *z, const char *archivo);
/* 1 si alguno tiene un archivo con ese tamaño y ese CRC-32. Con `datos`, además lo descomprime y lo comprueba, y si el de un zip está
 * dañado, sigue con los demás */
int zips_leer(Zips *z, uint32_t tam, uint32_t crc, uint8_t *datos);
void zips_libre(Zips *z);

#endif
