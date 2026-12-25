/*
 * El mapa de memoria del 68000 de una placa, como tabla: lo que en MAME es el address_map. La placa escribe una fila por zona y
 * define m68k_mapa; de ahí salen las funciones del bus que pide nucleos/m68k (bus.c) y las direcciones que el recompilador
 * da por buenas (nucleos/m68k_gen).
 *
 *   static const BusRango RANGOS[] = {
 *       BUS_ROM(0x000000, 0x03FFFF, rom, NULL, NULL),
 *       BUS_RAM(0x100000, 0x103FFF, ram, NULL, NULL),
 *       BUS_ES (0x300000, 0x300001, latch_leer, latch_escribir),
 *       BUS_RAM(0x600000, 0x6001FF, pal, NULL, paleta_escrita),
 *   };
 *   const BusMapa m68k_mapa = { .rangos = RANGOS, .n = BUS_FILAS(RANGOS) };
 *
 * Las filas van en orden de dirección y sin solaparse (bus_error lo comprueba; cada placa lo llama en sus pruebas). La tabla es
 * constante: lo que cambia de un set a otro lo resuelven sus funciones o un BUS_RAM_PTR.
 */
#ifndef BUS_H
#define BUS_H

#include <stddef.h>
#include <stdint.h>

#include "m68k.h"

/* Qué bytes de la palabra cuentan en un acceso, como las líneas del 68000: el par (UDS), el impar (LDS) o los dos */
#define BUS_PAR     0xFF00u
#define BUS_IMPAR   0x00FFu
#define BUS_PALABRA 0xFFFFu

/* Las funciones de una fila. `a` es la dirección del acceso, de 24 bits e impar si es el byte impar; el ciclo de la placa ya
 * cuenta los 4 del acceso. Leer devuelve la palabra entera, cada byte en su lado; al escribir, un byte suelto llega en su lado
 * y el otro vale 0 */
typedef uint16_t BusLeer(struct M68K_HOST *g, uint32_t a, uint16_t mascara);
typedef void     BusEscribir(struct M68K_HOST *g, uint32_t a, uint16_t dato, uint16_t mascara);

enum { BUS_TIPO_ROM = 1, BUS_TIPO_RAM, BUS_TIPO_RAM_PTR, BUS_TIPO_ES };

typedef struct {
    uint32_t     ini, fin;      /* la primera dirección (par) y la última (impar) */
    uint8_t      tipo;          /* BUS_TIPO_* */
    uint32_t     mem;           /* dónde está su memoria en la estructura de la placa (o el puntero a ella) */
    uint32_t     desp;          /* BUS_TIPO_RAM_PTR: desde dónde, en lo que apunta */
    BusLeer     *leer;
    BusEscribir *escribir;
} BusRango;

/* Memoria de la placa, en big-endian. `campo` es el arreglo donde empieza, o uno de sus elementos (rom[0x100]). Se lee
 * directo, salvo que haya `leer`; la ROM no cambia y la RAM se escribe directo, y en las dos después se llama a `escribir` si
 * lo hay */
#define BUS_ROM(ini, fin, campo, leer, escribir) \
    { ini, fin, BUS_TIPO_ROM, offsetof(struct M68K_HOST, campo), 0, leer, escribir }
#define BUS_RAM(ini, fin, campo, leer, escribir) \
    { ini, fin, BUS_TIPO_RAM, offsetof(struct M68K_HOST, campo), 0, leer, escribir }
/* RAM a la que apunta un campo uint8_t * de la placa: la que solo tienen algunos sets (con NULL no hay nada ahí) o la que
 * cambia de banco */
#define BUS_RAM_PTR(ini, fin, puntero, desp) \
    { ini, fin, BUS_TIPO_RAM_PTR, offsetof(struct M68K_HOST, puntero), desp, NULL, NULL }
/* Chips y puertos: todo pasa por sus funciones. Con NULL, ese sentido no tiene dispositivo */
#define BUS_ES(ini, fin, leer, escribir) \
    { ini, fin, BUS_TIPO_ES, 0, 0, leer, escribir }

typedef struct {
    const BusRango *rangos;
    int n;
    uint16_t vacio;             /* lo que se lee donde no hay dispositivo */
    /* Opcionales, para el volcado del oráculo y las medidas. al_leer, después de cada lectura de datos (no de programa) de una
     * fila BUS_ES con `leer`: el valor y si fue de 1 o 2 bytes. al_escribir, antes de cada escritura en una con `escribir` */
    void (*al_leer)(struct M68K_HOST *g, uint32_t a, uint16_t v, int bytes);
    BusEscribir *al_escribir;
} BusMapa;

#define BUS_FILAS(t) ((int)(sizeof(t) / sizeof *(t)))

extern const BusMapa m68k_mapa;     /* el de la placa */

/* La fila que tiene la dirección (de 24 bits), o NULL */
static inline const BusRango *bus_rango(const BusMapa *m, uint32_t a)
{
    for (int i = 0; i < m->n; i++)
        if (a - m->rangos[i].ini <= m->rangos[i].fin - m->rangos[i].ini) return &m->rangos[i];
    return NULL;
}

/* Un acceso sin dispositivo: se cuenta en `unmapped` y `ult_sin_dispositivo` de la placa. Lo llama bus.c, y las funciones de
 * una fila donde solo parte de sus direcciones tiene algo */
void bus_sin_dispositivo(struct M68K_HOST *g, uint32_t a);

/* NULL, o qué está mal en el mapa de la placa */
const char *bus_error(const BusMapa *m);

#endif
