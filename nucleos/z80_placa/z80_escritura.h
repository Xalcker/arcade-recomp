/*
 * En qué ciclo de la instrucción cae una escritura en memoria, o una lectura. cyc avanza al terminar cada instrucción (z80_correr.h), y
 * hay chips que necesitan más: el sonido, para saber en qué muestra entra un registro, o el vídeo y los mandos, si el cuadro acaba a media
 * instrucción.
 */
#ifndef Z80_ESCRITURA_H
#define Z80_ESCRITURA_H

#include <stdint.h>

/* Los ciclos T que van desde que empieza la instrucción, de códigos b0 y b1, hasta el ciclo de máquina de su escritura número n (0 o
 * 1, en el orden del chip). Solo tiene sentido si la instrucción escribe en memoria */
static inline int z80_ciclo_escritura(uint8_t b0, uint8_t b1, int n)
{
    int t = 0;
    if (b0 == 0xCB) return 12;                                      /* leer, cambiar un bit y escribir (HL) */
    if (b0 == 0xED) {
        if ((b1 & 0xC7) == 0x43) return 14 + 3 * n;                 /* LD (nn),rr */
        if ((b1 & 0xF7) == 0x67) return 15;                         /* RRD y RLD */
        return b1 & 2 ? 13 : 11;                                    /* INI y las suyas; LDI y las suyas */
    }
    if (b0 == 0xDD || b0 == 0xFD) {
        if (b1 == 0xCB || (b1 & 0xFE) == 0x34) return 20;           /* con (IX+d): cambiar un bit, INC y DEC */
        if (b1 == 0x36 || (b1 & 0xF8) == 0x70) return 16;           /* LD (IX+d),n y LD (IX+d),r */
        b0 = b1;                                                    /* lo demás, como sin prefijo pero 4 después */
        t = 4;
    }
    switch (b0) {
    case 0x22: case 0x32: return t + 10 + 3 * n;                    /* LD (nn),HL y LD (nn),A */
    case 0x34: case 0x35: return t + 8;                             /* INC (HL) y DEC (HL) */
    case 0x36: return t + 7;                                        /* LD (HL),n */
    case 0xE3: return t + 11 + 3 * n;                               /* EX (SP),HL */
    }
    if (b0 < 0xC0) return t + 4;                                    /* LD (rr),A y LD (HL),r */
    if (b0 == 0xCD || (b0 & 0xC7) == 0xC4) return t + 11 + 3 * n;   /* CALL */
    return t + 5 + 3 * n;                                           /* PUSH y RST */
}

/* Lo mismo hasta su primera lectura de un dato, que no es parte de sus códigos. Solo tiene sentido si la instrucción lee uno */
static inline int z80_ciclo_lectura(uint8_t b0, uint8_t b1)
{
    int t = 0;
    if (b0 == 0xCB) return 8;                                       /* las de (HL) */
    if (b0 == 0xED) {
        if ((b1 & 0xC7) == 0x43) return 14;                         /* LD rr,(nn) */
        return (b1 & 0xE7) == 0xA3 ? 9 : 8;                         /* OUTI y las suyas; RRD, RLD, RETN, LDI, CPI y las suyas */
    }
    if (b0 == 0xDD || b0 == 0xFD) {
        if (b1 == 0xCB || (b1 & 0xFE) == 0x34 || (b1 < 0xC0 && b1 >= 0x40 && (b1 & 7) == 6)) return 16;     /* con (IX+d) */
        b0 = b1;                                                    /* lo demás, como sin prefijo pero 4 después */
        t = 4;
    }
    if (b0 == 0x2A || b0 == 0x3A) return t + 10;                    /* LD HL,(nn) y LD A,(nn) */
    return t + 4 + ((b0 & 0xC7) == 0xC0);                           /* RET con condición; LD A,(rr), las de (HL), POP, RET y EX (SP),HL */
}

/* Para contar las de una misma instrucción. Va en la estructura de la placa y se vacía al encender */
typedef struct {
    uint64_t cyc;               /* cuándo empezó la última instrucción por la que se preguntó */
    uint8_t  n;                 /* y cuántas veces */
} Z80Escritura;

/* El ciclo de la escritura en curso. Se llama una vez por cada una, con el cyc de la placa y los dos primeros códigos de la instrucción */
static inline uint64_t z80_escritura_ciclo(Z80Escritura *e, uint64_t cyc, uint8_t b0, uint8_t b1)
{
    if (e->cyc != cyc) e->n = 0;
    e->cyc = cyc;
    return cyc + (uint64_t)z80_ciclo_escritura(b0, b1, e->n++);
}

#endif
