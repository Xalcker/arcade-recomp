/*
 * El estado guardado de CPS1: todo lo que cambia vive en Cps1, en su Cps1Sonido y, en algunos piratas, en la RAM extra. Se
 * guarda eso, sin las ROM ni los punteros, con el envoltorio de nucleos/estado. Se guarda y se carga entre dos cuadros.
 */
#ifndef CPS1_ESTADO_H
#define CPS1_ESTADO_H

#include "cps1.h"

/* El CRC-32 del programa del set cargado, con el que un estado sabe de qué set es. Se calcula una vez, tras cargar */
u32 cps1_estado_programa(const Cps1 *g);

/* Lo máximo que ocupa el estado de esta placa */
size_t cps1_estado_tam(const Cps1 *g);

/* Los bytes escritos en dst, o 0 si no caben o no hay memoria */
size_t cps1_estado_escribir(const Cps1 *g, u32 programa, u8 *dst, size_t cabe);

/* 0 si va bien; si no, 1, un mensaje en err y la placa queda como estaba */
int cps1_estado_leer(Cps1 *g, u32 programa, const u8 *src, size_t tam, char *err, size_t errn);

/* Lo mismo con un archivo */
int cps1_estado_guardar(const Cps1 *g, const char *ruta, char *err, size_t errn);
int cps1_estado_cargar(Cps1 *g, const char *ruta, char *err, size_t errn);

#endif
