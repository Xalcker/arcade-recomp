/*
 * Lo que cada juego de la placa de Pac-Man dice de sí mismo, en juegos/<id>/src/<id>_juego.c: qué tiene distinto cada set. La placa no
 * nombra a ningún juego: agregar uno no la toca, salvo que traiga un circuito o una rareza que aquí no estén.
 *
 * Un perfil es una fila por hardware, con los sets que lo comparten; el de los demás no dice cuáles y va primero:
 *
 *   static const PacTramo TRAMOS[] = { { PAC_REG_GFX, 0x0000, 0x1000, &LOSETAS }, { PAC_REG_GFX, 0x1000, 0x1000, &SPRITES } };
 *   static const PacPerfil PERFILES[] = {
 *       { .dsw = { 0xC9 } },
 *       { .sets = "mijuegob mijuegoc", .dsw = { 0xC9 }, .rom_alta = 1, PAC_TRAMOS(TRAMOS), .mandos = &MANDOS },
 *   };
 *   const PacJuego pac_juego = { PERFILES, ROM_N(PERFILES) };
 */
#ifndef PAC_JUEGO_H
#define PAC_JUEGO_H

#include "pac.h"
#include "pac_load.h"

/* Una ROM con los cables cruzados: el dato que ve la placa no es el que hay grabado. El cargador los endereza */
typedef struct {
    u8 de[8];                   /* de qué bit del byte grabado sale cada bit del dato, del 0 al 7 */
    u8 al_reves;                /* los bits del dato que además llegan invertidos */
} PacBits;
typedef struct {
    u8 grupo;                   /* las direcciones se cruzan dentro de cada grupo de tantos bytes (hasta 64); 1 o 0: van derechas */
    u8 orden[64];               /* de qué byte del grupo sale cada uno */
    /* Hay placas que cruzan los datos de varias formas y eligen una con unos bits de la dirección: con ellos, el primero el de menos peso,
     * sale un número, y `fila` dice cuál de `bits` toca. Sin ninguno, siempre la primera */
    u8 n_elige, elige[6];
    u8 fila[64];
    PacBits bits[8];
} PacCables;
/* Qué parte de una región los lleva así */
typedef struct {
    u8 region;                  /* PAC_REG_* */
    u16 desde, tam;
    const PacCables *cables;
} PacTramo;
#define PAC_TRAMOS(t) .tramos = t, .n_tramos = ROM_N(t)

/* Los mandos: qué líneas de los dos puertos cambian con cada uno, sean activas altas o bajas. IN0 (0x5000) va en el byte de abajo e IN1
 * (0x5040) en el de arriba. Lo que el set no tiene, en 0. Las palancas son iguales en todos: la 1, en los cuatro bits bajos de IN0, y la 2,
 * en los de IN1, por orden arriba, izquierda, derecha y abajo */
#define PAC_IN0(bits) (u16)(bits)
#define PAC_IN1(bits) (u16)((bits) << 8)
typedef struct {
    u16 reposo;                 /* lo que se lee sin tocar nada */
    u16 boton[2];               /* el de cada jugador */
    u16 moneda[2], credito;     /* las dos ranuras y el crédito de servicio */
    u16 start[2];
    u16 prueba;                 /* el interruptor de prueba */
    u16 mesa;                   /* el mueble de mesa, si no va en los DSW */
    u16 tableros;               /* la prueba de tableros, que da por pasado cada nivel (el «Rack Test» de MAME) */
} PacMandos;
extern const PacMandos pac_mandos;      /* los de Pac-Man */

/* El mapa de memoria, donde unos juegos de la familia tienen cosas en otro lugar */
typedef struct {
    u8 sonido, sprites;         /* dónde empiezan, en la página 0x50, los 32 registros del sonido y los 16 de la posición de los sprites: de
                                 * 0x40 a 0xBF, sin pisarse */
    u8 nadie;                   /* lo que se lee en 0x4800, donde no hay ningún chip */
    u8 irq, altavoz, volteo;    /* qué salida del latch abre la IRQ, enciende el sonido y voltea la imagen */
    u8 corridos, girados;       /* cómo salen los sprites (pacman_video.h) */
} PacMapa;
#define PAC_SIN_SALIDA 0xFF             /* ninguna: el sonido está siempre encendido, o la imagen no se voltea nunca */
extern const PacMapa pac_mapa;          /* el de Pac-Man */

typedef struct {
    const char *sets;           /* separados por espacios; NULL: los que no estén en otro perfil */
    u8 dsw[PAC_BANCOS];         /* los interruptores de fábrica */
    const PacMandos *mandos;    /* NULL: pac_mandos */
    const PacMapa *mapa;        /* NULL: pac_mapa */
    u8 rom_alta;                /* 1: hay otros 16 KB en 0x8000. Si no, la placa no mira ese bit de la dirección y ahí se repite la ROM */
    const PacTramo *tramos;     /* los que llevan los cables cruzados */
    int n_tramos;
    u8 vector[2][2];            /* si el juego escribe el primero en el puerto del vector, la placa deja el segundo. { 0, 0 }: ninguno */
    u8 vector_cuadro;           /* en IM 2, el vector con el que entra la IRQ de cada cuadro, si hay más de uno. 0: vale cualquiera */
} PacPerfil;

typedef struct {
    const PacPerfil *perfiles;  /* el primero, el de los demás */
    int n_perfiles;
    /* Dónde está en la ROM la entrada de cada rutina de IM 2, para el recompilador. En los sets que usan IM 1 esos bytes son otra cosa, y
     * solo se toman si apuntan a algo que parece código */
    const uint16_t *vectores;
    int n_vectores;
    int a_la_vez;               /* 1: los dos jugadores juegan a la vez, cada uno con sus mandos. Si no, se turnan con los mismos */
} PacJuego;

extern const PacJuego pac_juego;        /* juegos/<id>/src/<id>_juego.c */

/* El de ese set, como índice */
u8 pac_perfil_de(const char *set);
/* El del set cargado, sus mandos y su mapa */
static inline const PacPerfil *pac_perfil(const Pac *g) { return &pac_juego.perfiles[g->perfil]; }
static inline const PacMandos *pac_mandos_de(const Pac *g)
{
    const PacMandos *m = pac_perfil(g)->mandos;
    return m ? m : &pac_mandos;
}
static inline const PacMapa *pac_mapa_de(const Pac *g)
{
    const PacMapa *m = pac_perfil(g)->mapa;
    return m ? m : &pac_mapa;
}

#endif
