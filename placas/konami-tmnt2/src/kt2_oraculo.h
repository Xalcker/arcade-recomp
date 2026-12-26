/*
 * Lo que la placa konami-tmnt2 declara para el volcado del oráculo (placas/comun/src/oraculo.h). El de MAME es
 * placas/konami-tmnt2/mame/volcado_cuadros.lua. Un cuadro es una entrada del 68000 a la IRQ de nivel 4 (la del K052109). Regiones:
 *   ram, spr, pal                    la RAM principal (0x104000-0x107FFF), la de sprites (0x180000-0x183FFF) y la paleta
 *                                    (0x140000-0x140FFF)
 *   zram                             la RAM del Z80 (0xF000-0xF7FF), hasta donde lo lleva MAME (ver abajo)
 * Se observan las escrituras del Z80 al YM2151 (0xF800-0xF801), al K053260 (0xFA00-0xFA2F) y al aviso que rearma el NMI
 * (0xFC00), y las del 68000 al K053260, al disparo de la IRQ del Z80, a la EEPROM y al control, con las 64 primeras lecturas de las
 * monedas y la EEPROM.
 *
 * La RAM del Z80 no es la de la entrada a la IRQ: MAME avanza el Z80 solo hasta el límite de cada franja de tiempo, así que cuando
 * el 68000 lee el vector, el Z80 sigue donde acabó la última: en el vblank o en el primer disparo del K053260 que haya caído
 * después (docs/ORACULO.md). kt2_sonido_foto la da así, a media instrucción si la franja acaba ahí.
 */
#ifndef KT2_ORACULO_H
#define KT2_ORACULO_H

#include "kt2.h"
#include "oraculo.h"

/* Abre el volcado. set = nombre del set de MAME; max_cuadros = 0 no limita. 0 si va bien */
int  kt2_oraculo_abrir(Kt2 *g, const char *ruta, const char *set, uint64_t max_cuadros);
/* Tras cada instrucción (lo llama el planificador): si se atendió la IRQ, toma la muestra */
void kt2_oraculo_despues(Kt2 *g);
/* El 68000 reconoció la IRQ en ese ciclo: guarda la RAM del Z80 para su muestra */
void kt2_oraculo_iack(Kt2 *g, uint64_t fin_iack);

#endif
