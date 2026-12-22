/*
 * Registro de accesos a memoria para la validación lockstep: el bloque
 * recompilado se ejecuta contra el hardware real grabando cada lectura,
 * escritura y SETLN; luego el intérprete repite las mismas instrucciones
 * consumiendo ese registro y se comparan direcciones, valores y registros.
 */
#ifndef MEMLOG_H
#define MEMLOG_H

#include <stdint.h>

enum { MEMLOG_OFF = 0, MEMLOG_RECORD, MEMLOG_REPLAY };

typedef struct MemEvent {
    uint16_t addr;
    uint8_t val;
    uint8_t kind; /* 0 lectura, 1 escritura, 2 setlines */
} MemEvent;

#define MEMLOG_MAX 65536

typedef struct MemLog {
    int mode;
    int count;
    int pos;
    int error;
    char msg[256];
    MemEvent ev[MEMLOG_MAX];
} MemLog;

extern MemLog g_memlog;

void memlog_record(uint16_t a, uint8_t v, int write);
void memlog_record_setlines(uint8_t v);
uint8_t memlog_replay_read(uint16_t a);
void memlog_replay_write(uint16_t a, uint8_t v);
void memlog_replay_setlines(uint8_t v);

#endif
