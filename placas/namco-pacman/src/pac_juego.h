/*
 * Lo que cada juego de la placa de Pac-Man dice de sí mismo, en juegos/<id>/src/<id>_juego.c: qué tiene distinto cada set. La placa no
 * nombra a ningún juego: agregar uno no la toca, salvo que traiga un circuito o una rareza que aquí no estén.
 *
 * Un perfil es una fila por hardware, con los sets que lo comparten; el de los demás no dice cuáles y va primero:
 *
 *   static const PacPerfil PERFILES[] = {
 *       { .dsw1 = 0xC9 },
 *       { .sets = "mijuegob mijuegoc", .dsw1 = 0xC9, .rom_alta = 1, .programa = &PROGRAMA, .gfx = &GRAFICOS },
 *   };
 *   const PacJuego pac_juego = { PERFILES, ROM_N(PERFILES) };
 */
#ifndef PAC_JUEGO_H
#define PAC_JUEGO_H

#include "pac.h"
#include "roms.h"

/* Una ROM con los cables cruzados: el dato que ve la placa no es el que hay grabado. El cargador los endereza en toda la región */
typedef struct {
    u8 grupo;                   /* las direcciones se cruzan dentro de cada grupo de tantos bytes (hasta 64); 1 o 0: van derechas */
    u8 orden[64];               /* de qué byte del grupo sale cada uno */
    u8 bit[8];                  /* de qué bit del byte grabado sale cada bit del dato, del 0 al 7 */
} PacCables;

typedef struct {
    const char *sets;           /* separados por espacios; NULL: los que no estén en otro perfil */
    u8 dsw1;                    /* los interruptores de fábrica */
    u8 rom_alta;                /* 1: hay otros 16 KB en 0x8000. Si no, la placa no mira ese bit de la dirección y ahí se repite la ROM */
    const PacCables *programa, *gfx;        /* NULL: van derechos */
    u8 vector_de, vector_a;     /* si el juego escribe el primero en el puerto del vector, la placa deja el segundo. 0: ninguno */
    u8 vector_cuadro;           /* en IM 2, el vector con el que entra la IRQ de cada cuadro, si hay más de uno. 0: vale cualquiera */
} PacPerfil;

typedef struct {
    const PacPerfil *perfiles;  /* el primero, el de los demás */
    int n_perfiles;
    /* Dónde está en la ROM la entrada de cada rutina de IM 2, para el recompilador. En los sets que usan IM 1 esos bytes son otra cosa, y
     * solo se toman si apuntan a algo que parece código */
    const uint16_t *vectores;
    int n_vectores;
} PacJuego;

extern const PacJuego pac_juego;        /* juegos/<id>/src/<id>_juego.c */

/* El de ese set, como índice */
u8 pac_perfil_de(const char *set);
/* El del set cargado */
static inline const PacPerfil *pac_perfil(const Pac *g) { return &pac_juego.perfiles[g->perfil]; }

#endif
