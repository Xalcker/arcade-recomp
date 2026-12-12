/*
 * Prueba de sonido y música: ejecuta solo el Z80 y los chips de sonido y les
 * manda los mismos comandos que la CPU principal durante el juego.
 * Portable; la ventana que la usa está en el launcher de cada plataforma.
 */
#ifndef SOUNDTEST_H
#define SOUNDTEST_H

#include <stdint.h>

enum { ST_MUSIC = 0, ST_EFFECT, ST_EFFECT_LOOP };

typedef struct SoundEntry {
    uint8_t cmd;  /* código que recibe el Z80 */
    uint8_t kind; /* ST_* */
    int number;   /* número dentro de su grupo, desde 1 */
} SoundEntry;

/* Lista de música y efectos (sale de recorrer todos los códigos con
 * simpsons-cli --sound-scan y quitar los que no suenan). */
int soundtest_count(void);
const SoundEntry *soundtest_entry(int i);
void soundtest_entry_name(const SoundEntry *e, char *buf, int len);

/* Carga las ROMs de la versión 'game_set' (o la que haya, ver machine_pick_set) y arranca el subsistema
 * de sonido. Devuelve 0 si todo bien. */
int soundtest_open(const char *rom_dir, const char *game_set, int cpu_mode, char *err, int errlen);
void soundtest_close(void);

void soundtest_play(int index);
void soundtest_stop(void);

/* Llamar seguido (cada ~10 ms): ejecuta los cuadros de sonido necesarios para
 * mantener la cola de audio. Devuelve 1 si en el último medio segundo sonó algo. */
int soundtest_pump(int volume);

/* Error del despachador (código faltante, etc.) o NULL. */
const char *soundtest_error(void);

#endif
