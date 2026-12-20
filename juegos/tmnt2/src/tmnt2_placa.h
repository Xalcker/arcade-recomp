/*
 * Control de la placa de TMNT2: encendido, reset, cuadro, IRQ de vblank y watchdog. Los tiempos son los de MAME (ver
 * TMNT2_CICLOS_* en tmnt2.h).
 */
#ifndef TMNT2_PLACA_H
#define TMNT2_PLACA_H

#include "tmnt2.h"

/* Encendido: limpia la RAM y todo el estado de los dispositivos (la ROM, el sonido y las muestras ya cargados no se tocan),
 * carga la EEPROM (eeprom: 128 bytes, o NULL para una borrada) y hace el reset del 68000 */
void tmnt2_encender(Tmnt2 *g, const u8 *eeprom);

/* Reset de la placa (el del watchdog también): el 68000 y las líneas de la EEPROM; los datos de la EEPROM se conservan */
void tmnt2_reset(Tmnt2 *g);

/* Se llama después de cada instrucción: decide el vblank y el watchdog, y cuándo acaba el cuadro (devuelve 1). Si el watchdog
 * reinicia el 68000, deja reinicio_wd en 1. Es el `after` de m68k_run */
int tmnt2_despues(Tmnt2 *g);

/* Un cuadro de vídeo: desde el inicio de su fase hasta el siguiente */
void tmnt2_cuadro_inicio(Tmnt2 *g);
void tmnt2_cuadro(Tmnt2 *g);

#endif
