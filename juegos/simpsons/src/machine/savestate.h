/*
 * Estados guardados: toda la máquina (CPU principal, Z80, RAM, chips de video
 * y sonido, EEPROM) en un bloque de bytes. No incluye las ROMs. El estado no
 * depende de si el código corre recompilado o interpretado, así que se puede
 * cargar en cualquier modo.
 */
#ifndef SAVESTATE_H
#define SAVESTATE_H

#include <stddef.h>
#include <stdint.h>
#include "simpsons.h"

size_t state_size(void);
/* Posición y tamaño del último cuadro de video dentro del bloque de estado. */
void state_frame_range(size_t *off, size_t *len);
/* Escribe el estado en buf (de state_size() bytes). */
void state_save(const Machine *m, uint8_t *buf);
/* Devuelve 0 si se cargó; -1 si el bloque no es de esta versión. */
int state_load(Machine *m, const uint8_t *buf, size_t len);

/* Lo mismo que un archivo de estado, en memoria: el bloque de estado y una cola con la versión del juego.
 * state_file_size: sus bytes. state_write escribe en buf (de state_file_size() bytes) y devuelve los escritos.
 * state_read: como state_load_file, con los len bytes ya leídos (-1 si len es 0). */
size_t state_file_size(void);
size_t state_write(const Machine *m, uint8_t *buf);
int state_read(Machine *m, const uint8_t *buf, size_t len);

int state_save_file(const Machine *m, const char *path);
/* 0 si se cargó, -1 si no existe o no se pudo leer, -2 si es de otra versión del programa (el
 * formato del estado cambió) y -3 si es de otra versión del juego (otro set de MAME); en ese
 * caso state_file_set() dice de cuál. */
int state_load_file(Machine *m, const char *path);
const char *state_file_set(void);

#endif
