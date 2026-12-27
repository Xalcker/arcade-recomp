/*
 * El dibujo de CPS1: lo que hacen el CPS-A (tres capas de scroll, sprites y sus bases en la RAM de vídeo) y el CPS-B (paleta,
 * orden y prioridad de las capas), con el mapeador de gráficos de la placa B de cada set (cps1_video.c, BSD-3-Clause).
 *
 * La imagen visible es de 384 x 224 y empieza en la columna 64 y la línea 16 del cuadro de la placa (512 x 262). En cada
 * vblank la placa copia la tabla de sprites. El cuadro se dibuja con cps1_video_dibujar al terminar plan_cuadro: con los
 * registros y la RAM de ese instante y la tabla copiada en el vblank anterior, así que los sprites van un cuadro detrás de la
 * RAM. Es la captura que MAME 0.289 toma en ese vblank.
 *
 * Detrás de todo van las dos capas de estrellas, solo en los sets que las tienen (Cps1VideoCfg.estrellas). Sus sitios son los
 * primeros 32 KB de la ROM de gráficos: ocho bytes por cada una de 16 columnas de 32 píxeles y 256 líneas. Está medido en MAME
 * 0.289 con placas/cps1/mame/medir_video.lua, que lo vuelve a comprobar en cada set que las enciende.
 */
#ifndef CPS1_VIDEO_H
#define CPS1_VIDEO_H

#include "cps1.h"

#define CPS1_ANCHO 384
#define CPS1_ALTO  224
#define CPS1_X0    64
#define CPS1_Y0    16

/* Registros del CPS-A (índice en cps_a: su desplazamiento desde 0x800100 entre 2) */
enum {
    CPSA_OBJ = 0, CPSA_SCROLL1 = 1, CPSA_SCROLL2 = 2, CPSA_SCROLL3 = 3, CPSA_OTHER = 4, CPSA_PALETA = 5,
    CPSA_SCROLL1_X = 6,             /* detrás van su Y y las de SCROLL2 y SCROLL3 */
    CPSA_ESTRELLAS1_X = 12, CPSA_ESTRELLAS2_X = 14,     /* detrás de cada una va su Y */
    CPSA_FILAS = 16,                /* dónde empieza la tabla de desplazamientos por línea de SCROLL2 */
    CPSA_CONTROL = 17               /* bit 0: desplazamiento por línea; 2 y 3: SCROLL2 y SCROLL3; 15: volteo */
};

/* Dónde tiene cada tirada del CPS-B sus registros de dibujo: desplazamientos en bytes desde el principio del CPS-B */
typedef struct {
    u8  capas_ctl;                  /* control de capas: qué capa se dibuja en cada lugar y cuáles están encendidas */
    u8  prioridad[4];               /* por grupo de tile: los pens que quedan delante de los sprites */
    u8  paleta_ctl;                 /* qué páginas de la paleta se copian */
    u16 encendida[3];               /* bits del control de capas que encienden SCROLL1, SCROLL2 y SCROLL3 */
} Cps1CpsB;

/* CPS-B-01 a CPS-B-21, y el que imitan algunos piratas */
extern const Cps1CpsB cps1_b01, cps1_b02, cps1_b03, cps1_b04, cps1_b05, cps1_b11, cps1_b12, cps1_b13, cps1_b14, cps1_b15, cps1_b17,
                      cps1_b18, cps1_b21, cps1_b_pirata;

/* El mapeador de la placa B: la PAL que reparte los códigos de tile entre los bancos de la ROM de gráficos. Un código se pasa a
 * unidades de 8x8 (los de 16x16 valen 2 y los de 32x32, 8), se busca el rango de su tipo y se lleva a la posición de su banco;
 * fuera de todos los rangos, el tile es transparente. El de un solo juego va en su <id>_juego.c */
enum {
    CPS1_TILE_OBJ = 1, CPS1_TILE_S1 = 2, CPS1_TILE_S2 = 4, CPS1_TILE_S3 = 8,    /* sprites, SCROLL1, SCROLL2 y SCROLL3 */
    CPS1_TILE_TODOS = 15
};
typedef struct {
    u32 bancos[8];                  /* tamaños en unidades de 8x8 */
    int n;                          /* rangos */
    struct { u8 tipos; u32 ini, fin; u8 banco; } r[32];
} Cps1Mapa;

/* STF29 (sf2) y S9263B (sf2ce y sf2hf): dos PAL distintas con los mismos rangos */
extern const Cps1Mapa cps1_stf29;

/* Lo que distingue el dibujo de un set */
typedef struct Cps1VideoCfg {
    const Cps1CpsB *cpsb;
    const Cps1Mapa *mapa;
    u8  pirata;                     /* 0; 0x41 o 0x42: corren las capas, fijan la base de sprites y los dibujan al revés */
    u16 cpsa2, cpsa2_tam;           /* otra ventana (desde 0x800000) a los registros del CPS-A que usan algunos piratas, o 0 */
    u16 capas2;                     /* otra dirección del control de capas del CPS-B, o 0 */
    u16 estrellas;                  /* bits del control de capas que encienden las estrellas, o 0 si el set no las tiene */
} Cps1VideoCfg;

/* Estado inicial de los registros, la paleta y la tabla de sprites */
void cps1_video_encender(Cps1 *g);
/* La copia de la paleta que hace el CPS-B cuando el 68000 escribe su base */
void cps1_video_paleta(Cps1 *g);
/* Inicio del vblank: copia la tabla de sprites para el cuadro siguiente */
void cps1_video_vblank(Cps1 *g);

typedef struct Cps1Imagen {
    u8  *pens;                      /* la ROM de gráficos decodificada: un byte (0-15) por píxel, 16 por cada 8 bytes */
    u32  unidades;                  /* bytes de gráficos / 8 */
    u16  pix[CPS1_ANCHO * CPS1_ALTO];       /* índice en la paleta de cada píxel */
    u8   pri[CPS1_ANCHO * CPS1_ALTO];       /* 1: un tile queda delante de los sprites; 31: ya hay un sprite */
    u8   rgb[CPS1_ANCHO * CPS1_ALTO * 3];   /* el cuadro terminado */
    int  voltear;                   /* dibuja como con el volteo de pantalla pedido (pruebas) */
} Cps1Imagen;

/* Decodifica los gráficos del set cargado en g; NULL sin gráficos o sin memoria */
Cps1Imagen *cps1_imagen_crear(const Cps1 *g);
void cps1_imagen_liberar(Cps1Imagen *im);

/* Dibuja en im->rgb lo que hay ahora en la placa */
void cps1_video_dibujar(const Cps1 *g, Cps1Imagen *im);

#endif
