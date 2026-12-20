/*
 * Vídeo de TMNT2: K052109 (tres capas de tiles de 8x8), K053244/K053245 (sprites), K053251 (prioridad y bases de color) y la paleta
 * xBGR_555 de 2048 colores, con las sombras y la atenuación de la placa. El comportamiento sale de MAME (tmnt2.cpp, k052109.cpp,
 * k053244_k053245.cpp y k053251.cpp); TMNT2 y Sunset Riders comparten el vídeo (`tmnt2_state` hereda de `ssriders_state`: mismos
 * callbacks, misma mezcla y misma atenuación), así que el dibujo es el de ss_video.c de Sunset Riders (mismo titular y licencia,
 * escrito de nuevo desde las reglas de MAME) con lo que cambia en esta placa: las ROM de gráficos (los sprites son 4 MB, la mitad de
 * arriba vacía) y el área visible, de 304 x 224 (columnas 8-311 y líneas 16-239 de las 384 x 264 de la placa; Sunset tiene 288 x 224).
 *
 * Como en MAME, el dibujo usa dos fotos del estado: el scroll de las capas al empezar el cuadro (el K052109 lo actualiza al terminar
 * el vblank) y todo lo demás al empezar el vblank (cuando MAME llama a screen_update).
 */
#ifndef TMNT2_VIDEO_H
#define TMNT2_VIDEO_H

#include <stddef.h>

#include "tmnt2.h"

#define TMNT2_ANCHO 304
#define TMNT2_ALTO  224

typedef struct Tmnt2Video Tmnt2Video;

/* Reserva el renderizador y lo deja sin gráficos; hay que llamar a tmnt2_video_cargar. NULL si no hay memoria. */
Tmnt2Video *tmnt2_video_nuevo(void);
void        tmnt2_video_libre(Tmnt2Video *v);

/* Carga y decodifica las ROM de gráficos del set (tmnt2_cargar_graficos: tamaño, CRC-32 y SHA-1 de MAME). 0 si todo coincide; si
 * no, 1 y un mensaje. */
int tmnt2_video_cargar(Tmnt2Video *v, const char *carpeta, const char *set, char *err, size_t errn);

/* Las llama la placa si g->video no es NULL: al empezar el cuadro y al empezar el vblank */
void tmnt2_video_inicio_cuadro(Tmnt2 *g);
void tmnt2_video_vblank(Tmnt2 *g);

/* Dibuja el último cuadro fotografiado en rgb (TMNT2_ANCHO x TMNT2_ALTO x 3 bytes, filas de arriba abajo). 0 si no hay foto
 * todavía. Cuenta en *no_implementado los usos de funciones que aún no se dibujan (scroll por filas y columnas a la vez, imagen
 * volteada), si no es NULL. */
int tmnt2_video_dibujar(const Tmnt2Video *v, u8 *rgb, unsigned *no_implementado);

/* Estadística de la última imagen dibujada: píxeles en sombra, píxeles en resalte y píxeles con atenuado */
void tmnt2_video_estadistica(const Tmnt2Video *v, unsigned *sombra, unsigned *resalte, unsigned *atenuado);

/* Solo para pruebas: al fotografiar el vblank, sustituye el valor de la atenuación (0x1C0300 bits 4-6), el de 0x1C0200 bits 3-4,
 * el registro 5 del K053251 y, si sombra != 0, pone el bit de sombra (0x80 de la palabra 6) en todos los sprites. Sirve para comparar
 * con MAME escenas que el juego no produce en la corrida de prueba. */
void tmnt2_video_forzar(Tmnt2Video *v, int activo, int dim_v, int dim_c, int enable, int sombra);

/* Las ROM decodificadas (solo para pruebas): tiles de 8x8 y sprites de 16x16, un píxel de 4 bits por byte */
const u8 *tmnt2_video_tiles(const Tmnt2Video *v, size_t *n);
const u8 *tmnt2_video_sprites(const Tmnt2Video *v, size_t *n);

#endif
