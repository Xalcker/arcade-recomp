/*
 * El estado guardado de la placa konami-tmnt2 (placas/comun/src/estado_placa.h): el 68000, la RAM, los chips, el Z80, el
 * YM2151, el K053260, la EEPROM, los contadores y el audio pendiente. Es la estructura Kt2 del juego entera, con las ROM
 * (programa, Z80 y muestras) y los punteros a cero. El renderizador (kt2_video.h) no forma parte: toma sus fotos otra vez en
 * el cuadro siguiente a la carga.
 */
#ifndef KT2_ESTADO_H
#define KT2_ESTADO_H

#include "estado_placa.h"
#include "kt2.h"

/* Describe el estado de g */
void kt2_estado(Kt2 *g, EstadoPlaca *e);

/* El formato del archivo, de cada juego (juegos/<id>/src/kt2_formato.c) */
typedef struct {
    u32 magia, version;
    const EstadoFormato *propio;        /* NULL = el de nucleos/estado, con esa magia y esa versión */
} Kt2Formato;
extern const Kt2Formato kt2_formato;

#endif
