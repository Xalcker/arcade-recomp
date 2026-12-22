/*
 * Ajustes del juego en la EEPROM. Ver settings.h.
 *
 * Diseño de la EEPROM (128 bytes, ER5911 de 8 bits), obtenido del código de la
 * ROM (banco 2F: lectura 6915, escritura 68F1, suma 6A91, valores de fábrica en
 * 7D36) y comprobado con el modo de prueba del propio juego:
 *
 *   0x00-0x67  relleno: el juego escribe aquí el patrón «byte = dirección» en su
 *              autoprueba de la EEPROM; no contiene ajustes pero cuenta en la suma
 *   0x68       reservado (0 de fábrica; el juego no lo muestra)
 *   0x69       monedas/créditos, índice 0-15 en la tabla de la ROM (E3EB):
 *              1/1 1/2 1/3 1/4 1/5 1/6 1/7 2/1 2/3 2/5 3/1 3/2 3/4 4/1 4/3 4/5
 *              (monedas/créditos; de fábrica 0 = 1 moneda 1 crédito)
 *   0x6A-0x6B  reservados (0)
 *   0x6C       dificultad: 0 fácil, 1 normal, 2 difícil, 3 muy difícil
 *   0x6D       jugadores - 1 (0-6; de fábrica 1 = 2 jugadores)
 *   0x6E       sonido en el modo atracción: 0 no, 1 sí
 *   0x6F       pantalla volteada: 0 normal, 1 volteada (el juego escribe 1E80 con esto
 *              al arrancar; un valor 0xFF, como el de una EEPROM borrada, voltea la imagen)
 *   0x70       botones Start (opción 7 de la prueba): 0 sin, 1 con
 *   0x71       salida de sonido: 0 mono, 1 estéreo
 *   0x72       monedas extra para iniciar (premium start): 0 desactivado, 1-5
 *   0x73-0x7D  relleno (patrón «byte = dirección»)
 *   0x7E-0x7F  suma de 16 bits (alto, bajo) de los bytes 0x00-0x7D
 *
 * La suma la comprueba el juego en su prueba de RAM/ROM: si no coincide, la
 * autoprueba reescribe la EEPROM con los valores de fábrica. Por eso toda
 * escritura de ajustes debe terminar en settings_fix_checksum.
 * Valores de fábrica (0x68-0x72): 00 00 00 00 01 01 01 00 00 01 00.
 */
#include "settings.h"
#include <stdio.h>
#include <string.h>

#define SET_FIRST 0x68
#define SET_LAST 0x72

static const uint8_t k_factory[SET_LAST - SET_FIRST + 1] = { 0, 0, 0, 0, 1, 1, 1, 0, 0, 1, 0 };

static const char *const k_n_diff[] = { "Fácil", "Normal", "Difícil", "Muy difícil" };
static const char *const k_n_players[] = { "1 jugador", "2 jugadores", "3 jugadores", "4 jugadores",
                                           "5 jugadores", "6 jugadores", "7 jugadores" };
static const char *const k_n_coins[16] = {
    "1 mon = 1 créd", "1 mon = 2 créd", "1 mon = 3 créd", "1 mon = 4 créd", "1 mon = 5 créd",
    "1 mon = 6 créd", "1 mon = 7 créd", "2 mon = 1 créd", "2 mon = 3 créd", "2 mon = 5 créd",
    "3 mon = 1 créd", "3 mon = 2 créd", "3 mon = 4 créd", "4 mon = 1 créd", "4 mon = 3 créd",
    "4 mon = 5 créd"
};
static const char *const k_n_extra[] = { "No", "+1 mon", "+2 mon", "+3 mon", "+4 mon", "+5 mon" };
static const char *const k_n_no_yes[] = { "No", "Sí" };
static const char *const k_n_snd[] = { "Mono", "Estéreo" };
static const char *const k_n_start[] = { "Sin botones", "Con botones" };

#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))

static const SettingDef k_defs[SETTINGS_COUNT] = {
    { "Dificultad", N(k_n_diff), k_n_diff, 0x6C },
    { "Jugadores", N(k_n_players), k_n_players, 0x6D },
    { "Monedas", N(k_n_coins), k_n_coins, 0x69 },
    { "Inicio premium", N(k_n_extra), k_n_extra, 0x72 },
    { "Sonido en atracción", N(k_n_no_yes), k_n_no_yes, 0x6E },
    { "Pantalla volteada", N(k_n_no_yes), k_n_no_yes, 0x6F },
    { "Salida de sonido", N(k_n_snd), k_n_snd, 0x71 },
    { "Botón Start", N(k_n_start), k_n_start, 0x70 },
};

int settings_count(void)
{
    return SETTINGS_COUNT;
}

const SettingDef *settings_def(int i)
{
    return (i >= 0 && i < SETTINGS_COUNT) ? &k_defs[i] : NULL;
}

int settings_get(const uint8_t *nv, int i)
{
    const SettingDef *d = settings_def(i);
    if (!d)
        return 0;
    int v = nv[d->offset];
    return v >= d->count ? d->count - 1 : v;
}

void settings_set(uint8_t *nv, int i, int value)
{
    const SettingDef *d = settings_def(i);
    if (!d)
        return;
    if (value < 0)
        value = 0;
    if (value >= d->count)
        value = d->count - 1;
    nv[d->offset] = (uint8_t)value;
}

static unsigned checksum(const uint8_t *nv)
{
    unsigned s = 0;
    for (int i = 0; i < 0x7E; i++)
        s += nv[i];
    return s & 0xFFFF;
}

int settings_checksum_ok(const uint8_t *nv)
{
    unsigned s = checksum(nv);
    return nv[0x7E] == (s >> 8) && nv[0x7F] == (s & 0xFF);
}

void settings_fix_checksum(uint8_t *nv)
{
    unsigned s = checksum(nv);
    nv[0x7E] = (uint8_t)(s >> 8);
    nv[0x7F] = (uint8_t)(s & 0xFF);
}

void settings_factory(uint8_t *nv)
{
    for (int i = 0; i < SETTINGS_EEPROM_SIZE; i++)
        nv[i] = (uint8_t)i;
    memcpy(nv + SET_FIRST, k_factory, sizeof k_factory);
    settings_fix_checksum(nv);
}

void settings_reset_values(uint8_t *nv)
{
    memcpy(nv + SET_FIRST, k_factory, sizeof k_factory);
    settings_fix_checksum(nv);
}

void settings_reset_values_from(uint8_t *nv, const uint8_t *factory)
{
    memcpy(nv + SET_FIRST, factory + SET_FIRST, SET_LAST - SET_FIRST + 1);
    settings_fix_checksum(nv);
}

int settings_read_file(const char *path, uint8_t *nv)
{
    uint8_t buf[SETTINGS_EEPROM_SIZE + 1];
    FILE *f = fopen(path, "rb");
    if (!f)
        return -1;
    size_t n = fread(buf, 1, sizeof buf, f);
    fclose(f);
    if (n != SETTINGS_EEPROM_SIZE)
        return -1;
    for (int i = 0; i < SETTINGS_EEPROM_SIZE; i++)
        if (buf[i] != 0xFF) {
            memcpy(nv, buf, SETTINGS_EEPROM_SIZE);
            return 0;
        }
    return -1;
}

int settings_write_file(const char *path, const uint8_t *nv)
{
    FILE *f = fopen(path, "wb");
    if (!f)
        return -1;
    size_t n = fwrite(nv, 1, SETTINGS_EEPROM_SIZE, f);
    int rc = fclose(f);
    return (n == SETTINGS_EEPROM_SIZE && rc == 0) ? 0 : -1;
}
