/*
 * Lo que CPS1 declara para el volcado del oráculo (placas/comun/src/oraculo.h). El cuadro es cada entrada del 68000 a la IRQ
 * de vblank. El de MAME es placas/cps1/mame/volcado_cuadros.lua y escribe las mismas regiones y los mismos sucesos.
 *
 * G2 compara la RAM de trabajo y la RAM de vídeo, entera y sin las pilas (ver la ficha, «Regiones del oráculo»). Si la placa
 * tiene sonido (G5), además la RAM del Z80 cuando el 68000 reconoce la IRQ y lo que el Z80 escribe en los chips. Con la placa QSound, esa RAM
 * son las dos que comparte con el 68000, y se anota también lo que este escribe en su EEPROM.
 */
#ifndef CPS1_ORACULO_H
#define CPS1_ORACULO_H

#include "cps1.h"
#include "oraculo.h"

/* Abre el volcado. `max_cuadros` 0 = sin límite. 0 si va bien */
int cps1_oraculo_abrir(Cps1 *g, const char *ruta, const char *juego, const char *set, uint64_t max_cuadros);

/* Tras cada instrucción, con el volcado abierto */
void cps1_oraculo_despues(Cps1 *g);
/* El Z80 escribe en sus chips (0xF000-0xF00F, o 0xD000-0xD003 con la placa QSound). Con `siguiente`, la escritura es del cuadro que
 * todavía no ha empezado */
void cps1_oraculo_audio(Cps1 *g, u16 a, u8 dato, int siguiente);

#endif
