/*
 * Lo propio de Double Dragon II (Technos, 1988) dentro de la placa technos-ddragon (placas/technos-ddragon/src/dd.h, que incluye este archivo): la
 * segunda CPU y la del sonido son dos Z80, y las voces salen de un MSM6295. El mapa, según MAME 0.289, está resumido en la ficha
 * (juegos/ddragon2/ficha.md).
 */
#ifndef DD_JUEGO_H
#define DD_JUEGO_H

#include "okim6295.h"
#include "z80_tramos.h"

#define DD_ID            "ddragon2"     /* el nombre del juego y de su set padre */
#define DD_ESTADO_MAGIA  0x32474444u    /* «DDG2» */

/* La principal: 6 KB de RAM, y la paleta detrás de la E/S. La segunda ve 1 KB de RAM común, y la principal, solo la primera mitad */
#define DD_RAM_TAM       0x1800u
#define DD_PAL_DIR       0x3C00u
#define DD_COMUN_TAM     0x400u

/* Los interruptores, como salen de fábrica */
#define DD_DSW0          0xFF
#define DD_DSW1          0x96

#define DD_SEGUNDA_HZ    4000000u
#define DD_DEL_SONIDO_HZ 3579545u

#define DD_CHARS_TAM     0x10000u
#define DD_SPRITES_TAM   0xC0000u
#define DD_TILES_TAM     0x40000u
#define DD_SPR_BITS      5              /* los bits altos del código de un sprite; los demás de ese byte son su color */

#define DD_CHIPS                                                                                                                  \
    { "sub", "Zilog Z80", 4000000 }, { "soundcpu", "Zilog Z80", 3579545 }, { "fmsnd", "YM2151 OPM", 3579545 },                    \
    { "oki", "OKI MSM6295 ADPCM", 1056000 }

/* Las ROM de los dos Z80, que ven la suya desde 0x0000, y la del MSM6295 */
#define DD_CAMPOS_ROM                                                                                                             \
    u8   segunda_rom[0x10000];                                                                                                    \
    u8   sonido_rom[0x10000];                                                                                                     \
    u8   muestras[OKIM_ROM_TAM];
#define DD_REGIONES_PROPIAS(g, r)                                                                                                 \
    ((r)[DD_REG_SEGUNDA] = (RomRegion){ (g)->segunda_rom, sizeof (g)->segunda_rom },                                              \
     (r)[DD_REG_SONIDO] = (RomRegion){ (g)->sonido_rom, sizeof (g)->sonido_rom },                                                 \
     (r)[DD_REG_MUESTRAS_1] = (RomRegion){ (g)->muestras, sizeof (g)->muestras })

/* Uno de los dos Z80 (ddragon2_z80.c) */
typedef struct DdZ80 {
    Z80Tramos t;
    u8   es_sonido;             /* cuál de los dos */
    u32  ajenos;                /* accesos donde no hay nada, y el último */
    u16  ult_ajeno;
} DdZ80;

/* La segunda CPU (ddragon2_segunda.c) */
typedef struct DdSub {
    DdZ80 z;
} DdSub;

/* La mezcla (dd_audio.h): el YM2151 y el MSM6295, que da una muestra cada 132 ciclos */
#define DD_YM_GANANCIA   0.35f
#define DD_VOCES         1
#define DD_VOZ_HZ        8000u
#define DD_VOZ_FLUJO     1024u          /* las que se guardan (una potencia de 2) */
#define DD_VOZ_GANANCIA  0.20f

/* La del sonido y sus voces (ddragon2_sonido.c) */
typedef struct DdSonido {
    DdZ80 z;
    u8   ram[0x800];
    Okim6295 oki;
} DdSonido;

/* Lo del volcado que solo tiene este juego. Mientras espera, suelta la NMI (0x380B) unas 900 veces por cuadro: de eso, solo el principio */
#define DD_OBSERVA_CONTROL                                                                                                        \
    { 'W', "main", 0x3808, 0x380A, 0 }, { 'W', "main", 0x380B, 0x380B, 20000 }, { 'W', "main", 0x380C, 0x380F, 0 },
#define DD_OBSERVA                                                                                                                \
    { 'W', "sub", 0xD000, 0xD000, 0 },          /* suelta su NMI */                                                               \
    { 'W', "sub", 0xE000, 0xE000, 0 },          /* la IRQ de la principal */                                                      \
    { 'W', "audio", 0x8800, 0x8801, 0 },        /* el YM2151 */                                                                   \
    { 'W', "audio", 0x9800, 0x9800, 0 },        /* el MSM6295 */

#endif
