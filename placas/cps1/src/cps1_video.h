/*
 * El dibujo de CPS1: lo que hacen el CPS-A (tres capas de scroll, sprites y sus bases en la RAM de vídeo) y el CPS-B (paleta,
 * orden y prioridad de las capas), con el mapeador de gráficos de la placa B de cada set (cps1_video.c, BSD-3-Clause).
 *
 * La imagen visible es de 384 x 224 y empieza en la columna 64 y la línea 16 del cuadro de la placa (512 x 262). En cada
 * vblank la placa copia la tabla de sprites. El cuadro se dibuja con cps1_video_dibujar al terminar cps1_cuadro: con los
 * registros y la RAM de ese instante y la tabla copiada en el vblank anterior, así que los sprites van un cuadro detrás de la
 * RAM. Es la captura que MAME 0.289 toma en ese vblank.
 *
 * La capa de estrellas no está: ninguno de estos juegos tiene ROM de estrellas.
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
    CPSA_FILAS = 16,                /* dónde empieza la tabla de desplazamientos por línea de SCROLL2 */
    CPSA_CONTROL = 17               /* bit 0: desplazamiento por línea; 2 y 3: SCROLL2 y SCROLL3; 15: volteo */
};

struct Cps1CpsB;                    /* cps1_video.c */
struct Cps1Mapa;

/* Lo que distingue el dibujo de un set */
typedef struct Cps1VideoCfg {
    const char *sets;               /* separados por espacios */
    const struct Cps1CpsB *cpsb;    /* dónde tiene el CPS-B el control de capas, las prioridades y el control de la paleta */
    const struct Cps1Mapa *mapa;    /* la PAL que reparte los códigos de tile entre los bancos de la ROM de gráficos */
    u8  pirata;                     /* 0; 0x41 o 0x42: corren las capas, fijan la base de sprites y los dibujan al revés */
    u16 cpsa2, cpsa2_tam;           /* otra ventana (desde 0x800000) a los registros del CPS-A que usan algunos piratas, o 0 */
    u16 capas2;                     /* otra dirección del control de capas del CPS-B, o 0 */
} Cps1VideoCfg;

/* La de un set, o NULL si no está en la tabla */
const Cps1VideoCfg *cps1_video_cfg(const char *set);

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
