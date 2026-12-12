/* EEPROM serie ER5911 (128 x 8 bits), protocolo tipo 93C46. */
#ifndef EEPROM_H
#define EEPROM_H

#include <stdint.h>

typedef struct Eeprom {
    uint8_t mem[128];
    uint8_t cs, clk, di, dout;
    int state;
    uint32_t shift;
    int bits;
    int addr;
    int write_enable;
    int dirty;
} Eeprom;

extern int eeprom_dummy_bit; /* 1 = bit 0 ficticio antes de los datos */
void eeprom_init(Eeprom *e, const uint8_t *defaults);
void eeprom_write_lines(Eeprom *e, int cs, int clk, int di);
int eeprom_read_do(const Eeprom *e);

#endif
