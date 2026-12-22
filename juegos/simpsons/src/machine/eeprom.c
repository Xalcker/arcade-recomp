/*
 * EEPROM serie ER5911 en modo de 8 bits (128 bytes).
 * Comando: bit de inicio (1) + 2 bits de operación + 9 bits de dirección
 * (así lo envía el juego; solo los 7 bits bajos seleccionan el byte).
 *   10 READ, 01 y 11 WRITE (+8 bits; el juego usa 11, como el ER5911 de MAME),
 *   00 11x.. EWEN, 00 00x.. EWDS, 00 10x.. WRAL (+8 bits), 00 01x.. ERAL.
 */
#include "eeprom.h"
#include <string.h>

enum { ST_IDLE, ST_CMD, ST_READ, ST_WRITE, ST_WRAL };

int eeprom_dummy_bit = 1;

#define ADDR_BITS 9

void eeprom_init(Eeprom *e, const uint8_t *defaults)
{
    memset(e, 0, sizeof(*e));
    if (defaults)
        memcpy(e->mem, defaults, 128);
    else
        memset(e->mem, 0xFF, 128);
    e->dout = 1;
}

static void rising(Eeprom *e)
{
    switch (e->state) {
    case ST_IDLE:
        if (e->di) {
            e->state = ST_CMD;
            e->shift = 0;
            e->bits = 0;
        }
        break;
    case ST_CMD:
        e->shift = (e->shift << 1) | (uint32_t)e->di;
        if (++e->bits == 2 + ADDR_BITS) {
            int op = (int)(e->shift >> ADDR_BITS) & 3;
            int full = (int)e->shift & ((1 << ADDR_BITS) - 1);
            int a = full & 0x7F;
            e->addr = a;
            e->bits = 0;
            switch (op) {
            case 2: /* READ */
                e->state = ST_READ;
                e->shift = e->mem[a];
                if (eeprom_dummy_bit) {
                    e->dout = 0; /* bit ficticio, como el 93C46 */
                } else {
                    /* el primer bit de datos sale de inmediato */
                    e->dout = (uint8_t)((e->shift >> 7) & 1);
                    e->shift = (e->shift << 1) & 0xFF;
                    e->bits = 1;
                }
                break;
            case 1: /* WRITE */
            case 3: /* en el ER5911 el código 11 también es WRITE (con 8 bits de datos); no existe ERASE */
                e->state = ST_WRITE;
                e->shift = 0;
                break;
            default:
                switch ((full >> (ADDR_BITS - 2)) & 3) {
                case 3: e->write_enable = 1; break;
                case 0: e->write_enable = 0; break;
                case 1:
                    if (e->write_enable) {
                        memset(e->mem, 0xFF, 128);
                        e->dirty = 1;
                    }
                    break;
                default:
                    e->state = ST_WRAL;
                    e->shift = 0;
                    return;
                }
                e->state = ST_IDLE;
                break;
            }
        }
        break;
    case ST_READ:
        e->dout = (uint8_t)((e->shift >> 7) & 1);
        e->shift = (e->shift << 1) & 0xFF;
        if (++e->bits == 8) {
            /* lectura secuencial: siguiente dirección */
            e->addr = (e->addr + 1) & 0x7F;
            e->shift = e->mem[e->addr];
            e->bits = 0;
        }
        break;
    case ST_WRITE:
    case ST_WRAL:
        e->shift = (e->shift << 1) | (uint32_t)e->di;
        if (++e->bits == 8) {            if (e->write_enable) {
                if (e->state == ST_WRITE)
                    e->mem[e->addr] = (uint8_t)e->shift;
                else
                    memset(e->mem, (int)(e->shift & 0xFF), 128);
                e->dirty = 1;
            }
            e->state = ST_IDLE;
            e->dout = 1;
        }
        break;
    }
}

void eeprom_write_lines(Eeprom *e, int cs, int clk, int di)
{
    e->di = (uint8_t)(di ? 1 : 0);
    if (!cs) {
        e->state = ST_IDLE;
        e->dout = 1;
        e->cs = 0;
        e->clk = (uint8_t)(clk ? 1 : 0);
        return;
    }
    e->cs = 1;
    if (clk && !e->clk)
        rising(e);
    e->clk = (uint8_t)(clk ? 1 : 0);
}

int eeprom_read_do(const Eeprom *e)
{
    return e->dout;
}
