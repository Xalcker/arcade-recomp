/*
 * La placa que comparten Double Dragon y Double Dragon II (Technos, 1987 y 1988; technos/ddragon.cpp en MAME): lo que ve la CPU principal y
 * todo el estado. Lleva tres CPU:
 *
 *   - la principal, un HD6309E a 3 MHz, con el juego;
 *   - la segunda, que mueve los sprites. Le habla por 512 bytes de RAM común, que la principal solo ve con la otra detenida;
 *   - la del sonido, que solo recibe órdenes por un pestillo.
 *
 * El mapa de la principal, el vídeo, el YM2151 y la mezcla son los mismos en los dos juegos. Cada uno pone en su dd_juego.h y en juegos/<id>/src
 * su segunda CPU, la del sonido con sus voces, los tamaños de sus memorias y dónde está su paleta. Las ROM van al final de la estructura: el
 * estado guardado copia lo que hay antes.
 */
#ifndef DD_H
#define DD_H

#include <stddef.h>
#include <stdint.h>

#include "m6809.h"
#include "metrica.h"
#include "planificador.h"
#include "reparto.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* La CPU principal, y la pantalla, que sale del mismo cristal de 12 MHz. Una línea dura 192 ciclos */
#define DD_RELOJ    3000000u
#define DD_PIXEL_HZ 6000000u
#define DD_PIXELES  384u
#define DD_LINEAS   272
#define DD_VBLANK   240
#define DD_ANCHO    256
#define DD_ALTO     240

/* Su programa, como lo quiere el recompilador: los 8 bancos de 16 KB uno tras otro y, al final, los 32 KB fijos */
#define DD_BANCO_DIR 0x4000u
#define DD_BANCO_TAM 0x4000u
#define DD_BANCOS    8u
#define DD_FIJA_DIR  0x8000u
#define DD_FIJA      (DD_BANCOS * DD_BANCO_TAM)
#define DD_ROM_TAM   (DD_FIJA + 0x8000u)

#include "dd_juego.h"
#include "dd_audio.h"

#define DD_COMUN_VE 0x200u      /* lo que ve la principal de la RAM común */

struct DdVideo;

/* Los mandos: 1, pulsado. Los seis primeros bits son los de los puertos P1 y P2 */
enum { DD_DER = 0x01, DD_IZQ = 0x02, DD_ARR = 0x04, DD_ABA = 0x08, DD_B1 = 0x10, DD_B2 = 0x20, DD_B3 = 0x40, DD_START = 0x80 };

typedef struct Dd {
    M6809 cpu;
    u64  cyc;                   /* ciclos de la CPU principal desde el encendido */
    u32 *trace;                 /* NULL: sin traza de código */

    u8   ram[DD_RAM_TAM];
    u8   pal[0x400];            /* 512 colores xBGR444: los 512 bytes bajos y luego los altos */
    u8   texto[0x800];          /* la capa de delante */
    u8   spr[0x800];
    u8   fondo[0x800];
    u8   comun[DD_COMUN_TAM];   /* la RAM que comparte con la segunda CPU */

    u8   banco;                 /* 0x3808: el de 0x4000-0x7FFF */
    u8   scroll_x, scroll_y;    /* 0x3809 y 0x380A... */
    u8   scroll_x9, scroll_y9;  /* ...y su noveno bit, en 0x3808 */
    u8   volteada;              /* 0x3808, bit 2 a cero */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* y la última */

    u8   mando[2], monedas;     /* DD_*: 1, pulsado; el bit n de monedas es la ranura n */
    u8   servicio;
    u8   dsw[2];                /* los interruptores, como se leen: 1, apagado */

    Reparto rep;                /* el tiempo de las tres CPU y los relojes de los chips (placas/comun) */
    u16  linea;                 /* la que empieza en el próximo aviso de DD_R_LINEA */
    u64  fin_vblank;            /* a qué hora termina el de ahora */

    DdSub sub;                  /* la segunda CPU */
    DdSonido son;               /* la del sonido y sus voces */
    DdAudio audio;              /* el pestillo, el YM2151 y la mezcla */

    u64  cuadros;               /* fotogramas terminados */
    Planificador plan;          /* el cuadro (placas/comun) */

    /* Lo que no es del estado guardado */
    struct {
        struct DdVideo *video;  /* NULL, o el renderizador */
    } fijo;

    u8   rom[DD_ROM_TAM];       /* programa de la principal */
    DD_CAMPOS_ROM               /* los de las otras dos y las muestras del sonido */
    u8   chars[DD_CHARS_TAM];
    u8   sprites[DD_SPRITES_TAM];
    u8   tiles[DD_TILES_TAM];
} Dd;

/* El lugar de la ROM que la CPU ve en esa dirección, que tiene que ser de ROM (0x4000 o más) */
static inline u32 dd_en_rom(const Dd *g, u16 a)
{
    return a >= DD_FIJA_DIR ? DD_FIJA + (a - DD_FIJA_DIR) : g->banco * DD_BANCO_TAM + (a - DD_BANCO_DIR);
}

#endif
