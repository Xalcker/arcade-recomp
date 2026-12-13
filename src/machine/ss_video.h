/*
 * Vídeo de Sunset Riders: K052109 (tres capas de tiles de 8x8), K053244/K053245 (sprites), K053251 (prioridad y
 * bases de color) y la paleta xBGR_555 de 2048 colores, con las sombras y la atenuación de la placa. El
 * comportamiento sale de MAME (tmnt2.cpp, k052109.cpp, k053244_k053245.cpp, k053251.cpp); aquí está escrito de
 * nuevo, sin copiar su código.
 *
 * La imagen visible mide 288 x 224 (de las 384 x 264 de la placa, las columnas 16-303 y las líneas 16-239).
 * Como en MAME, el dibujo usa dos fotos del estado: el scroll de las capas al empezar el cuadro (el K052109 lo
 * actualiza al terminar el vblank) y todo lo demás al empezar el vblank (cuando MAME llama a screen_update).
 */
#ifndef SS_VIDEO_H
#define SS_VIDEO_H

#include <stddef.h>

#include "ss.h"

#define SS_ANCHO 288
#define SS_ALTO  224

typedef struct SsVideo SsVideo;

/* Reserva el renderizador y lo deja sin gráficos; hay que llamar a ss_video_cargar. NULL si no hay memoria. */
SsVideo *ss_video_nuevo(void);
void     ss_video_libre(SsVideo *v);

/* Carga y decodifica las ROMs de gráficos (064e12.16k y 064e11.12k para los tiles; 064e09.7l y 064e07.3l para los
 * sprites) de la carpeta del set, con tamaño, CRC-32 y SHA-1 de MAME. 0 si todo coincide; si no, 1 y un mensaje. */
int ss_video_cargar(SsVideo *v, const char *carpeta, char *err, size_t errn);

/* Las llama la placa si g->video no es NULL: al empezar el cuadro y al empezar el vblank */
void ss_video_inicio_cuadro(Ss *g);
void ss_video_vblank(Ss *g);

/* Dibuja el último cuadro fotografiado en rgb (SS_ANCHO x SS_ALTO x 3 bytes, filas de arriba abajo). 0 si no hay
 * foto todavía. Cuenta en *no_implementado los usos de funciones que aún no se dibujan (scroll mixto, imagen
 * volteada), si no es NULL. */
int ss_video_dibujar(const SsVideo *v, u8 *rgb, unsigned *no_implementado);

#endif
