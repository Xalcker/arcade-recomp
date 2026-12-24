/*
 * EEPROM ER5911 de 8 bits: ver eeprom_er5911.h. Estados y comandos como en MAME (eepromser.cpp):
 *   espera de CS -> bit de inicio (1) en flanco de subida de CLK -> 11 bits de comando y dirección:
 *   10 READ (bit ficticio 0 y luego los 8 bits, MSB primero; el dato sale en cada flanco de subida),
 *   01 y 11 WRITE (8 bits de dato, MSB primero; se graba al octavo flanco si no está bloqueada),
 *   00 con los dos bits altos de la dirección: 00 EWDS, 11 EWEN, 10 ERAL (borra todo si no está bloqueada).
 * Un CS que baja en cualquier punto vuelve a la espera.
 */
#include <string.h>

#include "eeprom_er5911.h"

enum { S_RESET, S_INICIO, S_COMANDO, S_LEER, S_ESCRIBIR, S_ESPERA };

#define BITS_DIR 9                    /* dirección: 9 bits en el comando (los 2 altos son la operación) */
#define BITS_CMD (2 + BITS_DIR)       /* operación + dirección */

static void cambiar(Er5911 *e, int nuevo)
{
    e->estado = nuevo;
    /* DO sale en 0 solo mientras se envía un dato (y el bit ficticio al entrar en LEER) */
    e->do_linea = (nuevo == S_LEER) ? 0 : 1;
}

/* Ejecuta el comando ya recibido. El reloj de 11 bits está completo */
static void ejecutar(Er5911 *e)
{
    uint32_t op = (e->acum >> BITS_DIR) & 3;
    uint32_t dir = e->acum & ((1u << BITS_DIR) - 1);
    e->nbits = 0;

    switch (op) {
    case 0: {
        /* 00: los dos bits altos de la dirección eligen la operación; la dirección no cuenta */
        uint32_t sub = dir >> (BITS_DIR - 2);
        if (sub == 0)      { e->n_op[3]++; e->bloqueada = 1; cambiar(e, S_RESET); }   /* EWDS */
        else if (sub == 3) { e->n_op[2]++; e->bloqueada = 0; cambiar(e, S_RESET); }   /* EWEN */
        else if (sub == 2) {                                                         /* ERAL */
            e->n_op[4]++;
            if (e->bloqueada) {
                cambiar(e, S_RESET);
            } else {
                memset(e->datos, 0xFF, sizeof e->datos);
                cambiar(e, S_ESPERA);
            }
        } else {                                                                     /* 01: no existe en ER5911 */
            e->n_op[5]++;
            cambiar(e, S_RESET);
        }
        break;
    }
    case 2:                                                                          /* 10: READ */
        e->n_op[0]++;
        if (dir >= ER5911_CELDAS) e->n_dir_fuera++;
        e->dir = (int)(dir & (ER5911_CELDAS - 1));
        e->reg = 0;
        e->nbits_datos = 0;
        cambiar(e, S_LEER);                                                          /* DO = bit ficticio 0 */
        break;
    default:                                                                         /* 01 y 11: WRITE */
        e->n_op[1]++;
        if (dir >= ER5911_CELDAS) e->n_dir_fuera++;
        e->dir = (int)(dir & (ER5911_CELDAS - 1));
        e->reg = 0;
        e->nbits_datos = 0;
        cambiar(e, S_ESCRIBIR);
        break;
    }
}

void er5911_init(Er5911 *e, const uint8_t *imagen)
{
    memset(e, 0, sizeof *e);
    if (imagen) memcpy(e->datos, imagen, ER5911_CELDAS);
    else        memset(e->datos, 0xFF, ER5911_CELDAS);
    e->estado = S_RESET;
    e->do_linea = 1;
    e->bloqueada = 1;             /* MAME: m_locked(true); sin EWEN no hay escrituras */
}

void er5911_reset(Er5911 *e)
{
    e->estado = S_RESET;
    e->do_linea = 1;
    e->nbits = 0;
    e->nbits_datos = 0;
    e->bloqueada = 1;             /* el reinicio vuelve a bloquear, como MAME (device_reset) */
}

void er5911_cs(Er5911 *e, int nivel, uint64_t ahora)
{
    nivel = nivel ? 1 : 0;
    if (nivel == e->cs) return;
    e->cs = nivel;
    if (nivel) {
        e->cs_sube = ahora;
        if (e->estado == S_RESET) cambiar(e, S_INICIO);
    } else {
        cambiar(e, S_RESET);
    }
}

void er5911_di(Er5911 *e, int nivel)
{
    e->di = nivel ? 1 : 0;
}

void er5911_clk(Er5911 *e, int nivel, uint64_t ahora)
{
    nivel = nivel ? 1 : 0;
    int subida = nivel && !e->clk;
    e->clk = nivel;
    if (!subida) return;              /* todo se decide en el flanco de subida (como el ER5911 de MAME) */

    switch (e->estado) {
    case S_INICIO:
        /* el bit de inicio debe llegar en un ciclo posterior al de subida de CS */
        if (e->di && er5911_rdy(e) && ahora > e->cs_sube) {
            e->acum = 0;
            e->nbits = 0;
            cambiar(e, S_COMANDO);
        }
        break;
    case S_COMANDO:
        e->acum = (e->acum << 1) | (uint32_t)e->di;
        if (++e->nbits == BITS_CMD) ejecutar(e);
        break;
    case S_LEER: {
        /* el bit 0 de este flanco ya carga la celda; los siguientes desplazan y entran unos */
        int i = e->nbits_datos++;
        if (i == 0) e->reg = (uint32_t)e->datos[e->dir] << 24;
        else        e->reg = (e->reg << 1) | 1u;
        e->do_linea = (int)((e->reg >> 31) & 1u);
        break;
    }
    case S_ESCRIBIR:
        e->reg = (e->reg << 1) | (uint32_t)e->di;
        if (++e->nbits_datos == 8) {
            if (e->bloqueada) {
                cambiar(e, S_RESET);
            } else {
                e->datos[e->dir] = (uint8_t)e->reg;
                cambiar(e, S_ESPERA);
            }
        }
        break;
    default:
        break;                        /* S_RESET y S_ESPERA: el reloj no cuenta */
    }
}

int er5911_do(const Er5911 *e)
{
    return e->do_linea;
}

int er5911_rdy(const Er5911 *e)
{
    (void)e;
    return 1;                         /* sin tiempo de escritura modelado (ver la cabecera) */
}

int er5911_escribiendo(const Er5911 *e)
{
    return e->estado == S_ESPERA;
}
