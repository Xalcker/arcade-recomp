/*
 * Lo propio de Double Dragon (Technos, 1987) dentro de la placa technos-ddragon (placas/technos-ddragon/src/dd.h, que incluye este archivo): la
 * segunda CPU, un HD63701Y0 con su programa dentro, y el sonido, un MC6809 con el YM2151 y dos MSM5205. El mapa, según MAME 0.289, está
 * resumido en la ficha (juegos/ddragon/ficha.md).
 */
#ifndef DD_JUEGO_H
#define DD_JUEGO_H

#include "hd6301.h"
#include "lofi.h"
#include "msm5205.h"
#include "opm.h"
#include "opm_temporizadores.h"

#define DD_ID            "ddragon"      /* el nombre del juego y de su set padre */
#define DD_ESTADO_MAGIA  0x31474444u    /* «DDG1» */

/* La principal: 4 KB de RAM y, detrás, la paleta */
#define DD_RAM_TAM       0x1000u
#define DD_PAL_DIR       0x1000u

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

/* La CPU del sonido (ddragon_sonido_cpu.c) y sus chips (ddragon_sonido.c) */
#define DD_YM_HZ      55930u    /* las muestras del YM2151: una cada 64 ciclos, sin la fracción, como en MAME */
#define DD_MSM_HZ     375000u   /* las de los MSM5205: una por ciclo de su reloj */
#define DD_AUD_HZ     48000u
#define DD_YM_FLUJO   4096u     /* las que se guardan de cada uno, y las de la salida sin leer (potencias de 2) */
#define DD_MSM_FLUJO  16384u
#define DD_AUD_ANILLO 16384u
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
    u8   pestillo, pendiente;   /* lo que dejó la principal, y si falta leerlo */
    u32  ajenos;                /* accesos donde no hay nada, y el último */
    u16  ult_ajeno;

    Opm  opm;
    OpmTemp temp;               /* en attosegundos desde `origen` */
    u8   ym_dir, ym_pide;       /* el registro elegido, y si pide la FIRQ */
    DdVoz voz[2];
    u8   vck;

    u64  origen;                /* la hora de la última mezcla */
    u64  mezclas;               /* y cuántas van: la k-ésima es la del instante k / 50 s */
    u64  ym_n, voz_n;           /* las muestras que lleva cada chip */
    float ym_flujo[2][DD_YM_FLUJO], voz_flujo[2][DD_MSM_FLUJO];         /* y las últimas (1, el fondo de escala) */
    Lofi rs_ym, rs_voz;
    int16_t salida[DD_AUD_ANILLO];
    u64  aud_n, aud_leidas;
} DdSonido;

/* Lo del volcado que solo tiene este juego */
#define DD_OBSERVA                                                                                                                \
    { 'W', "sub", 0x0017, 0x0017, 0 },          /* el puerto 6: la IRQ de la principal */                                         \
    { 'W', "audio", 0x2800, 0x2801, 0 },        /* el YM2151 */                                                                   \
    { 'W', "audio", 0x3800, 0x3807, 0 },        /* los MSM5205 */

#endif
