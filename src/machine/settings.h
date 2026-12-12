/*
 * Ajustes del juego guardados en la EEPROM (los que el arcade cambia en su
 * modo de prueba, opción 8 «COIN/GAME OPTIONS» y opción 7 «START BUTTON»).
 * Módulo portable: trabaja sobre la imagen de 128 bytes de la EEPROM; no usa
 * nada de la plataforma ni de la máquina. El diseño de la imagen está
 * documentado en settings.c.
 */
#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdint.h>

#define SETTINGS_EEPROM_SIZE 128
#define SETTINGS_COUNT 8
#define SETTINGS_MAX_VALUES 16

typedef struct SettingDef {
    const char *label;          /* etiqueta corta (UTF-8) */
    int count;                  /* cantidad de valores posibles */
    const char *const *names;   /* nombre de cada valor (UTF-8) */
    int offset;                 /* byte de la EEPROM (el valor guardado es el índice) */
} SettingDef;

int settings_count(void);
const SettingDef *settings_def(int i);

/* Índice (0..count-1) del valor actual del ajuste i; un byte fuera de rango se acota. */
int settings_get(const uint8_t *nv, int i);
/* Cambia el ajuste i. No corrige la suma de verificación: llama a settings_fix_checksum. */
void settings_set(uint8_t *nv, int i, int value);

/* Suma de verificación del juego: suma de 16 bits de los bytes 0x00-0x7D, guardada
 * en 0x7E (alto) y 0x7F (bajo). */
int settings_checksum_ok(const uint8_t *nv);
void settings_fix_checksum(uint8_t *nv);

/* Imagen de fábrica completa: idéntica a simpsons.12c.nv de MAME, pero calculada. */
void settings_factory(uint8_t *nv);
/* Deja los ajustes en sus valores de fábrica y conserva el resto de bytes (corrige la suma). */
void settings_reset_values(uint8_t *nv);
/* Igual, pero con los valores de fábrica de otra imagen de EEPROM (la de fábrica de cada versión del
 * juego: las de 2 jugadores traen otros valores en algunos ajustes). */
void settings_reset_values_from(uint8_t *nv, const uint8_t *factory);

/* Archivo de NVRAM (128 bytes). settings_read_file devuelve 0 si el archivo existe, mide
 * 128 bytes y no es una EEPROM borrada (todo 0xFF); en caso contrario -1 y nv no cambia. */
int settings_read_file(const char *path, uint8_t *nv);
int settings_write_file(const char *path, const uint8_t *nv);

#endif
