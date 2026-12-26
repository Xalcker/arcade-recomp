/*
 * El mapa de memoria y el de puertos de un Z80, como tablas: lo que en MAME son sus dos address_map. La placa escribe una fila por
 * zona y define z80_mapa y z80_puertos; de ahí salen las funciones del bus que pide nucleos/z80 (bus_z80.c). Es lo mismo que
 * nucleos/bus para el 68000, con dos diferencias: el dato es de un byte, y una fila puede repetirse en otras direcciones.
 *
 *   static const BusZ80Rango RANGOS[] = {
 *       BUS_Z80_ROM(0x0000, 0x3FFF, 0x0000, rom, NULL),
 *       BUS_Z80_RAM(0x4000, 0x47FF, 0xA000, video, NULL),
 *       BUS_Z80_ES (0x5000, 0x503F, 0xAF00, puerto_leer, latch_escribir),
 *   };
 *   const BusZ80Mapa z80_mapa = { .rangos = RANGOS, .n = BUS_Z80_FILAS(RANGOS), .mascara = 0xFFFF };
 *   const BusZ80Mapa z80_puertos = { .mascara = 0xFF };
 *
 * El espejo de una fila son los bits de la dirección que su circuito no mira (el .mirror() de MAME): la de arriba responde también
 * en 0x6000, 0xC000 y 0xE000. Las filas van en orden de dirección y ninguna dirección puede caer en dos, contando los espejos
 * (bus_z80_error lo comprueba; cada placa lo llama en sus pruebas). La tabla es constante: lo que cambia de un set a otro lo
 * resuelven sus funciones o su cargador.
 */
#ifndef BUS_Z80_H
#define BUS_Z80_H

#include <stddef.h>
#include <stdint.h>

#include "z80.h"

/* Las funciones de una fila. `a` es la dirección sin los bits del espejo: siempre cae entre ini y fin */
typedef uint8_t BusZ80Leer(struct Z80_HOST *g, uint16_t a);
typedef void    BusZ80Escribir(struct Z80_HOST *g, uint16_t a, uint8_t dato);

enum { BUS_Z80_TIPO_ROM = 1, BUS_Z80_TIPO_RAM, BUS_Z80_TIPO_ES };

typedef struct {
    uint16_t        ini, fin;       /* la primera dirección y la última */
    uint16_t        espejo;         /* los bits que no mira */
    uint8_t         tipo;           /* BUS_Z80_TIPO_* */
    uint32_t        mem;            /* dónde está su memoria en la estructura de la placa */
    BusZ80Leer     *leer;
    BusZ80Escribir *escribir;
} BusZ80Rango;

/* Memoria de la placa. `campo` es el arreglo donde empieza, o uno de sus elementos (rom[0x100]). Se lee directo; la ROM no cambia y
 * la RAM se escribe directo. Si hay `escribir`, se llama en las dos, y en la RAM antes de guardar el dato: ahí se ve el que había */
#define BUS_Z80_ROM(ini, fin, espejo, campo, escribir) \
    { ini, fin, espejo, BUS_Z80_TIPO_ROM, offsetof(struct Z80_HOST, campo), NULL, escribir }
#define BUS_Z80_RAM(ini, fin, espejo, campo, escribir) \
    { ini, fin, espejo, BUS_Z80_TIPO_RAM, offsetof(struct Z80_HOST, campo), NULL, escribir }
/* Chips y puertos: todo pasa por sus funciones. Con NULL, ese sentido no tiene dispositivo */
#define BUS_Z80_ES(ini, fin, espejo, leer, escribir) \
    { ini, fin, espejo, BUS_Z80_TIPO_ES, 0, leer, escribir }

typedef struct {
    const BusZ80Rango *rangos;
    int n;
    uint16_t mascara;           /* los bits de la dirección que salen de la CPU: 0xFFFF en la memoria y casi siempre 0xFF en los
                                 * puertos */
    uint8_t vacio;              /* lo que se lee donde no hay dispositivo */
    /* Opcionales, para el volcado del oráculo y las medidas, con la dirección como sale de la CPU, espejo incluido. al_leer, después
     * de cada lectura de datos (no de programa) de una fila BUS_Z80_ES con `leer`; al_escribir, antes de cada escritura en una con
     * `escribir` */
    void (*al_leer)(struct Z80_HOST *g, uint16_t a, uint8_t v);
    void (*al_escribir)(struct Z80_HOST *g, uint16_t a, uint8_t v);
} BusZ80Mapa;

#define BUS_Z80_FILAS(t) ((int)(sizeof(t) / sizeof *(t)))

extern const BusZ80Mapa z80_mapa, z80_puertos;      /* los de la placa */

/* La fila que tiene la dirección, o NULL. En *base deja la dirección sin el espejo */
static inline const BusZ80Rango *bus_z80_rango(const BusZ80Mapa *m, uint16_t a, uint16_t *base)
{
    a &= m->mascara;
    for (int i = 0; i < m->n; i++) {
        const BusZ80Rango *r = &m->rangos[i];
        const uint16_t b = (uint16_t)(a & ~r->espejo);
        if (b >= r->ini && b <= r->fin) {
            *base = b;
            return r;
        }
    }
    return NULL;
}

/* Un acceso sin dispositivo: se cuenta en `unmapped` y `ult_sin_dispositivo` de la placa. Lo llama bus_z80.c, y las funciones de una
 * fila donde solo parte de sus direcciones tiene algo */
void bus_z80_sin_dispositivo(struct Z80_HOST *g, uint16_t a);

/* Una zona donde se puede escribir y no pasa nada (el .nopw() de MAME) */
void bus_z80_nada(struct Z80_HOST *g, uint16_t a, uint8_t dato);

/* El byte que hay en `a`, sin efectos: ni cuentas ni las funciones de las filas. Donde no hay memoria, `vacio` */
uint8_t bus_z80_ver(const struct Z80_HOST *g, uint16_t a);

/* NULL, o qué está mal en un mapa de la placa */
const char *bus_z80_error(const BusZ80Mapa *m);

#endif
