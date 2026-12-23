/*
 * Volcado por cuadro del oráculo (formato v1, docs/ORACULO.md) en CPS1. El cuadro es cada entrada del 68000 a la IRQ de
 * vblank; la muestra se toma con el contexto ya apilado y antes de la primera instrucción del manejador. El de MAME es
 * placas/cps1/mame/volcado_cuadros.lua y escribe las mismas regiones y los mismos sucesos.
 *
 * G2 compara la RAM de trabajo y la RAM de vídeo, entera y sin las pilas (ver la ficha, «Regiones del oráculo»). Si la placa
 * tiene sonido (G5), además la RAM del Z80 cuando el 68000 reconoce la IRQ y lo que el Z80 escribe en los chips.
 */
#ifndef CPS1_ORACULO_H
#define CPS1_ORACULO_H

#include "cps1.h"

/* Un tramo de la RAM de trabajo que se compara aparte: desde la dirección `dir`, `tam` bytes */
typedef struct { u32 dir, tam; } Cps1Tramo;

extern int cps1_oraculo_activo;

/* Abre el volcado. `max_cuadros` 0 = sin límite. 0 si va bien */
int cps1_oraculo_abrir(Cps1 *g, const char *ruta, const char *juego, const char *set, uint64_t max_cuadros);
void cps1_oraculo_cerrar(void);         /* escribe el pie */
int cps1_oraculo_hecho(void);           /* 1 al llegar a max_cuadros */
void cps1_oraculo_binarios(const char *carpeta);    /* además, la RAM y la RAM de vídeo de cada muestra en carpeta/ */

/* Ganchos de la placa */
void cps1_oraculo_irq(Cps1 *g, int nivel);
void cps1_oraculo_despues(Cps1 *g);
void cps1_oraculo_lectura(Cps1 *g, u32 a, u16 valor, int bytes);
void cps1_oraculo_escritura(Cps1 *g, u32 a, u16 dato, u16 mascara);
/* El Z80 escribe en 0xF000-0xF00F. Con `siguiente`, la escritura es del cuadro que todavía no ha empezado */
void cps1_oraculo_audio(Cps1 *g, u16 a, u8 dato, int siguiente);

#endif
