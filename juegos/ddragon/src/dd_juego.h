/*
 * Lo propio de Double Dragon (Technos, 1987) dentro de la placa technos-ddragon (placas/technos-ddragon/src/dd.h, que incluye este archivo): la
 * segunda CPU, un HD63701Y0 con su programa dentro, y el sonido, un MC6809 con el YM2151 y dos MSM5205. El mapa, según MAME 0.289, está
 * resumido en la ficha (juegos/ddragon/ficha.md).
 */
#ifndef DD_JUEGO_H
#define DD_JUEGO_H

#include "hd6301.h"
#include "msm5205.h"

#define DD_ID            "ddragon"      /* el nombre del juego y de su set padre */
#define DD_ESTADO_MAGIA  0x31474444u    /* «DDG1» */

/* La principal: 4 KB de RAM y, detrás, la paleta. La segunda no ve más RAM común que ella */
#define DD_RAM_TAM       0x1000u
#define DD_PAL_DIR       0x1000u
#define DD_COMUN_TAM     0x200u

/* Los interruptores, como salen de fábrica */
#define DD_DSW0          0xFF
#define DD_DSW1          0xFF

/* Las otras dos CPU: entran 6 MHz y las dos los dividen entre 4 */
#define DD_SEGUNDA_HZ    1500000u
#define DD_DEL_SONIDO_HZ 1500000u

#define DD_CHARS_TAM     0x8000u
#define DD_SPRITES_TAM   0x80000u
#define DD_TILES_TAM     0x40000u
#define DD_SPR_BITS      4              /* los bits altos del código de un sprite; los demás de ese byte son su color */

#define DD_CHIPS                                                                                                                  \
    { "sub", "Hitachi HD63701Y0", 6000000 }, { "soundcpu", "Motorola MC6809", 6000000 }, { "fmsnd", "YM2151 OPM", 3579545 },      \
    { "adpcm1", "OKI MSM5205 ADPCM", 375000 }, { "adpcm2", "OKI MSM5205 ADPCM", 375000 }

/* La ROM de la segunda CPU, que la ve desde 0xC000; la de la del sonido, como la ve ella, y la de cada MSM5205 */
#define DD_SEGUNDA_ROM   0x4000u
#define DD_CAMPOS_ROM                                                                                                             \
    u8   segunda_rom[DD_SEGUNDA_ROM];                                                                                             \
    u8   sonido_rom[0x10000];                                                                                                     \
    u8   adpcm1[0x10000], adpcm2[0x10000];
#define DD_REGIONES_PROPIAS(g, r)                                                                                                 \
    ((r)[DD_REG_SEGUNDA] = (RomRegion){ (g)->segunda_rom, sizeof (g)->segunda_rom },                                              \
     (r)[DD_REG_SONIDO] = (RomRegion){ (g)->sonido_rom, sizeof (g)->sonido_rom },                                                 \
     (r)[DD_REG_MUESTRAS_1] = (RomRegion){ (g)->adpcm1, sizeof (g)->adpcm1 },                                                     \
     (r)[DD_REG_MUESTRAS_2] = (RomRegion){ (g)->adpcm2, sizeof (g)->adpcm2 })

/* La segunda CPU (ddragon_segunda.c) */
typedef struct DdSub {
    Hd6301 cpu;
    u64  cyc;                   /* sus ciclos desde el encendido, también parada */
    u8   ram[0x100];            /* la de dentro del chip, en 0x0040-0x013F */
    u8   p6_salidas, p6_dato;   /* el puerto 6: qué patas son de salida y lo último que se escribió */
    u8   p6_antes;              /* y lo que salió por él la última vez */
    u32  ajenos;                /* accesos a un registro del chip que aquí no está */
    u16  ult_ajeno;
} DdSub;

/* La mezcla (dd_audio.h): el YM2151 y los dos MSM5205, que dan una muestra por ciclo de su reloj */
#define DD_YM_GANANCIA   0.35f
#define DD_VOCES         2
#define DD_VOZ_HZ        375000u
#define DD_VOZ_FLUJO     16384u         /* las que se guardan de cada uno (una potencia de 2) */
#define DD_VOZ_GANANCIA  1.0f

/* La CPU del sonido (ddragon_sonido_cpu.c) y sus voces (ddragon_sonido.c) */
#define DD_ACCESOS    16        /* los que caben en una instrucción de la CPU */

/* La instrucción en curso de la CPU, para hacerla otra vez si no cupo en el tramo */
typedef struct {
    M6809 antes;                /* la CPU cuando la empezó */
    u64  cyc;
    u8   leido[DD_ACCESOS];     /* lo que dio cada acceso, si era de lectura */
    u8   hechos;                /* los que ya hizo de verdad */
    u8   van;                   /* y los que lleva en este intento */
    u8   no_cabe, a_medias;
} DdPaso;

/* Un MSM5205 y el circuito que le lee la ROM */
typedef struct {
    Msm5205 chip;
    u32  pos, fin;
    u8   byte, media;           /* el último byte leído, y si le falta por tocar la mitad baja */
    u8   parada;
} DdVoz;

typedef struct DdSonido {
    M6809 cpu;
    u64  cyc;                   /* sus ciclos desde el encendido */
    u64  fin;                   /* el último que cabe en este tramo */
    DdPaso paso;
    u8   irq, firq;             /* sus líneas */
    u8   ram[0x1000];
    u32  ajenos;                /* accesos donde no hay nada, y el último */
    u16  ult_ajeno;
    DdVoz voz[2];
    u8   vck;
} DdSonido;

/* Lo del volcado que solo tiene este juego */
#define DD_OBSERVA                                                                                                                \
    { 'W', "sub", 0x0017, 0x0017, 0 },          /* el puerto 6: la IRQ de la principal */                                         \
    { 'W', "audio", 0x2800, 0x2801, 0 },        /* el YM2151 */                                                                   \
    { 'W', "audio", 0x3800, 0x3807, 0 },        /* los MSM5205 */

#endif
