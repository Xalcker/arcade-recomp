/*
 * Pruebas de la EEPROM ER5911 (sin ROMs): protocolo de lectura y escritura, bloqueo, bit ficticio y la
 * regla de que el bit de inicio no cuenta en el mismo ciclo que la subida de CS.
 */
#include <stdio.h>
#include <stdint.h>

#include "eeprom_er5911.h"

static int fallos = 0;

#define CHECK(c) do { \
        if (!(c)) { fprintf(stderr, "FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); fallos++; } \
    } while (0)

static uint64_t t = 1000;      /* ciclos simulados */

/* Un bit: DI estable, CLK sube y baja. Devuelve DO tras la subida. */
static int bit(Er5911 *e, int di)
{
    er5911_di(e, di);
    er5911_clk(e, 0, t); t += 4;
    er5911_clk(e, 1, t); t += 4;
    return er5911_do(e);
}

/* CS sube, bit de inicio, operación (2 bits) y dirección (9 bits) */
static void cabecera(Er5911 *e, int op, int dir)
{
    er5911_cs(e, 1, t); t += 4;
    bit(e, 1);
    bit(e, (op >> 1) & 1);
    bit(e, op & 1);
    for (int i = 8; i >= 0; i--) bit(e, (dir >> i) & 1);
}

static void fin(Er5911 *e)
{
    er5911_cs(e, 0, t); t += 4;
}

/* WRITE (operación 01) de un dato de 8 bits, MSB primero */
static void escribir(Er5911 *e, int dir, int dato)
{
    cabecera(e, 1, dir);
    for (int i = 7; i >= 0; i--) bit(e, (dato >> i) & 1);
    fin(e);
}

/* READ (operación 10): el bit ficticio 0 sale antes del primer flanco; luego los 8 bits */
static int leer(Er5911 *e, int dir)
{
    cabecera(e, 2, dir);
    CHECK(er5911_do(e) == 0);
    int v = 0;
    for (int i = 0; i < 8; i++) v = (v << 1) | bit(e, 0);
    fin(e);
    return v;
}

/* Operación 00 con los dos bits altos de la dirección: 00 EWDS, 11 EWEN, 10 ERAL */
static void operacion00(Er5911 *e, int sub)
{
    cabecera(e, 0, sub << 7);
    fin(e);
}

int main(void)
{
    Er5911 e;

    /* Una EEPROM borrada da 0xFF, y arranca bloqueada: sin EWEN no se escribe (MAME: m_locked(true)) */
    er5911_init(&e, NULL);
    CHECK(leer(&e, 5) == 0xFF);
    escribir(&e, 5, 0x5A);
    CHECK(leer(&e, 5) == 0xFF);

    /* Con EWEN se escribe; la lectura devuelve el dato con el bit ficticio delante */
    operacion00(&e, 3);
    escribir(&e, 5, 0x5A);
    CHECK(leer(&e, 5) == 0x5A);
    CHECK(e.n_op[2] == 1 && e.n_op[3] == 0);

    /* EWDS vuelve a bloquear: la escritura se ignora y el dato no cambia */
    operacion00(&e, 0);
    escribir(&e, 5, 0x33);
    CHECK(leer(&e, 5) == 0x5A);

    /* Un reinicio también bloquea, pero no borra los datos */
    operacion00(&e, 3);
    er5911_reset(&e);
    CHECK(e.bloqueada == 1);
    CHECK(e.datos[5] == 0x5A);

    /* ERAL con la EEPROM desbloqueada borra todo */
    operacion00(&e, 3);
    operacion00(&e, 2);
    CHECK(leer(&e, 5) == 0xFF);
    CHECK(e.n_op[4] == 1);

    /* Un CS que sube y un CLK que sube en el mismo ciclo no cuentan como bit de inicio */
    er5911_init(&e, NULL);
    operacion00(&e, 3);
    er5911_cs(&e, 1, 5000);
    er5911_clk(&e, 1, 5000);          /* mismo ciclo: no es un bit de inicio */
    er5911_clk(&e, 0, 5004);
    er5911_cs(&e, 0, 5008);
    CHECK(e.estado == 0 && e.n_op[0] == 0 && e.n_op[1] == 0);

    /* Imagen inicial y direcciones: la celda 127 es la última; 200 se enmascara y se cuenta */
    uint8_t img[ER5911_CELDAS];
    for (int i = 0; i < ER5911_CELDAS; i++) img[i] = (uint8_t)(i * 3);
    er5911_init(&e, img);
    CHECK(leer(&e, 127) == (127 * 3) % 256);
    CHECK(leer(&e, 0) == 0);
    cabecera(&e, 2, 200);
    fin(&e);
    CHECK(e.n_dir_fuera == 1);

    if (fallos) {
        fprintf(stderr, "test_eeprom: %d fallos\n", fallos);
        return 1;
    }
    puts("test_eeprom: OK");
    return 0;
}
