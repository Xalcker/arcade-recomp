/* Placa de The Simpsons (Konami, 1991): mapa de memoria y planificación. */
#ifndef SIMPSONS_H
#define SIMPSONS_H

#include <stdint.h>
#include "../cpu/konami_cpu.h"
#include "../nucleos/z80/z80.h"
#include "eeprom.h"

#define MAIN_CLOCK 3000000.0
#define Z80_CLOCK 3579545.0
#define LINES_PER_FRAME 264
#define MAIN_CYCLES_PER_LINE 192
#define VBLANK_LINE 240 /* línea en que empieza el vblank (IRQ del K052109) */
/* En MAME el vblank cae en múltiplos exactos del periodo de cuadro contados desde el arranque: el primero, a LINES_PER_FRAME
 * líneas del reset. Para que el de aquí (línea VBLANK_LINE de cada cuadro) caiga igual, el primer cuadro empieza
 * FRAME_PHASE_LINES líneas antes de su línea 0, solo con CPU y sonido, sin eventos de vídeo. */
#define FRAME_PHASE_LINES (LINES_PER_FRAME - VBLANK_LINE)
#define FRAME_RATE (6000000.0 / (384.0 * 264.0))
#define SOUND_RATE (Z80_CLOCK / 64.0)

/* Bits de entrada (lógica positiva: 1 = presionado) */
enum {
    IN_LEFT = 0x01, IN_RIGHT = 0x02, IN_UP = 0x04, IN_DOWN = 0x08,
    IN_B1 = 0x10, IN_B2 = 0x20, IN_START = 0x80
};

typedef struct Inputs {
    uint8_t player[4]; /* IN_* */
    uint8_t coin;      /* bit n = moneda del jugador n */
    uint8_t service;   /* interruptor de prueba */
} Inputs;

typedef struct Machine {
    /* ROMs */
    uint8_t maincpu[0x80000];
    uint8_t audiocpu[0x28000];
    uint8_t *tiles;    /* 0x100000 */
    uint8_t *sprites;  /* 0x400000 */
    uint8_t *pcm;      /* 0x140000 */
    uint8_t eeprom_default[128];
    int romset;                /* índice de la versión cargada (romsets.h); no forma parte del estado */
    int nplayers;              /* jugadores del gabinete: 4 o 2; no forma parte del estado */

    /* CPU principal */
    KCpu cpu;
    uint8_t ram[0x2000];       /* 0x4000-0x5FFF */
    uint8_t palram[0x1000];
    uint8_t spriteram[0x1000];
    uint8_t ram3000[0x1000];
    uint8_t bank;              /* banco de ROM en 0x6000-0x7FFF */
    uint8_t vbank;             /* bits de la ventana de video */
    uint8_t firq_enable;
    int firq_start, firq_end;  /* ciclos de la línea en que cambia la FIRQ (-1 = no) */

    /* CPU de sonido: el Z80 es el núcleo común (src/nucleos/z80) y la placa lleva su reloj y sus interrupciones */
    Z80 z80;
    uint64_t z80_total;        /* ciclos T del Z80 desde el reinicio; se suman al terminar cada instrucción */
    int32_t z80_cycles;        /* ciclos T que faltan por ejecutar; puede quedar negativo y se arrastra a la línea siguiente */
    uint64_t z80_nmi_at;       /* ciclo T en que el K053260 dispara su siguiente NMI (0 = ninguno) */
    uint8_t z80_irq_hold;      /* la INT se baja al aceptarla (HOLD_LINE), como la que pide la lectura de 1FC4 */
    uint64_t z80_insns;        /* instrucciones ejecutadas (depuración) */
    uint8_t zram[0x800];
    uint8_t zbank;
    double sound_acc;
    double z80_acc;            /* fracción de ciclos del Z80 pendiente entre líneas */

    Eeprom eeprom;
    Inputs in;

    uint32_t frame[288 * 224];  /* SCREEN_W x SCREEN_H */
    int16_t audio[2 * 2048];   /* muestras estéreo del último cuadro */
    int audio_count;

    uint64_t frame_no;
} Machine;

extern Machine *g_m;
extern unsigned g_dbg_snd[4]; /* depuración: escrituras YM, K053260 (Z80), K053260 (CPU principal) */

/* Carga las ROMs del set 'simpsons' desde un directorio. Devuelve 0 si
 * todo salió bien; en caso contrario escribe el motivo en err. */
int machine_load_roms(Machine *m, const char *dir, char *err, int errlen); /* versión principal */
/* Carga las ROMs de la versión 'set' (índice de romsets.h; ver romset_locate para la búsqueda). */
int machine_load_set(Machine *m, int set, const char *dir, char *err, int errlen);
/* Versiones del juego que se pueden jugar con las ROMs de 'dir': las que tienen todos sus archivos (con el
 * tamaño correcto) Y están recompiladas en este binario. Escribe sus índices (romsets.h) en 'idx' y
 * devuelve cuántas son. */
int machine_available_sets(const char *dir, int *idx, int max);
/* Índice de la versión 'wanted' (id) si está disponible; si no, la principal; si tampoco, la primera
 * disponible; -1 si no hay ninguna. */
int machine_pick_set(const char *dir, const char *wanted);
/* EEPROM de fábrica de la versión (128 bytes, el archivo .nv de MAME). Devuelve 0 o -1 si no se encuentra. */
int machine_factory_nvram(const char *dir, int set, uint8_t *out);
void machine_free_roms(Machine *m);
void machine_attach_chips(Machine *m); /* chips globales -> ROMs de m (tras cargar un estado) */
void machine_reset(Machine *m);
void machine_run_frame(Machine *m);

/* Modo solo sonido: Z80 + YM2151 + K053260, sin CPU principal ni video. */
void machine_sound_reset(Machine *m);
void machine_sound_command(Machine *m, uint8_t cmd, uint8_t param);
void machine_run_sound_frame(Machine *m);

/* Persistencia de la EEPROM */
int machine_load_nvram(Machine *m, const char *path);
int machine_save_nvram(Machine *m, const char *path);

/* Volcado por cuadro (simpsons-cli --dump-frames): formato v1 del oráculo (arcade-recomp, docs/ORACULO.md), el mismo
 * que escribe tools/mame_frames.lua. machine_dump_open: 0 si se abre el archivo; max_samples = 0 significa sin límite
 * de cuadros; chips = 1 anota también las escrituras del Z80 al YM2151 y al K053260; primeras = cuántas lecturas de
 * 0x1F81 y de 0x1FCA se anotan (estado inicial; 128 por omisión en el CLI). */
int machine_dump_open(const char *path, uint64_t max_samples, int chips, unsigned primeras);
int machine_dump_done(void);
void machine_dump_close(void);

#endif
