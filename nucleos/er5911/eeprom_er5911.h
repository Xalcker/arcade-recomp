/*
 * EEPROM serie ER5911 de 8 bits (128 celdas de 8 bits) de Sunset Riders. Líneas: CS, CLK, DI (escritura,
 * puerto 0x1C0200) y DO, RDY (lectura, puerto 0x1C0102). Protocolo tipo 93Cxx.
 *
 * El comportamiento sigue a MAME (src/devices/machine/eepromser.cpp, eeprom_serial_er5911_device, BSD-3-Clause):
 * la máquina de estados, el bit ficticio 0 antes de los datos, y los comandos según los dos bits altos
 * de la dirección en la operación 00 (EWDS, EWEN, ERAL). Está escrito de nuevo, no copiado.
 *
 * No modelado (MAME tampoco lo verifica aquí): el tiempo de la escritura interna. RDY vale siempre 1.
 *
 * También es la 93C46 de 8 bits (las placas QSound de CPS1), que es el mismo chip con otros comandos: la dirección lleva 7 bits y no 9, la
 * operación 11 borra una celda y la 00 con 01 escribe todas. No tiene RDY: con CS arriba y antes del bit de inicio, DO dice si ya acabó
 * de grabar, y hasta entonces no atiende. Eso sí se modela, con los tiempos de MAME.
 */
#ifndef SS_EEPROM_ER5911_H
#define SS_EEPROM_ER5911_H

#include <stdint.h>

#define ER5911_CELDAS 128

typedef struct Er5911 {
    uint8_t  datos[ER5911_CELDAS];
    int      bloqueada;     /* 1 tras EWDS: no hay escrituras hasta EWEN */
    int      cs, clk, di;   /* últimos niveles de las líneas */
    int      estado;        /* estado interno (eeprom_er5911.c) */
    int      do_linea;      /* DO: 1, salvo mientras se envía un bit 0 */
    uint64_t cs_sube;       /* ciclo del último flanco de subida de CS: un reloj en ese mismo ciclo no cuenta */
    uint32_t acum;          /* comando y dirección (11 bits; 9 en la 93C46) */
    int      nbits;         /* bits de comando recibidos */
    uint32_t reg;           /* registro de desplazamiento de datos */
    int      nbits_datos;   /* bits de datos recibidos o enviados */
    int      dir;           /* celda de la operación READ o WRITE en curso; -1: todas (WRAL) */
    /* estadística: 0 READ, 1 WRITE, 2 EWEN, 3 EWDS, 4 ERAL, 5 no válido en ER5911 (WRAL en la 93C46), 6 ERASE (93C46) */
    uint32_t n_op[7];
    uint32_t n_dir_fuera;   /* direcciones de 128 o más (MAME avisa de ellas; aquí se enmascaran) */
    /* Solo en la 93C46; en la ER5911 valen 0 */
    uint32_t ciclos_ms;     /* ciclos de la placa en un milisegundo. Distinto de 0: es una 93C46 */
    uint64_t lista_en;      /* ciclo en que acaba de grabar */
} Er5911;

/* imagen: 128 bytes con el contenido al encender, o NULL para una EEPROM borrada (todo 0xFF) */
void er5911_init(Er5911 *e, const uint8_t *imagen);

/* Lo mismo, pero es una 93C46 de 8 bits, en una placa que cuenta `ciclos_ms` ciclos por milisegundo */
void er5911_init_93c46(Er5911 *e, const uint8_t *imagen, uint32_t ciclos_ms);

/* Reinicio de la placa: vuelve al estado de espera, sin cambiar los datos */
void er5911_reset(Er5911 *e);

/* Las líneas que escribe el juego. ahora: ciclo del 68000 en que llega el cambio */
void er5911_cs(Er5911 *e, int nivel, uint64_t ahora);
void er5911_clk(Er5911 *e, int nivel, uint64_t ahora);
void er5911_di(Er5911 *e, int nivel);

/* Las líneas que lee el juego */
int er5911_do(const Er5911 *e);    /* DO (bit 0 de 0x1C0102) */
int er5911_rdy(const Er5911 *e);   /* RDY (bit 1 de 0x1C0102): 1 = lista */
int er5911_do_93c46(const Er5911 *e, uint64_t ahora);      /* DO de la 93C46, que hace también de RDY */

/* 1 desde que el chip recibe el último bit de una escritura (o un ERAL aceptado) hasta que CS baja. Ahí empieza la escritura
 * interna: la placa que mida su duración (X-Men) baja su RDY desde ese momento. El núcleo no la modela */
int er5911_escribiendo(const Er5911 *e);

#endif
