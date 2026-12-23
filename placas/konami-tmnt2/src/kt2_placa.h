/*
 * Control de la placa konami-tmnt2: encendido, reset, cuadro, IRQ de vblank y watchdog. Los tiempos son los de MAME (ver
 * KT2_CICLOS_* en kt2.h).
 */
#ifndef KT2_PLACA_H
#define KT2_PLACA_H

#include "kt2.h"

/* Encendido: deja la placa como al darle corriente (la ROM, el sonido y las muestras ya cargados no se tocan), carga la
 * EEPROM (eeprom: 128 bytes, o NULL para una borrada) y hace el reset del 68000. Con KT2_ENCENDIDO_BORRA a 1 limpia además
 * la RAM y el estado de los dispositivos; con 0 la estructura tiene que venir en cero */
void kt2_encender(Kt2 *g, const u8 *eeprom);

/* Reset de la placa (el del watchdog también): el 68000 y las líneas de la EEPROM; los datos de la EEPROM se conservan */
void kt2_reset(Kt2 *g);

/* Se llama después de cada instrucción: decide el vblank y el watchdog, y cuándo acaba el cuadro (devuelve 1). Si el
 * watchdog reinicia el 68000, deja reinicio_wd en 1 (el código recompilado tiene que saltar al PC del reinicio en vez de
 * seguir con el suyo). Es el `after` de m68k_run */
int kt2_despues(Kt2 *g);

/* Un cuadro de vídeo: desde el inicio de su fase hasta el siguiente. kt2_cuadro_inicio es lo que pasa al empezar (lo llaman
 * kt2_cuadro y kt2_cuadro_nativo) */
void kt2_cuadro_inicio(Kt2 *g);
void kt2_cuadro(Kt2 *g);

#endif
