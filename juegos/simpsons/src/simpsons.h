/*
 * The Simpsons (Konami 1991, GX072): estado de la placa que ve la CPU principal. El mapa, según MAME 0.289 (konami/simpsons.cpp) y
 * medido con scripts de Lua, está resumido en la ficha (juegos/simpsons/ficha.md).
 *
 * El programa y la RAM son memorias; los chips (K052109, K053246/K053247, K053251 y el lado de la CPU principal del K053260), la EEPROM y
 * los puertos están en simpsons_bus.c. Las ROM van al final de la estructura: el estado guardado copia lo que hay antes.
 */
#ifndef SIMPSONS_H
#define SIMPSONS_H

#include <stddef.h>
#include <stdint.h>

#include "eeprom_er5911.h"
#include "k052109.h"
#include "k053247.h"
#include "k053251.h"
#include "konami.h"
#include "konami_sonido.h"
#include "metrica.h"
#include "planificador.h"
#include "z80_host.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* La CPU principal (053248): 12 MHz entre 4. Una línea de la pantalla dura 192 ciclos */
#define SI_RELOJ        3000000u
#define SI_CICLOS_LINEA 192u
/* Programa: 64 bancos de 8 KB; los 32 KB del final son también la parte fija */
#define SI_ROM_TAM      0x80000u
#define SI_BANCO_DIR    0x6000u
#define SI_BANCO_TAM    0x2000u
#define SI_BANCOS       0x3Fu
#define SI_FIJA_DIR     0x8000u
#define SI_FIJA         (SI_ROM_TAM - 0x8000u)
/* RAM de trabajo */
#define SI_RAM_BASE     0x4000u
#define SI_RAM_TAM      0x2000u
/* La región del Z80 como la arma MAME: 0x0000-0x7FFF y, desde 0x10000, los bancos de 0x8000-0xBFFF */
#define SI_ZROM_TAM     0x28000u
#define SI_TILES_TAM    0x100000u
#define SI_SPRITES_TAM  0x400000u
#define SI_PCM_TAM      0x140000u
/* La EEPROM ER5911: 128 bytes; la imagen de fábrica viene con cada set. Lo que tarda su escritura interna (1750 us, como MAME) */
#define SI_NV_TAM       128u
#define SI_EE_ESCRITURA (1750u * (SI_RELOJ / 1000000u))

/* Los bits de los mandos y de las monedas: 1, pulsado */
enum { SI_IZQ = 0x01, SI_DER = 0x02, SI_ARR = 0x04, SI_ABA = 0x08, SI_B1 = 0x10, SI_B2 = 0x20, SI_START = 0x80 };

struct SimpsonsVideo;

typedef struct Simpsons {
    Konami cpu;
    u64  cyc;                   /* ciclos de la CPU principal desde el encendido */
    u32 *trace;                 /* NULL: sin traza de código */

    u8   ram[SI_RAM_TAM];
    u8   pal[0x1000];           /* paleta xBGR555, big-endian */
    u8   pal_escrita[0x800];    /* 1 si el juego ya escribió ese color desde el encendido (simpsons_video.c) */
    u8   spr[0x1000];           /* RAM de sprites: el K053246 la copia en el vblank */
    u8   ram3000[0x1000];       /* la RAM que hay a su lado */
    u8   banco;                 /* el de 0x6000-0x7FFF (SETLN) */
    u8   ventana;               /* 0x1FC2, bit 0: la paleta en 0x0000; bit 1: los sprites en 0x2000 */
    u8   firq_abierta;          /* 0x1FC2, bit 2 */
    u8   con_dma;               /* en este vblank se copiaron los sprites */
    u8   fase;                  /* lo que hace la siguiente alarma del cuadro (simpsons_placa.c) */
    u64  vblank_ciclo;          /* cuándo empezó el último vblank */
    u32  unmapped;              /* accesos a direcciones sin dispositivo (se cuentan, no se atienden) */
    u32  ult_sin_dispositivo;   /* y la última */

    u8   mando[4], monedas;     /* SI_*: 1, pulsado; el bit n de monedas es la del jugador n */
    u8   prueba;                /* el interruptor de prueba del gabinete */

    KS_CAMPOS                   /* el sonido (nucleos/konami_sonido) */
    u8   zbanco;                /* el del Z80, en 0x8000-0xBFFF */

    K052109 k052109;            /* tiles */
    K053247 k053247;            /* K053246 y K053247: sprites */
    K053251 k053251;            /* prioridad y bases de color */
    Er5911  ee;
    u64  ee_listo_en;           /* la EEPROM está escribiendo hasta este ciclo */

    u64  cuadros;               /* fotogramas terminados */
    Planificador plan;          /* el cuadro, las IRQ y el perro guardián (placas/comun) */

    /* Lo que no es del estado guardado */
    struct {
        u8 jugadores;           /* los del gabinete del set: 2 o 4 */
        struct SimpsonsVideo *video;    /* NULL, o el renderizador (simpsons_video.h) */
    } fijo;

    u8   rom[SI_ROM_TAM];       /* programa */
    u8   zrom[SI_ZROM_TAM];
    u8   tiles[SI_TILES_TAM];
    u8   sprites[SI_SPRITES_TAM];
    u8   pcm[SI_PCM_TAM];       /* muestras del K053260 */
    u8   nv_fabrica[SI_NV_TAM]; /* la EEPROM que trae el set */
} Simpsons;

/* El lugar de la ROM que la CPU ve en esa dirección, que tiene que ser de ROM (0x6000 o más) */
static inline u32 simpsons_en_rom(const Simpsons *g, u16 a)
{
    return a >= SI_FIJA_DIR ? SI_FIJA + (a - SI_FIJA_DIR) : g->banco * SI_BANCO_TAM + (a - SI_BANCO_DIR);
}

/* La ROM del Z80: 0x0000-0x7FFF fija y 0x8000-0xBFFF con banco; más allá no hay nada (-1) */
static inline int simpsons_zrom(const Simpsons *g, u16 a)
{
    if (a < 0x8000u) return g->zrom[a];
    if (a >= 0xC000u) return -1;
    return g->zrom[0x10000u + (g->zbanco < 3 ? 0u : (g->zbanco - 2u) * 0x4000u) + (a - 0x8000u)];
}

/* La función de tiles del K052109 (como el tile_callback de MAME), para la lectura de su ROM y para dibujar */
void simpsons_tile(int capa, int banco, int color, uint8_t codigo_bajo, uint32_t *codigo, int *colsel);

#endif
